// slang-ir-lower-class-types.cpp
//
// Consider this class:
//
//     class Counter { int value; }
//
// The IR that reaches this pass represents it as a class, a reference to an instance as a
// `ClassRef`, and each operation on an instance as an instruction of its own:
//
//     class %Counter { field(%value, Int) }
//     %c : ClassRef(%Counter) = allocObj
//     store(get_field_addr(%c, %value), 1)
//     release(%c)
//
// The pass rewrites it into types and code that every back end already implements:
//
//     struct %ObjectHeader { field(%referenceCount, Int64), field(%typeInfo, Ptr(Void)) }
//     struct %Counter { field(%header, %ObjectHeader), field(%value, Int) }
//     %c : Ptr(%Counter) = bitCast(call %_slang_rt_alloc_object(24, 8))
//     store(get_field_addr(%c, %value), 1)
//     call %_releaseObject(bitCast(%c), bitCast(%Counter_destroy))
//
// A reference to an instance is the address of the instance, and the instance begins with the
// object header, so the address of the header is the reference itself.
//
// An array object, which a `RuntimeArrayObject` refers to, is lowered the same way. It has no
// class, so its struct comes from its element type: the header of an array object, which adds
// the element count and the destroy function to the object header, and the elements behind it.
//
//     %a : RuntimeArrayObject<Int> = allocRuntimeArrayObject(%n, %destroyIntArray)
//     store(getRuntimeArrayObjectElementPtr(%a, %i), 1)
//     release(%a)
//
// becomes:
//
//     struct %ArrayObjectHeader
//     {
//         field(%header, %ObjectHeader), field(%elementCount, Int64), field(%destroy, Func(...))
//     }
//     struct %IntArray { field(%header, %ArrayObjectHeader), field(%elements, Int[]) }
//     %a : Ptr(%IntArray) = bitCast(
//         call %_slang_rt_alloc_array_object(%n, 32, 4, 8, bitCast(%destroyIntArray)))
//     store(getElementPtr(get_field_addr(%a, %elements), %i), 1)
//     call %_releaseRuntimeArrayObject(bitCast(%a))
//
// A COM interface is lowered to the layout that a C++ compiler gives a class with virtual
// functions, so that an object can come from, and go to, code of another compiler. Consider
// this interface and a class that implements it:
//
//     [COM("...")] interface ICounter { int next(); }
//     class Counter : ICounter { int count; int next() { ... } }
//
// `lowerComInterfaces` makes a reference to an object behind the interface a `ComPtr`, a call
// of a method a call of what the reference gives for the key of the method, and the conversion
// of an instance of the class a `makeExistential` with the witness table of the class:
//
//     %c : ComPtr(%ICounter) = makeExistential(%counter, %Counter_ICounter)
//     %n : Int = call lookupWitness(%c, %ICounter_next)(%c)
//     release(%c)
//
// The reference becomes the address of a pointer to the virtual table of the interface, which
// holds the three methods of `ISlangUnknown` and then the methods of the interface. An
// instance of the class holds one such pointer for each COM interface that the class
// implements, between the object header and the fields, which is where the host C++ prelude
// puts the `ComInterfaces` member of the class:
//
//     struct %ICounter_vtable
//     {
//         field(%queryInterface, Func(Int, Ptr(Void), Ptr(Void), Ptr(Ptr(Void)), NativeMemberFunc))
//         field(%addRef, Func(UInt, Ptr(Void), NativeMemberFunc))
//         field(%release, Func(UInt, Ptr(Void), NativeMemberFunc))
//         field(%ICounter_next, Func(Int, Ptr(Void), NativeMemberFunc))
//     }
//     struct %Counter
//     {
//         field(%header, %ObjectHeader), field(%ICounter, Ptr(%ICounter_vtable)), field(%count,
//         Int)
//     }
//     %c : Ptr(Ptr(%ICounter_vtable)) = select(%counter != null, get_field_addr(%counter,
//     %ICounter), null) %n : Int = call load(get_field_addr(load(%c), %ICounter_next))(bitCast(%c))
//     call %_releaseComObject(bitCast(%c))
//
// The virtual table of the class is a global variable of the module. Each of its functions
// receives the address of the pointer in the instance as `this`, subtracts the offset of the
// pointer to get the instance, and calls the method of the class. `NativeMemberFunc` marks the
// type of a function that is called through a virtual table, and
// `lowerNativeCallingConvention` gives such a function the calling convention of a C++ member
// function.
//
// The pass works in this order (see `ClassTypeLoweringContext::processModule`):
//
// 1. It collects the instructions that operate on an object, together with the class of an
//    instance or the COM interface of a reference, which only the `ClassRef` or `ComPtr` type
//    of the operand tells. A function that holds one of them accesses the memory of an object
//    from here on, so the pass removes the `ReadNone` decoration from it and from its callers.
// 2. It makes the struct of each class and of each type of array object, and replaces each
//    `ClassRef`, each `RuntimeArrayObject` and each reference to a COM interface with a
//    pointer.
// 3. It makes the virtual tables of each class that implements a COM interface. The layout of
//    a struct is known from here on, because its fields that hold references are pointers now.
// 4. It lowers the collected instructions.
// 5. It replaces each class with its struct.
#include "slang-ir-lower-class-types.h"

#include "core/slang-char-util.h"
#include "slang-ir-lower-buffer-element-type.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-layout.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"
#include "slang/slang-rich-diagnostics.h"
#include "slang/slang-target-program.h"

namespace Slang
{
namespace
{

/// A leaf policy that adds no value to the ones `IRBuilder::emitDefaultConstruct` has. We pass
/// it because the builder fills a long array with a loop for a caller that has a leaf policy,
/// where it otherwise makes the array a single `DefaultConstruct`.
struct NoLeafValuePolicy : DefaultConstructLeafPolicy
{
    IRInst* emitLeafValue(IRBuilder&, IRType*) const override { return nullptr; }
};

/// The state of lowering the classes of one module: the types and the functions that the pass
/// has added to the module so far.
struct ClassTypeLoweringContext
{
    ClassTypeLoweringContext(IRModule* module, TargetProgram* targetProgram, DiagnosticSink* sink)
        : m_module(module), m_targetProgram(targetProgram), m_sink(sink)
    {
    }

    /// An instruction that operates on an object: on an instance of the class `classType`, on
    /// an object behind a reference to the COM interface `comInterface`, or on an array object,
    /// in which case both are null. The conversion of an instance of a class to a COM interface
    /// has both.
    struct ObjectInst
    {
        IRInst* inst;
        IRClassDataType* classType;
        IRInterfaceType* comInterface = nullptr;
    };

    /// A COM interface that a class implements.
    struct ComInterfaceOfClass
    {
        /// The witness table of the class for the interface, which names the methods of the
        /// class that implement the methods of the interface.
        IRWitnessTable* witnessTable = nullptr;
        IRInterfaceType* interfaceType = nullptr;
        /// The key and the offset of the field of the struct of the class that points at the
        /// virtual table. The address of the field is the reference to the interface.
        IRStructKey* key = nullptr;
        IRIntegerValue offset = 0;
        /// The virtual table of the class for the interface.
        IRGlobalVar* vtable = nullptr;
    };

    /// Return the COM interface that a value of `type` is a reference to, or null when `type`
    /// is another type. The reference is a `ComPtr`, which the generated code counts, or a
    /// `NativePtr`, which it does not.
    static IRInterfaceType* getReferencedComInterface(IRType* type)
    {
        type = (IRType*)unwrapAttributedType(type);
        if (!as<IRComPtrType>(type) && !as<IRNativePtrType>(type))
            return nullptr;
        auto interfaceType = as<IRInterfaceType>(type->getOperand(0));
        if (!interfaceType || !interfaceType->findDecoration<IRComInterfaceDecoration>())
            return nullptr;
        return interfaceType;
    }

    /// Add the instructions under `parent` that operate on an instance of a class, on an object
    /// behind a COM interface or on an array object to `outInsts`.
    void collectObjectInsts(IRInst* parent, List<ObjectInst>& outInsts)
    {
        for (auto child : parent->getChildren())
        {
            IRType* referenceType = nullptr;
            switch (child->getOp())
            {
            case kIROp_Generic:
                // No back end emits a generic that remains in the module, and the types in it
                // are not concrete.
                continue;
            case kIROp_Call:
                // A call of a method of a COM interface looks the method up in the reference
                // to the object, which stands for the virtual table of the object.
                if (auto lookup = as<IRLookupWitnessMethod>(cast<IRCall>(child)->getCallee()))
                {
                    if (auto comInterface =
                            getReferencedComInterface(lookup->getWitnessTable()->getDataType()))
                        outInsts.add(ObjectInst{child, nullptr, comInterface});
                }
                continue;
            case kIROp_MakeExistential:
                // The conversion of an instance of a class, or of a reference to a derived
                // interface, to a COM interface.
                if (auto comInterface = getReferencedComInterface(child->getDataType()))
                {
                    outInsts.add(ObjectInst{
                        child,
                        getReferencedClassDataType(child->getOperand(0)->getDataType()),
                        comInterface});
                }
                continue;
            case kIROp_AllocObj:
            case kIROp_AllocRuntimeArrayObject:
                referenceType = child->getDataType();
                break;
            case kIROp_Retain:
            case kIROp_Release:
            case kIROp_FreeObject:
            case kIROp_BeginDeinit:
            case kIROp_EndDeinit:
            case kIROp_GetRuntimeArrayObjectCount:
            case kIROp_GetRuntimeArrayObjectElementPtr:
            case kIROp_TakeRuntimeArrayObjectElement:
                referenceType = child->getOperand(0)->getDataType();
                break;
            case kIROp_IsUniquelyReferenced:
                // The operand is the address of the reference.
                referenceType =
                    cast<IRPtrTypeBase>(child->getOperand(0)->getDataType())->getValueType();
                break;
            default:
                collectObjectInsts(child, outInsts);
                continue;
            }

            // A counted reference can also refer to a COM interface, whose object counts its
            // references itself.
            if (auto classType = getReferencedClassDataType(referenceType))
                outInsts.add(ObjectInst{child, classType});
            else if (auto comInterface = getReferencedComInterface(referenceType))
                outInsts.add(ObjectInst{child, nullptr, comInterface});
            else if (as<IRRuntimeArrayObjectType>(unwrapAttributedType(referenceType)))
                outInsts.add(ObjectInst{child, nullptr});
        }
    }

    /// Create the struct of the object header, which every instance begins with.
    void createObjectHeaderType()
    {
        // The header is the IR form of `SlangObjectHeader` (slang-host-object-runtime.h): the
        // reference count, and a pointer that is reserved for run-time type information.
        IRBuilder builder(m_module);
        builder.setInsertInto(m_module->getModuleInst());
        m_countType = builder.getInt64Type();

        m_headerType = builder.createStructType();
        builder.addNameHintDecoration(m_headerType, UnownedStringSlice("SlangObjectHeader"));

        m_referenceCountKey = builder.createStructKey();
        builder.addNameHintDecoration(m_referenceCountKey, UnownedStringSlice("referenceCount"));
        builder.createStructField(m_headerType, m_referenceCountKey, m_countType);

        auto typeInfoKey = builder.createStructKey();
        builder.addNameHintDecoration(typeInfoKey, UnownedStringSlice("typeInfo"));
        builder.createStructField(
            m_headerType,
            typeInfoKey,
            builder.getPtrType(builder.getVoidType()));

        m_headerKey = builder.createStructKey();
        builder.addNameHintDecoration(m_headerKey, UnownedStringSlice("header"));

        m_headerPtrType = builder.getPtrType(m_headerType);
        IRType* destroyParamType = m_headerPtrType;
        m_destroyFuncType = builder.getFuncType(1, &destroyParamType, builder.getVoidType());
    }

    /// Create the struct of `classType`: the object header, a pointer to a virtual table for
    /// each COM interface that the class implements, and the fields of the class.
    IRStructType* createStructOfClass(IRClassDataType* classType)
    {
        IRBuilder builder(m_module);
        builder.setInsertBefore(classType);
        auto structType = builder.createStructType();
        builder.createStructField(structType, m_headerKey, m_headerType);

        // The pointers to the virtual tables are in the order of the `COMWitnessDecoration`s of
        // the class, which is the order of the base classes of the `ComInterfaces` member that
        // host C++ gives the class, so both back ends lay an instance out the same way.
        List<ComInterfaceOfClass> comInterfaces;
        for (auto decoration : classType->getDecorations())
        {
            auto comWitnessDecoration = as<IRCOMWitnessDecoration>(decoration);
            if (!comWitnessDecoration)
                continue;
            ComInterfaceOfClass comInterface;
            comInterface.witnessTable =
                cast<IRWitnessTable>(comWitnessDecoration->getWitnessTable());
            comInterface.interfaceType =
                cast<IRInterfaceType>(comInterface.witnessTable->getConformanceType());
            comInterface.key = builder.createStructKey();
            if (auto nameHint = comInterface.interfaceType->findDecoration<IRNameHintDecoration>())
                builder.addNameHintDecoration(comInterface.key, nameHint->getName());
            builder.createStructField(
                structType,
                comInterface.key,
                builder.getPtrType(getComVTableType(comInterface.interfaceType)));
            m_comInterfaceKeys.add(comInterface.witnessTable, comInterface.key);
            comInterfaces.add(comInterface);
        }
        if (comInterfaces.getCount() != 0)
            m_comInterfacesOfClasses.add(classType, comInterfaces);

        // A field keeps its key, so the instructions that address the field of an instance
        // address the field of the struct without a change.
        List<IRStructField*> fields;
        for (auto field : classType->getFields())
            fields.add(field);
        for (auto field : fields)
        {
            field->removeFromParent();
            field->insertAtEnd(structType);
        }
        return structType;
    }

    /// Replace every `ClassRef` type of `classType` with the pointer to `structType`.
    void replaceClassRefTypes(IRClassDataType* classType, IRStructType* structType)
    {
        IRBuilder builder(m_module);
        builder.setInsertInto(m_module->getModuleInst());
        auto ptrType = builder.getPtrType(structType);

        // We collect the types before replacing any, because a replacement changes the list
        // of uses.
        List<IRInst*> classRefTypes;
        for (auto use = classType->firstUse; use; use = use->nextUse)
        {
            if (as<IRClassRefType>(use->getUser()))
                classRefTypes.add(use->getUser());
        }
        for (auto classRefType : classRefTypes)
        {
            classRefType->replaceUsesWith(ptrType);
            classRefType->removeAndDeallocate();
        }
    }

    /// Replace `classType`, whose fields `structType` holds by now, with `structType`.
    void replaceClassType(IRClassDataType* classType, IRStructType* structType)
    {
        // The struct takes the name and the other decorations of the class. The destroy
        // function is the exception: the lowered releases name it, and a struct has none.
        classType->transferDecorationsTo(structType);
        if (auto destroyDecoration =
                structType->findDecoration<IRObjectDestroyFunctionDecoration>())
            destroyDecoration->removeAndDeallocate();
        classType->replaceUsesWith(structType);
        classType->removeAndDeallocate();
    }

    /// Create the struct of the header of an array object, which every array object begins
    /// with.
    void createArrayObjectHeaderType()
    {
        // The header is the IR form of `SlangRuntimeArrayObjectHeader`
        // (slang-host-object-runtime.h): the object header, the number of elements, and the
        // function that destroys the object when its last reference is dropped.
        IRBuilder builder(m_module);
        builder.setInsertInto(m_module->getModuleInst());

        m_arrayHeaderType = builder.createStructType();
        builder.addNameHintDecoration(
            m_arrayHeaderType,
            UnownedStringSlice("SlangRuntimeArrayObjectHeader"));
        builder.createStructField(m_arrayHeaderType, m_headerKey, m_headerType);

        m_elementCountKey = builder.createStructKey();
        builder.addNameHintDecoration(m_elementCountKey, UnownedStringSlice("elementCount"));
        builder.createStructField(m_arrayHeaderType, m_elementCountKey, m_countType);

        m_arrayDestroyKey = builder.createStructKey();
        builder.addNameHintDecoration(m_arrayDestroyKey, UnownedStringSlice("destroy"));
        builder.createStructField(m_arrayHeaderType, m_arrayDestroyKey, m_destroyFuncType);

        m_elementsKey = builder.createStructKey();
        builder.addNameHintDecoration(m_elementsKey, UnownedStringSlice("elements"));

        m_arrayHeaderPtrType = builder.getPtrType(m_arrayHeaderType);
    }

    /// Replace `arrayType` with the pointer to a struct of an array object with its element
    /// type: the header of an array object, followed by the elements.
    void replaceArrayObjectType(IRRuntimeArrayObjectType* arrayType)
    {
        IRBuilder builder(m_module);
        builder.setInsertInto(m_module->getModuleInst());

        // The elements are an array without a size at the end of the struct, so the layout
        // rules of the target place the first element at the first offset behind the header
        // that suits the alignment of an element, as the host C++ prelude does. The field is
        // also what remembers the element type once the array type is gone.
        auto structType = builder.createStructType();
        builder.addNameHintDecoration(structType, UnownedStringSlice("SlangRuntimeArrayObject"));
        builder.createStructField(structType, m_headerKey, m_arrayHeaderType);
        builder.createStructField(
            structType,
            m_elementsKey,
            builder.getUnsizedArrayType(arrayType->getElementType()));
        m_arrayStructTypes.add(structType);

        arrayType->replaceUsesWith(builder.getPtrType(structType));
        arrayType->removeAndDeallocate();
    }

    /// Return the struct of the array object that `reference` refers to. The type of
    /// `reference` is lowered already.
    IRStructType* getStructOfArrayObject(IRInst* reference)
    {
        auto ptrType = cast<IRPtrType>(unwrapAttributedType(reference->getDataType()));
        auto structType = cast<IRStructType>(ptrType->getValueType());
        SLANG_ASSERT(m_arrayStructTypes.contains(structType));
        return structType;
    }

    /// Emit the address of the element at `index` of the array object that `array` refers to.
    IRInst* emitArrayObjectElementAddress(IRBuilder& builder, IRInst* array, IRInst* index)
    {
        auto elementsField = findStructField(getStructOfArrayObject(array), m_elementsKey);
        auto elementsType = cast<IRUnsizedArrayType>(elementsField->getFieldType());
        auto elements =
            builder.emitFieldAddress(builder.getPtrType(elementsType), array, m_elementsKey);
        return builder.emitElementAddress(
            builder.getPtrType(elementsType->getElementType()),
            elements,
            index);
    }

    /// Emit the value of `type` whose every part is zero, which is the value that an element
    /// of a new array object has.
    IRInst* emitZeroValue(IRBuilder& builder, IRType* type)
    {
        // The default value that the builder makes is zero in every part. With `fallback`, a
        // part that the builder has no value for becomes a `DefaultConstruct`, which stands
        // for an undefined value and which the LLVM back end does not emit, so we ask for a
        // value without one and require that every part of the type has a value.
        NoLeafValuePolicy policy;
        auto zero = builder.emitDefaultConstruct(type, false, &policy);
        SLANG_RELEASE_ASSERT(zero);
        return zero;
    }

    /// Return the rules that the target lays out memory behind a pointer with, which the back
    /// end uses for the fields of an object as well.
    IRTypeLayoutRules* getObjectLayoutRules(IRBuilder& builder)
    {
        return getTypeLayoutRuleForBuffer(
            m_targetProgram,
            builder.getPtrType(builder.getVoidType()));
    }

    /// Return the size and the alignment that `type` has in an object.
    IRSizeAndAlignment getLayoutInObject(IRBuilder& builder, IRType* type)
    {
        IRSizeAndAlignment layout;
        SLANG_RELEASE_ASSERT(SLANG_SUCCEEDED(getSizeAndAlignment(
            m_targetProgram->getTargetReq(),
            getObjectLayoutRules(builder),
            type,
            &layout)));
        return layout;
    }

    // ## Functions that the lowered code calls
    //
    // Counting a reference is a few instructions, and a program does it all the time, so the
    // pass emits `retain`, `release` and `isUniquelyReferenced` as functions of the module,
    // where the back end can inline them. They are the IR form of `slang_retainObject`,
    // `slang_releaseObject` and `slang_isUniquelyReferenced` in `slang-host-object-runtime.h`,
    // and of `slang_releaseRuntimeArrayObject` in the host C++ prelude. The other operations
    // are calls of the object runtime of `slang-rt` (`slang-rt-object.h`).

    /// Start a function of the type `funcType` with the name hint `name`. `builder` is left in
    /// the entry block, and `outParams` receives the parameters.
    IRFunc* beginHelperFunc(
        IRBuilder& builder,
        UnownedStringSlice name,
        IRFuncType* funcType,
        IRInst** outParams)
    {
        builder.setInsertInto(m_module->getModuleInst());
        auto func = builder.createFunc();
        func->setFullType(funcType);
        builder.addNameHintDecoration(func, name);

        builder.setInsertInto(func);
        builder.emitBlock();
        for (UInt i = 0; i < funcType->getParamCount(); i++)
            outParams[i] = builder.emitParam(funcType->getParamType(i));
        return func;
    }

    /// Start a function with the name hint `name` that takes `paramCount` parameters of
    /// `paramTypes` and returns `resultType`. `builder` is left in the entry block, and
    /// `outParams` receives the parameters.
    IRFunc* beginHelperFunc(
        IRBuilder& builder,
        const char* name,
        UInt paramCount,
        IRType* const* paramTypes,
        IRType* resultType,
        IRInst** outParams)
    {
        return beginHelperFunc(
            builder,
            UnownedStringSlice(name),
            builder.getFuncType(paramCount, paramTypes, resultType),
            outParams);
    }

    /// Declare the function `name` of the object runtime, which takes `paramCount` parameters
    /// of `paramTypes` and returns `resultType`.
    IRFunc* declareRuntimeFunc(
        const char* name,
        UInt paramCount,
        IRType* const* paramTypes,
        IRType* resultType)
    {
        IRBuilder builder(m_module);
        builder.setInsertInto(m_module->getModuleInst());
        auto func = builder.createFunc();
        func->setFullType(builder.getFuncType(paramCount, paramTypes, resultType));
        builder.addNameHintDecoration(func, UnownedStringSlice(name));
        // The function has the name `name` in the object code, as a function that the program
        // declares with `__extern_cpp` has.
        builder.addExternCppDecoration(func, UnownedStringSlice(name));
        return func;
    }

    /// Emit the address of the reference count of the object whose header `header` points at.
    IRInst* emitReferenceCountAddress(IRBuilder& builder, IRInst* header)
    {
        return builder.emitFieldAddress(
            builder.getPtrType(m_countType),
            header,
            m_referenceCountKey);
    }

    /// Emit the atomic instruction `op` on the reference count at `countAddress`. `value` is
    /// the operand of the instruction, if it takes one, and `order` is its memory order.
    IRInst* emitAtomicCountInst(
        IRBuilder& builder,
        IROp op,
        IRType* resultType,
        IRInst* countAddress,
        IRInst* value,
        IRMemoryOrder order)
    {
        List<IRInst*> args;
        args.add(countAddress);
        if (value)
            args.add(value);
        args.add(builder.getIntValue(builder.getIntType(), IRIntegerValue(order)));
        return builder.emitIntrinsicInst(resultType, op, args.getCount(), args.getBuffer());
    }

    /// Return the function that adds a reference to an object and returns the new count, and
    /// create it on the first request.
    IRFunc* getRetainObjectFunc()
    {
        if (m_retainObjectFunc)
            return m_retainObjectFunc;

        //     func _retainObject(%object : Ptr(%ObjectHeader)) -> Int64
        //     {
        //         %count = 0
        //         if (%object != null)
        //             %count = atomicAdd(&%object.referenceCount, 1, relaxed) + 1
        //         return %count
        //     }
        //
        // A thread retains an object through a reference that it already holds, so the count
        // cannot drop to zero while the increment runs, and the increment needs no ordering
        // against the other operations on the object. `atomicAdd` gives the count from before
        // the increment. The `addRef` of a COM interface that a class implements returns the
        // new count, which is the only caller that uses the result.
        IRBuilder builder(m_module);
        IRInst* object = nullptr;
        m_retainObjectFunc =
            beginHelperFunc(builder, "_retainObject", 1, &m_headerPtrType, m_countType, &object);
        auto count = builder.emitVar(m_countType);
        builder.emitStore(count, builder.getIntValue(m_countType, 0));

        IRBlock* retainBlock = nullptr;
        IRBlock* afterBlock = nullptr;
        builder.emitIfWithBlocks(
            builder.emitNeq(object, builder.getNullPtrValue(m_headerPtrType)),
            retainBlock,
            afterBlock);
        auto oldCount = emitAtomicCountInst(
            builder,
            kIROp_AtomicAdd,
            m_countType,
            emitReferenceCountAddress(builder, object),
            builder.getIntValue(m_countType, 1),
            kIRMemoryOrder_Relaxed);
        builder.emitStore(
            count,
            builder.emitAdd(m_countType, oldCount, builder.getIntValue(m_countType, 1)));
        builder.emitBranch(afterBlock);

        builder.setInsertInto(afterBlock);
        builder.emitReturn(builder.emitLoad(count));
        return m_retainObjectFunc;
    }

    /// Return the function that drops a reference to an object, destroys the object when that
    /// was the last one and returns the new count, and create it on the first request.
    IRFunc* getReleaseObjectFunc()
    {
        if (m_releaseObjectFunc)
            return m_releaseObjectFunc;

        //     func _releaseObject(%object : Ptr(%ObjectHeader), %destroy : Func(Void, ...)) ->
        //     Int64
        //     {
        //         %count = 0
        //         if (%object != null)
        //         {
        //             %count = atomicSub(&%object.referenceCount, 1, acquireRelease) - 1
        //             if (%count == 0)
        //                 _slang_rt_destroy_object(%object, %destroy)
        //         }
        //         return %count
        //     }
        //
        // The thread that drops the last reference destroys the object, so its decrement has
        // to observe everything that other threads wrote to the object before they dropped
        // theirs. `atomicSub` gives the count from before the decrement. The object runtime
        // runs `%destroy`, the destroy function of the class, and bounds the depth of the
        // calls when an object releases the next one of a long chain. The `release` of a COM
        // interface that a class implements returns the new count, which is the only caller
        // that uses the result.
        IRBuilder builder(m_module);
        IRType* paramTypes[] = {m_headerPtrType, m_destroyFuncType};
        IRInst* params[2] = {};
        m_releaseObjectFunc =
            beginHelperFunc(builder, "_releaseObject", 2, paramTypes, m_countType, params);
        auto object = params[0];
        auto count = builder.emitVar(m_countType);
        builder.emitStore(count, builder.getIntValue(m_countType, 0));

        IRBlock* releaseBlock = nullptr;
        IRBlock* afterBlock = nullptr;
        builder.emitIfWithBlocks(
            builder.emitNeq(object, builder.getNullPtrValue(m_headerPtrType)),
            releaseBlock,
            afterBlock);
        auto oldCount = emitAtomicCountInst(
            builder,
            kIROp_AtomicSub,
            m_countType,
            emitReferenceCountAddress(builder, object),
            builder.getIntValue(m_countType, 1),
            kIRMemoryOrder_AcquireRelease);
        builder.emitStore(
            count,
            builder.emitSub(m_countType, oldCount, builder.getIntValue(m_countType, 1)));

        IRBlock* destroyBlock = nullptr;
        IRBlock* afterDestroyBlock = nullptr;
        builder.emitIfWithBlocks(
            builder.emitEql(oldCount, builder.getIntValue(m_countType, 1)),
            destroyBlock,
            afterDestroyBlock);
        builder.emitCallInst(builder.getVoidType(), getDestroyObjectFunc(), 2, params);
        builder.emitBranch(afterDestroyBlock);

        builder.setInsertInto(afterDestroyBlock);
        builder.emitBranch(afterBlock);

        builder.setInsertInto(afterBlock);
        builder.emitReturn(builder.emitLoad(count));
        return m_releaseObjectFunc;
    }

    /// Return the function that drops a reference to an array object and destroys the object
    /// when that was the last one, and create it on the first request.
    IRFunc* getReleaseArrayObjectFunc()
    {
        if (m_releaseArrayObjectFunc)
            return m_releaseArrayObjectFunc;

        //     func _releaseRuntimeArrayObject(%array : Ptr(%ArrayObjectHeader))
        //     {
        //         if (%array != null)
        //             _releaseObject(bitCast(%array), load(&%array.destroy))
        //     }
        //
        // A release of a class reference names the destroy function of the class. An array
        // object has no class, so it remembers the destroy function it was allocated with. The
        // function reads it before the count drops, because another thread can free the object
        // as soon as this reference is gone.
        auto releaseObjectFunc = getReleaseObjectFunc();

        IRBuilder builder(m_module);
        IRInst* array = nullptr;
        m_releaseArrayObjectFunc = beginHelperFunc(
            builder,
            "_releaseRuntimeArrayObject",
            1,
            &m_arrayHeaderPtrType,
            builder.getVoidType(),
            &array);

        IRBlock* releaseBlock = nullptr;
        IRBlock* afterBlock = nullptr;
        builder.emitIfWithBlocks(
            builder.emitNeq(array, builder.getNullPtrValue(m_arrayHeaderPtrType)),
            releaseBlock,
            afterBlock);
        auto destroyAddress = builder.emitFieldAddress(
            builder.getPtrType(m_destroyFuncType),
            array,
            m_arrayDestroyKey);
        IRInst* args[] = {
            builder.emitBitCast(m_headerPtrType, array),
            builder.emitLoad(destroyAddress)};
        builder.emitCallInst(m_countType, releaseObjectFunc, 2, args);
        builder.emitBranch(afterBlock);

        builder.setInsertInto(afterBlock);
        builder.emitReturn();
        return m_releaseArrayObjectFunc;
    }

    /// Return the function that tells whether an object has exactly one reference, and create
    /// it on the first request.
    IRFunc* getIsUniquelyReferencedFunc()
    {
        if (m_isUniquelyReferencedFunc)
            return m_isUniquelyReferencedFunc;

        //     func _isUniquelyReferenced(%object : Ptr(%ObjectHeader)) -> Bool
        //     {
        //         %result = false
        //         if (%object != null)
        //             %result = atomicLoad(&%object.referenceCount, acquire) == 1
        //         return %result
        //     }
        //
        // A null reference is not unique. A thread that dropped its reference may have written
        // to the object before, and the caller is about to use the object as its own, so the
        // load has to observe those writes.
        IRBuilder builder(m_module);
        IRInst* object = nullptr;
        m_isUniquelyReferencedFunc = beginHelperFunc(
            builder,
            "_isUniquelyReferenced",
            1,
            &m_headerPtrType,
            builder.getBoolType(),
            &object);
        auto result = builder.emitVar(builder.getBoolType());
        builder.emitStore(result, builder.getBoolValue(false));

        IRBlock* loadBlock = nullptr;
        IRBlock* afterBlock = nullptr;
        builder.emitIfWithBlocks(
            builder.emitNeq(object, builder.getNullPtrValue(m_headerPtrType)),
            loadBlock,
            afterBlock);
        auto count = emitAtomicCountInst(
            builder,
            kIROp_AtomicLoad,
            m_countType,
            emitReferenceCountAddress(builder, object),
            nullptr,
            kIRMemoryOrder_Acquire);
        builder.emitStore(result, builder.emitEql(count, builder.getIntValue(m_countType, 1)));
        builder.emitBranch(afterBlock);

        builder.setInsertInto(afterBlock);
        builder.emitReturn(builder.emitLoad(result));
        return m_isUniquelyReferencedFunc;
    }

    /// Return the declaration of `_slang_rt_alloc_object`, and add it to the module on the
    /// first request.
    IRFunc* getAllocObjectFunc()
    {
        if (!m_allocObjectFunc)
        {
            IRBuilder builder(m_module);
            auto sizeType = builder.getBasicType(BaseType::UIntPtr);
            IRType* paramTypes[] = {sizeType, sizeType};
            m_allocObjectFunc =
                declareRuntimeFunc("_slang_rt_alloc_object", 2, paramTypes, m_headerPtrType);
        }
        return m_allocObjectFunc;
    }

    /// Return the declaration of `_slang_rt_alloc_array_object`, and add it to the module on
    /// the first request.
    IRFunc* getAllocArrayObjectFunc()
    {
        if (!m_allocArrayObjectFunc)
        {
            IRBuilder builder(m_module);
            auto sizeType = builder.getBasicType(BaseType::UIntPtr);
            IRType* paramTypes[] = {m_countType, sizeType, sizeType, sizeType, m_destroyFuncType};
            m_allocArrayObjectFunc = declareRuntimeFunc(
                "_slang_rt_alloc_array_object",
                5,
                paramTypes,
                m_arrayHeaderPtrType);
        }
        return m_allocArrayObjectFunc;
    }

    /// Return the declaration of `_slang_rt_free_object`, and add it to the module on the
    /// first request.
    IRFunc* getFreeObjectFunc()
    {
        if (!m_freeObjectFunc)
        {
            IRBuilder builder(m_module);
            m_freeObjectFunc = declareRuntimeFunc(
                "_slang_rt_free_object",
                1,
                &m_headerPtrType,
                builder.getVoidType());
        }
        return m_freeObjectFunc;
    }

    /// Return the declaration of `_slang_rt_destroy_object`, and add it to the module on the
    /// first request.
    IRFunc* getDestroyObjectFunc()
    {
        if (!m_destroyObjectFunc)
        {
            IRBuilder builder(m_module);
            IRType* paramTypes[] = {m_headerPtrType, m_destroyFuncType};
            m_destroyObjectFunc = declareRuntimeFunc(
                "_slang_rt_destroy_object",
                2,
                paramTypes,
                builder.getVoidType());
        }
        return m_destroyObjectFunc;
    }

    /// Return the declaration of `_slang_rt_end_deinit`, and add it to the module on the first
    /// request.
    IRFunc* getEndDeinitFunc()
    {
        if (!m_endDeinitFunc)
        {
            IRBuilder builder(m_module);
            IRType* paramTypes[] = {m_headerPtrType, builder.getNativeStringType()};
            m_endDeinitFunc =
                declareRuntimeFunc("_slang_rt_end_deinit", 2, paramTypes, builder.getVoidType());
        }
        return m_endDeinitFunc;
    }

    /// Return the destroy function of `classType`, which runs when the last reference to an
    /// instance is dropped.
    IRInst* getDestroyFuncOfClass(IRClassDataType* classType)
    {
        auto destroyDecoration = classType->findDecoration<IRObjectDestroyFunctionDecoration>();
        SLANG_RELEASE_ASSERT(destroyDecoration);
        return destroyDecoration->getDestroyFunc();
    }

    // ## COM interfaces
    //
    // A reference to a COM interface is the address of a pointer to a virtual table. The table
    // is a struct of function pointers: the three methods of `ISlangUnknown`, the methods of
    // the base interface, and the methods of the interface itself, which is the order that a
    // C++ compiler gives the virtual functions of the class that host C++ emits for the
    // interface. A field of the struct has the key of the method as its key, so the key that
    // a call looks a method up with addresses the method in the virtual table as well.

    /// Add a field of `type` with the name hint `name` to `structType`, and return its key.
    IRStructKey* addNamedField(
        IRBuilder& builder,
        IRStructType* structType,
        const char* name,
        IRType* type)
    {
        auto key = builder.createStructKey();
        builder.addNameHintDecoration(key, UnownedStringSlice(name));
        builder.createStructField(structType, key, type);
        return key;
    }

    /// Create the virtual table of `ISlangUnknown`, which the virtual table of every COM
    /// interface begins with. `getComVTableType` creates it for the first COM interface, so a
    /// module without one has none of the types below.
    void createComUnknownVTableType()
    {
        IRBuilder builder(m_module);
        builder.setInsertInto(m_module->getModuleInst());
        m_voidPtrType = builder.getPtrType(builder.getVoidType());
        auto memberFuncAttr = builder.getAttr(kIROp_NativeMemberFuncAttr);

        // The methods are `SlangResult queryInterface(SlangUUID const& uuid, void** outObject)`,
        // `uint32_t addRef()` and `uint32_t release()`, each with `this` as its first parameter.
        IRType* queryInterfaceParamTypes[] = {
            m_voidPtrType,
            m_voidPtrType,
            builder.getPtrType(m_voidPtrType)};
        auto queryInterfaceFuncType =
            builder.getFuncType(3, queryInterfaceParamTypes, builder.getIntType(), memberFuncAttr);
        m_comCountFuncType =
            builder.getFuncType(1, &m_voidPtrType, builder.getUIntType(), memberFuncAttr);

        m_comUnknownVTableType = builder.createStructType();
        builder.addNameHintDecoration(
            m_comUnknownVTableType,
            UnownedStringSlice("ISlangUnknown_vtable"));
        m_queryInterfaceKey = addNamedField(
            builder,
            m_comUnknownVTableType,
            "queryInterface",
            queryInterfaceFuncType);
        m_addRefKey = addNamedField(builder, m_comUnknownVTableType, "addRef", m_comCountFuncType);
        m_releaseKey =
            addNamedField(builder, m_comUnknownVTableType, "release", m_comCountFuncType);

        m_comReferenceType = builder.getPtrType(builder.getPtrType(m_comUnknownVTableType));
    }

    /// Return the interface that the COM interface `interfaceType` inherits from, or null when
    /// it inherits from `ISlangUnknown` alone.
    IRInterfaceType* getBaseOfComInterface(IRInterfaceType* interfaceType)
    {
        // The virtual table of an interface begins with the virtual table of its base, which
        // is what makes a reference to the interface a reference to the base as well. That
        // holds for one base that is a COM interface. Host C++ emits an interface with more
        // bases as a class with several base classes, which a C++ compiler rejects where the
        // program converts a reference to it to `ISlangUnknown`.
        IRInterfaceType* base = nullptr;
        bool hasUnsupportedBase = false;
        for (UInt i = 0; i < interfaceType->getOperandCount(); i++)
        {
            auto entry = cast<IRInterfaceRequirementEntry>(interfaceType->getOperand(i));
            auto witnessTableType = as<IRWitnessTableTypeBase>(entry->getRequirementVal());
            if (!witnessTableType)
                continue;
            auto baseOfEntry = as<IRInterfaceType>(witnessTableType->getConformanceType());
            if (base || !baseOfEntry || !baseOfEntry->findDecoration<IRComInterfaceDecoration>())
                hasUnsupportedBase = true;
            else
                base = baseOfEntry;
        }
        if (hasUnsupportedBase)
        {
            m_sink->diagnose(Diagnostics::ComInterfaceBasesNotSupportedOnTarget{
                .interfaceType = interfaceType,
                .location = interfaceType->sourceLoc});
        }
        return base;
    }

    /// Return the struct of the virtual table of the COM interface `interfaceType`, and create
    /// it on the first request.
    IRStructType* getComVTableType(IRInterfaceType* interfaceType)
    {
        if (auto vtableType = m_comVTableTypes.tryGetValue(interfaceType))
            return *vtableType;
        if (!m_comUnknownVTableType)
            createComUnknownVTableType();

        IRBuilder builder(m_module);
        builder.setInsertInto(m_module->getModuleInst());
        auto vtableType = builder.createStructType();
        m_comVTableTypes.add(interfaceType, vtableType);
        if (auto nameHint = interfaceType->findDecoration<IRNameHintDecoration>())
        {
            StringBuilder name;
            name << nameHint->getName() << "_vtable";
            builder.addNameHintDecoration(vtableType, name.getUnownedSlice());
        }

        auto base = getBaseOfComInterface(interfaceType);
        auto baseVTableType = base ? getComVTableType(base) : m_comUnknownVTableType;
        for (auto field : baseVTableType->getFields())
            builder.createStructField(vtableType, field->getKey(), field->getFieldType());

        // `lowerComInterfaces` has given each method the types that native code passes. The
        // first parameter is `this`, which a function of a virtual table receives as the
        // address of the pointer to the table, whatever the object behind it is.
        auto memberFuncAttr = builder.getAttr(kIROp_NativeMemberFuncAttr);
        for (UInt i = 0; i < interfaceType->getOperandCount(); i++)
        {
            auto entry = cast<IRInterfaceRequirementEntry>(interfaceType->getOperand(i));
            auto methodType = as<IRFuncType>(entry->getRequirementVal());
            if (!methodType)
                continue;
            SLANG_RELEASE_ASSERT(methodType->getParamCount() != 0);
            List<IRType*> paramTypes;
            paramTypes.add(m_voidPtrType);
            for (UInt p = 1; p < methodType->getParamCount(); p++)
                paramTypes.add(methodType->getParamType(p));
            builder.createStructField(
                vtableType,
                cast<IRStructKey>(entry->getRequirementKey()),
                builder.getFuncType(
                    paramTypes.getCount(),
                    paramTypes.getBuffer(),
                    methodType->getResultType(),
                    memberFuncAttr));
        }
        return vtableType;
    }

    /// Replace `referenceType`, a `ComPtr` or a `NativePtr` of a COM interface, with the type
    /// of a pointer to a pointer to the virtual table of the interface.
    void replaceComReferenceType(IRType* referenceType)
    {
        IRBuilder builder(m_module);
        builder.setInsertInto(m_module->getModuleInst());
        auto vtableType = getComVTableType(getReferencedComInterface(referenceType));
        referenceType->replaceUsesWith(builder.getPtrType(builder.getPtrType(vtableType)));
        referenceType->removeAndDeallocate();
    }

    /// Emit a call of `addRef` or `release`, whichever `key` is the key of, on the object
    /// behind the COM reference `object`, and return the count that the method returns.
    IRInst* emitComCountCall(IRBuilder& builder, IRInst* object, IRStructKey* key)
    {
        auto vtable = builder.emitLoad(object);
        auto method = builder.emitLoad(
            builder.emitFieldAddress(builder.getPtrType(m_comCountFuncType), vtable, key));
        IRInst* thisArg = builder.emitBitCast(m_voidPtrType, object);
        return builder.emitCallInst(builder.getUIntType(), method, 1, &thisArg);
    }

    /// Create the function `name`, which calls `addRef` or `release`, whichever `key` is the
    /// key of, on the object behind a COM reference.
    IRFunc* createComCountFunc(const char* name, IRStructKey* key)
    {
        //     func _retainComObject(%object : Ptr(Ptr(%ISlangUnknown_vtable)))
        //     {
        //         if (%object != null)
        //             call load(get_field_addr(load(%object), %addRef))(bitCast(%object))
        //     }
        //
        // The object behind a COM interface counts its references itself, whether a class of
        // this program or code outside it implements the interface. A null reference is
        // ignored, as `slang_retainComObject` and `slang_releaseComObject` of the host C++
        // prelude ignore it.
        IRBuilder builder(m_module);
        IRInst* object = nullptr;
        auto func =
            beginHelperFunc(builder, name, 1, &m_comReferenceType, builder.getVoidType(), &object);

        IRBlock* callBlock = nullptr;
        IRBlock* afterBlock = nullptr;
        builder.emitIfWithBlocks(
            builder.emitNeq(object, builder.getNullPtrValue(m_comReferenceType)),
            callBlock,
            afterBlock);
        emitComCountCall(builder, object, key);
        builder.emitBranch(afterBlock);

        builder.setInsertInto(afterBlock);
        builder.emitReturn();
        return func;
    }

    /// Return the function that adds a reference to the object behind a COM reference, and
    /// create it on the first request.
    IRFunc* getRetainComObjectFunc()
    {
        if (!m_retainComObjectFunc)
            m_retainComObjectFunc = createComCountFunc("_retainComObject", m_addRefKey);
        return m_retainComObjectFunc;
    }

    /// Return the function that drops a reference to the object behind a COM reference, and
    /// create it on the first request.
    IRFunc* getReleaseComObjectFunc()
    {
        if (!m_releaseComObjectFunc)
            m_releaseComObjectFunc = createComCountFunc("_releaseComObject", m_releaseKey);
        return m_releaseComObjectFunc;
    }

    /// Return the function that tells whether the object behind a COM reference has exactly
    /// one reference, and create it on the first request.
    IRFunc* getIsComObjectUniquelyReferencedFunc()
    {
        if (m_isComObjectUniquelyReferencedFunc)
            return m_isComObjectUniquelyReferencedFunc;

        //     func _isComObjectUniquelyReferenced(%object : Ptr(Ptr(%ISlangUnknown_vtable))) ->
        //     Bool
        //     {
        //         %result = false
        //         if (%object != null)
        //         {
        //             addRef(%object)
        //             %result = release(%object) == 1
        //         }
        //         return %result
        //     }
        //
        // A null reference is not unique. The object reports its count only as the result of
        // `addRef` and `release`, so the function adds a reference and drops it again, as
        // `slang_isComObjectUniquelyReferenced` of the host C++ prelude does.
        IRBuilder builder(m_module);
        IRInst* object = nullptr;
        m_isComObjectUniquelyReferencedFunc = beginHelperFunc(
            builder,
            "_isComObjectUniquelyReferenced",
            1,
            &m_comReferenceType,
            builder.getBoolType(),
            &object);
        auto result = builder.emitVar(builder.getBoolType());
        builder.emitStore(result, builder.getBoolValue(false));

        IRBlock* countBlock = nullptr;
        IRBlock* afterBlock = nullptr;
        builder.emitIfWithBlocks(
            builder.emitNeq(object, builder.getNullPtrValue(m_comReferenceType)),
            countBlock,
            afterBlock);
        emitComCountCall(builder, object, m_addRefKey);
        auto count = emitComCountCall(builder, object, m_releaseKey);
        builder.emitStore(
            result,
            builder.emitEql(count, builder.getIntValue(builder.getUIntType(), 1)));
        builder.emitBranch(afterBlock);

        builder.setInsertInto(afterBlock);
        builder.emitReturn(builder.emitLoad(result));
        return m_isComObjectUniquelyReferencedFunc;
    }

    // ## COM interfaces of a class
    //
    // An instance of a class that implements COM interfaces holds a pointer to a virtual table
    // for each of them, and the reference to an interface of the instance is the address of
    // that pointer. The pass makes the virtual table as a global variable. A function of the
    // table receives the address of the pointer as `this`, subtracts the offset of the pointer
    // in the instance to get the instance, and calls the method of the class that the witness
    // table of the class names for the interface. The three methods of `ISlangUnknown`
    // operate on the count in the object header, so the references to the instance and the
    // references to its interfaces share one count, as they do in host C++.

    /// Return the name hint of `inst`, which is empty in a module whose names were stripped.
    static UnownedStringSlice getNameHintOf(IRInst* inst)
    {
        if (auto nameHint = inst->findDecoration<IRNameHintDecoration>())
            return nameHint->getName();
        return UnownedStringSlice();
    }

    /// Return the name hint `<class>.<interface>.<member>` of something that the pass makes
    /// for `comInterface`, an interface of `classType`.
    String getNameOfComMember(
        IRClassDataType* classType,
        const ComInterfaceOfClass& comInterface,
        UnownedStringSlice member)
    {
        // The name hint of the key of a method is `<interface>.<method>`, and the interface
        // is the one that declares the method, which is a base of `comInterface` for a method
        // that `comInterface` inherits.
        StringBuilder name;
        name << getNameHintOf(classType) << "." << getNameHintOf(comInterface.interfaceType) << "."
             << member.tail(member.lastIndexOf('.') + 1);
        return name.produceString();
    }

    /// Return the number that the hexadecimal digits `digits` spell.
    static IRIntegerValue getHexValue(UnownedStringSlice digits)
    {
        IRIntegerValue value = 0;
        for (auto digit : digits)
            value = value * 16 + CharUtil::getHexDigitValue(digit);
        return value;
    }

    /// Return the struct of an entry of the table of the COM interfaces of a class, and create
    /// it on the first request.
    IRStructType* getComInterfaceEntryType()
    {
        if (m_comInterfaceEntryType)
            return m_comInterfaceEntryType;

        // The entry is the IR form of `SlangRtComInterface` (slang-rt-object.h): the identifier
        // of an interface, as the four parts of a `SlangUUID`, and the offset in an instance
        // of the pointer to the virtual table of the interface.
        IRBuilder builder(m_module);
        builder.setInsertInto(m_module->getModuleInst());
        auto byteType = builder.getBasicType(BaseType::UInt8);
        auto shortType = builder.getBasicType(BaseType::UInt16);
        m_comInterfaceEntryType = builder.createStructType();
        builder.addNameHintDecoration(
            m_comInterfaceEntryType,
            UnownedStringSlice("SlangRtComInterface"));
        addNamedField(builder, m_comInterfaceEntryType, "data1", builder.getUIntType());
        addNamedField(builder, m_comInterfaceEntryType, "data2", shortType);
        addNamedField(builder, m_comInterfaceEntryType, "data3", shortType);
        m_guidBytesType =
            builder.getArrayType(byteType, builder.getIntValue(builder.getIntType(), 8));
        addNamedField(builder, m_comInterfaceEntryType, "data4", m_guidBytesType);
        addNamedField(
            builder,
            m_comInterfaceEntryType,
            "offset",
            builder.getBasicType(BaseType::UIntPtr));
        return m_comInterfaceEntryType;
    }

    /// Emit an entry of the table of the COM interfaces of a class: the pointer to the virtual
    /// table of the interface with the identifier `guid`, which is 32 hexadecimal digits, is
    /// `offset` bytes into an instance.
    IRInst* emitComInterfaceEntry(
        IRBuilder& builder,
        UnownedStringSlice guid,
        IRIntegerValue offset)
    {
        SLANG_RELEASE_ASSERT(guid.getLength() == 32);
        auto entryType = getComInterfaceEntryType();
        auto byteType = builder.getBasicType(BaseType::UInt8);
        auto shortType = builder.getBasicType(BaseType::UInt16);
        IRInst* bytes[8];
        for (Index i = 0; i < 8; i++)
            bytes[i] = builder.getIntValue(byteType, getHexValue(guid.subString(16 + i * 2, 2)));
        IRInst* fields[] = {
            builder.getIntValue(builder.getUIntType(), getHexValue(guid.subString(0, 8))),
            builder.getIntValue(shortType, getHexValue(guid.subString(8, 4))),
            builder.getIntValue(shortType, getHexValue(guid.subString(12, 4))),
            builder.emitMakeArray(m_guidBytesType, 8, bytes),
            builder.getIntValue(builder.getBasicType(BaseType::UIntPtr), offset)};
        return builder.emitMakeStruct(entryType, 5, fields);
    }

    /// Create the table of the COM interfaces of a class, which the `queryInterface` of the
    /// class searches. `comInterfaces` are the interfaces of the class.
    IRGlobalVar* createComInterfaceTable(
        IRClassDataType* classType,
        const List<ComInterfaceOfClass>& comInterfaces)
    {
        IRBuilder builder(m_module);
        builder.setInsertInto(m_module->getModuleInst());
        auto entryType = getComInterfaceEntryType();
        auto tableType = builder.getArrayType(
            entryType,
            builder.getIntValue(builder.getIntType(), comInterfaces.getCount() + 1));
        auto table = builder.createGlobalVar(tableType);
        StringBuilder name;
        name << getNameHintOf(classType) << ".comInterfaces";
        builder.addNameHintDecoration(table, name.getUnownedSlice());

        builder.setInsertInto(table);
        builder.emitBlock();

        // Every COM interface derives from `ISlangUnknown`, and COM requires a query for
        // `ISlangUnknown` to return the same pointer every time, so the table names the first
        // interface of the class for it, as `getInterface` of the class in host C++ does.
        // The identifier of `ISlangUnknown` is 00000000-0000-0000-C000-000000000046.
        List<IRInst*> entries;
        entries.add(emitComInterfaceEntry(
            builder,
            UnownedStringSlice("0000000000000000C000000000000046"),
            comInterfaces[0].offset));
        for (const auto& comInterface : comInterfaces)
        {
            auto comDecoration =
                comInterface.interfaceType->findDecoration<IRComInterfaceDecoration>();
            auto guid = cast<IRStringLit>(comDecoration->getOperand(0));
            entries.add(
                emitComInterfaceEntry(builder, guid->getStringSlice(), comInterface.offset));
        }
        builder.emitReturn(
            builder.emitMakeArray(tableType, entries.getCount(), entries.getBuffer()));
        return table;
    }

    /// Emit the instance, as a value of `type`, that holds the pointer to a virtual table at
    /// `interfaceAddress`, which is `offset` bytes into the instance.
    IRInst* emitObjectOfComInterface(
        IRBuilder& builder,
        IRType* type,
        IRInst* interfaceAddress,
        IRIntegerValue offset)
    {
        auto bytePtrType = builder.getPtrType(builder.getBasicType(BaseType::UInt8));
        auto objectAddress = builder.emitGetOffsetPtr(
            builder.emitBitCast(bytePtrType, interfaceAddress),
            builder.getIntValue(builder.getBasicType(BaseType::IntPtr), -offset));
        return builder.emitBitCast(type, objectAddress);
    }

    /// Return the function of `witnessTable`, or of the witness table of a base interface
    /// that `witnessTable` names, that implements the method with the key `key`.
    IRFunc* findMethodOfComWitnessTable(IRWitnessTable* witnessTable, IRStructKey* key)
    {
        if (auto method = findWitnessTableEntry(witnessTable, key))
            return cast<IRFunc>(method);
        for (auto entry : witnessTable->getEntries())
        {
            auto baseWitnessTable = as<IRWitnessTable>(entry->getSatisfyingVal());
            if (!baseWitnessTable)
                continue;
            if (auto method = findMethodOfComWitnessTable(baseWitnessTable, key))
                return method;
        }
        return nullptr;
    }

    /// Create the function with the key `key` and the type `funcType` of the virtual table of
    /// `classType` for `comInterface`. `interfaceTable` is the table of the COM interfaces of
    /// the class.
    IRFunc* createComVTableFunc(
        IRClassDataType* classType,
        const ComInterfaceOfClass& comInterface,
        IRStructKey* key,
        IRFuncType* funcType,
        IRGlobalVar* interfaceTable)
    {
        IRBuilder builder(m_module);
        List<IRInst*> params;
        params.setCount(Index(funcType->getParamCount()));
        auto name = getNameOfComMember(classType, comInterface, getNameHintOf(key));
        auto func = beginHelperFunc(builder, name.getUnownedSlice(), funcType, params.getBuffer());

        if (key == m_queryInterfaceKey)
        {
            // The object runtime looks the identifier up in the table of the class, and adds
            // a reference to the instance for the reference that it stores.
            auto tableType = cast<IRArrayType>(interfaceTable->getDataType()->getValueType());
            IRInst* args[] = {
                emitObjectOfComInterface(builder, m_voidPtrType, params[0], comInterface.offset),
                builder.emitBitCast(
                    builder.getPtrType(tableType->getElementType()),
                    interfaceTable),
                builder.getIntValue(
                    builder.getBasicType(BaseType::UIntPtr),
                    getIntVal(tableType->getElementCount())),
                params[1],
                params[2]};
            builder.emitReturn(builder.emitCallInst(
                funcType->getResultType(),
                getQueryComInterfaceFunc(),
                5,
                args));
        }
        else if (key == m_addRefKey || key == m_releaseKey)
        {
            // The methods return the new count as a 32-bit integer, where the object header
            // counts in 64 bits.
            auto header =
                emitObjectOfComInterface(builder, m_headerPtrType, params[0], comInterface.offset);
            IRInst* count = nullptr;
            if (key == m_addRefKey)
            {
                count = builder.emitCallInst(m_countType, getRetainObjectFunc(), 1, &header);
            }
            else
            {
                IRInst* args[] = {
                    header,
                    builder.emitBitCast(m_destroyFuncType, getDestroyFuncOfClass(classType))};
                count = builder.emitCallInst(m_countType, getReleaseObjectFunc(), 2, args);
            }
            builder.emitReturn(builder.emitCast(funcType->getResultType(), count));
        }
        else
        {
            // `lowerComInterfaces` has made the entry of the witness table a function that
            // takes the instance and the arguments as native code passes them.
            auto method = findMethodOfComWitnessTable(comInterface.witnessTable, key);
            SLANG_RELEASE_ASSERT(method && method->getParamCount() == funcType->getParamCount());
            params[0] = emitObjectOfComInterface(
                builder,
                builder.getPtrType(m_structTypes.getValue(classType)),
                params[0],
                comInterface.offset);
            auto result = builder.emitCallInst(funcType->getResultType(), method, params);
            if (as<IRVoidType>(funcType->getResultType()))
                builder.emitReturn();
            else
                builder.emitReturn(result);
        }
        return func;
    }

    /// Create the virtual tables of `classType` for the COM interfaces that it implements.
    void createComVTablesOfClass(IRClassDataType* classType)
    {
        auto comInterfaces = m_comInterfacesOfClasses.tryGetValue(classType);
        if (!comInterfaces)
            return;

        IRBuilder builder(m_module);
        builder.setInsertInto(m_module->getModuleInst());
        auto structType = m_structTypes.getValue(classType);
        for (auto& comInterface : *comInterfaces)
        {
            SLANG_RELEASE_ASSERT(SLANG_SUCCEEDED(getOffset(
                m_targetProgram->getTargetReq(),
                getObjectLayoutRules(builder),
                findStructField(structType, comInterface.key),
                &comInterface.offset)));
        }
        auto interfaceTable = createComInterfaceTable(classType, *comInterfaces);

        for (auto& comInterface : *comInterfaces)
        {
            auto vtableType = getComVTableType(comInterface.interfaceType);
            List<IRInst*> funcs;
            for (auto field : vtableType->getFields())
            {
                funcs.add(createComVTableFunc(
                    classType,
                    comInterface,
                    field->getKey(),
                    cast<IRFuncType>(field->getFieldType()),
                    interfaceTable));
            }

            builder.setInsertInto(m_module->getModuleInst());
            comInterface.vtable = builder.createGlobalVar(vtableType);
            auto name = getNameOfComMember(classType, comInterface, UnownedStringSlice("vtable"));
            builder.addNameHintDecoration(comInterface.vtable, name.getUnownedSlice());
            builder.setInsertInto(comInterface.vtable);
            builder.emitBlock();
            builder.emitReturn(builder.emitMakeStruct(vtableType, funcs));
        }
    }

    /// Emit the reference to the COM interface of the instance `object` that `witnessTable`
    /// implements, as a value of `type`: the address of the pointer to the virtual table in
    /// the instance. A null reference yields a null reference.
    IRInst* emitComInterfaceOfObject(
        IRBuilder& builder,
        IRType* type,
        IRInst* object,
        IRWitnessTable* witnessTable)
    {
        auto key = m_comInterfaceKeys.getValue(witnessTable);
        auto objectType = cast<IRPtrType>(unwrapAttributedType(object->getDataType()));
        auto field = findStructField(objectType->getValueType(), key);
        auto interfaceAddress =
            builder.emitFieldAddress(builder.getPtrType(field->getFieldType()), object, key);
        IRInst* args[] = {
            builder.emitNeq(object, builder.getNullPtrValue(object->getDataType())),
            builder.emitBitCast(type, interfaceAddress),
            builder.getNullPtrValue(type)};
        return builder.emitIntrinsicInst(type, kIROp_Select, 3, args);
    }

    /// Remove `witness`, what an instruction looked a method or a base interface of a COM
    /// reference up with, if the lowered instruction was its last use.
    void removeUnusedWitnessLookup(IRInst* witness)
    {
        // The witness of a base interface can itself come from the witness of an interface
        // between the two, which has no other use either.
        while (auto lookup = as<IRLookupWitnessMethod>(witness))
        {
            if (lookup->hasUses())
                break;
            witness = lookup->getWitnessTable();
            lookup->removeAndDeallocate();
        }
    }

    /// Replace `objectInst`, an instruction on a reference to a COM interface, with the code
    /// that implements it.
    void lowerComInst(const ObjectInst& objectInst)
    {
        auto inst = objectInst.inst;

        IRBuilder builder(m_module);
        IRBuilderSourceLocRAII sourceLocRAII(&builder, inst->sourceLoc);
        builder.setInsertBefore(inst);

        IRInst* replacement = nullptr;
        IRInst* witness = nullptr;
        switch (inst->getOp())
        {
        case kIROp_Call:
            {
                // A call of a method reads the function from the virtual table that the
                // object points at, and passes the object as `this`.
                auto call = cast<IRCall>(inst);
                auto lookup = cast<IRLookupWitnessMethod>(call->getCallee());
                witness = lookup;
                auto vtableType = getComVTableType(objectInst.comInterface);
                auto field =
                    findStructField(vtableType, cast<IRStructKey>(lookup->getRequirementKey()));
                SLANG_RELEASE_ASSERT(field && call->getArgCount() != 0);

                auto object = call->getArg(0);
                auto vtable = builder.emitLoad(builder.emitBitCast(
                    builder.getPtrType(builder.getPtrType(vtableType)),
                    object));
                auto method = builder.emitLoad(builder.emitFieldAddress(
                    builder.getPtrType(field->getFieldType()),
                    vtable,
                    field->getKey()));
                List<IRInst*> args;
                args.add(builder.emitBitCast(m_voidPtrType, object));
                for (UInt i = 1; i < call->getArgCount(); i++)
                    args.add(call->getArg(i));
                replacement = builder.emitCallInst(call->getDataType(), method, args);
            }
            break;
        case kIROp_MakeExistential:
            witness = inst->getOperand(1);
            if (objectInst.classType)
            {
                replacement = emitComInterfaceOfObject(
                    builder,
                    inst->getDataType(),
                    inst->getOperand(0),
                    cast<IRWitnessTable>(witness));
            }
            else
            {
                // The virtual table of an interface begins with the virtual table of its
                // base, so a reference to the interface is a reference to the base as well.
                replacement = builder.emitBitCast(inst->getDataType(), inst->getOperand(0));
            }
            break;
        case kIROp_Retain:
            {
                auto object = builder.emitBitCast(m_comReferenceType, inst->getOperand(0));
                replacement = builder.emitCallInst(
                    builder.getVoidType(),
                    getRetainComObjectFunc(),
                    1,
                    &object);
            }
            break;
        case kIROp_Release:
            {
                auto object = builder.emitBitCast(m_comReferenceType, inst->getOperand(0));
                replacement = builder.emitCallInst(
                    builder.getVoidType(),
                    getReleaseComObjectFunc(),
                    1,
                    &object);
            }
            break;
        case kIROp_IsUniquelyReferenced:
            {
                // The operand is the address of the reference, so we read the reference first.
                auto object =
                    builder.emitBitCast(m_comReferenceType, builder.emitLoad(inst->getOperand(0)));
                replacement = builder.emitCallInst(
                    builder.getBoolType(),
                    getIsComObjectUniquelyReferencedFunc(),
                    1,
                    &object);
            }
            break;
        default:
            SLANG_UNEXPECTED("unhandled instruction on a reference to a COM interface");
        }

        inst->transferDecorationsTo(replacement);
        inst->replaceUsesWith(replacement);
        inst->removeAndDeallocate();
        removeUnusedWitnessLookup(witness);
    }

    /// Return the declaration of `_slang_rt_query_com_interface`, and add it to the module on
    /// the first request.
    IRFunc* getQueryComInterfaceFunc()
    {
        if (!m_queryComInterfaceFunc)
        {
            IRBuilder builder(m_module);
            IRType* paramTypes[] = {
                m_voidPtrType,
                builder.getPtrType(getComInterfaceEntryType()),
                builder.getBasicType(BaseType::UIntPtr),
                m_voidPtrType,
                builder.getPtrType(m_voidPtrType)};
            m_queryComInterfaceFunc = declareRuntimeFunc(
                "_slang_rt_query_com_interface",
                5,
                paramTypes,
                builder.getIntType());
        }
        return m_queryComInterfaceFunc;
    }

    /// Emit the allocation of the array object that `allocation` asks for, and return the
    /// reference to it.
    IRInst* emitAllocArrayObject(IRBuilder& builder, IRAllocRuntimeArrayObject* allocation)
    {
        // The object runtime returns an array object with a reference count of one and with
        // every element zero, which is what `allocRuntimeArrayObject` promises. It computes
        // the size of the object from the count, and ends the program for a count that no
        // object can have, so the generated code passes it what the size depends on: where the
        // elements begin, and how far apart they are.
        auto structType = getStructOfArrayObject(allocation);
        auto elementsField = findStructField(structType, m_elementsKey);
        auto elementType =
            cast<IRUnsizedArrayType>(elementsField->getFieldType())->getElementType();
        IRIntegerValue elementsOffset = 0;
        SLANG_RELEASE_ASSERT(SLANG_SUCCEEDED(getOffset(
            m_targetProgram->getTargetReq(),
            getObjectLayoutRules(builder),
            elementsField,
            &elementsOffset)));

        // `insertExplicitOwnership` names the destroy function of every array object.
        SLANG_RELEASE_ASSERT(allocation->getDestroyFunc());

        IRInst* count = allocation->getCount();
        if (count->getDataType() != m_countType)
            count = builder.emitCast(m_countType, count);
        auto sizeType = builder.getBasicType(BaseType::UIntPtr);
        IRInst* args[] = {
            count,
            builder.getIntValue(sizeType, elementsOffset),
            builder.getIntValue(sizeType, getLayoutInObject(builder, elementType).getStride()),
            builder.getIntValue(sizeType, getLayoutInObject(builder, structType).alignment),
            builder.emitBitCast(m_destroyFuncType, allocation->getDestroyFunc())};
        auto header =
            builder.emitCallInst(m_arrayHeaderPtrType, getAllocArrayObjectFunc(), 5, args);
        return builder.emitBitCast(allocation->getDataType(), header);
    }

    /// Replace `objectInst`, an instruction on an instance of a class, on a reference to a COM
    /// interface or on an array object, with the code that implements it.
    void lowerObjectInst(const ObjectInst& objectInst)
    {
        if (objectInst.comInterface)
        {
            lowerComInst(objectInst);
            return;
        }

        auto inst = objectInst.inst;
        auto classType = objectInst.classType;

        IRBuilder builder(m_module);
        IRBuilderSourceLocRAII sourceLocRAII(&builder, inst->sourceLoc);
        builder.setInsertBefore(inst);
        auto voidType = builder.getVoidType();

        IRInst* replacement = nullptr;
        switch (inst->getOp())
        {
        case kIROp_AllocObj:
            {
                // The object runtime returns an instance with a reference count of one and
                // with every field zero, which is what `allocObj` promises. The size of the
                // instance follows the rules that the target lays out memory behind a pointer
                // with, which the back end uses for the fields as well.
                auto layout = getLayoutInObject(builder, m_structTypes.getValue(classType));
                auto sizeType = builder.getBasicType(BaseType::UIntPtr);
                IRInst* args[] = {
                    builder.getIntValue(sizeType, layout.getStride()),
                    builder.getIntValue(sizeType, layout.alignment)};
                auto header = builder.emitCallInst(m_headerPtrType, getAllocObjectFunc(), 2, args);
                replacement = builder.emitBitCast(inst->getDataType(), header);

                // An instance points at the virtual tables of its class from the start, as an
                // instance that a C++ constructor has set up does.
                if (auto comInterfaces = m_comInterfacesOfClasses.tryGetValue(classType))
                {
                    for (const auto& comInterface : *comInterfaces)
                    {
                        builder.emitStore(
                            builder.emitFieldAddress(
                                builder.getPtrType(comInterface.vtable->getDataType()),
                                replacement,
                                comInterface.key),
                            comInterface.vtable);
                    }
                }
            }
            break;
        case kIROp_AllocRuntimeArrayObject:
            replacement = emitAllocArrayObject(builder, cast<IRAllocRuntimeArrayObject>(inst));
            break;
        case kIROp_GetRuntimeArrayObjectCount:
            {
                // The object stores the count as a 64-bit integer, and the instruction asks
                // for it in the type of its result.
                auto header = builder.emitBitCast(m_arrayHeaderPtrType, inst->getOperand(0));
                replacement = builder.emitLoad(builder.emitFieldAddress(
                    builder.getPtrType(m_countType),
                    header,
                    m_elementCountKey));
                if (inst->getDataType() != m_countType)
                    replacement = builder.emitCast(inst->getDataType(), replacement);
            }
            break;
        case kIROp_GetRuntimeArrayObjectElementPtr:
            replacement =
                emitArrayObjectElementAddress(builder, inst->getOperand(0), inst->getOperand(1));
            break;
        case kIROp_TakeRuntimeArrayObjectElement:
            {
                // The instruction moves the element out of the object: the result takes over
                // the references that the element held, and the element is left with every
                // part zero, so that it holds none.
                auto address = emitArrayObjectElementAddress(
                    builder,
                    inst->getOperand(0),
                    inst->getOperand(1));
                replacement = builder.emitLoad(address);
                builder.emitStore(address, emitZeroValue(builder, replacement->getDataType()));
            }
            break;
        case kIROp_Retain:
            {
                auto header = builder.emitBitCast(m_headerPtrType, inst->getOperand(0));
                replacement = builder.emitCallInst(m_countType, getRetainObjectFunc(), 1, &header);
            }
            break;
        case kIROp_Release:
            if (classType)
            {
                // A class has no subclasses, so the class of the released reference is the
                // class of the object, and its destroy function is the one to run when the
                // last reference is dropped.
                IRInst* args[] = {
                    builder.emitBitCast(m_headerPtrType, inst->getOperand(0)),
                    builder.emitBitCast(m_destroyFuncType, getDestroyFuncOfClass(classType))};
                replacement = builder.emitCallInst(m_countType, getReleaseObjectFunc(), 2, args);
            }
            else
            {
                // An array object remembers the destroy function that it was allocated with.
                auto header = builder.emitBitCast(m_arrayHeaderPtrType, inst->getOperand(0));
                replacement =
                    builder.emitCallInst(voidType, getReleaseArrayObjectFunc(), 1, &header);
            }
            break;
        case kIROp_FreeObject:
            {
                auto header = builder.emitBitCast(m_headerPtrType, inst->getOperand(0));
                replacement = builder.emitCallInst(voidType, getFreeObjectFunc(), 1, &header);
            }
            break;
        case kIROp_BeginDeinit:
            {
                // The deinitializer is a method of the object, so its code may retain and
                // release `this`. The destroy function holds one reference while the
                // deinitializer runs, so that such a release does not destroy the object a
                // second time. We store the count rather than add to it because the object
                // runtime uses the count of an object that waits to be destroyed as a link.
                auto header = builder.emitBitCast(m_headerPtrType, inst->getOperand(0));
                replacement = emitAtomicCountInst(
                    builder,
                    kIROp_AtomicStore,
                    voidType,
                    emitReferenceCountAddress(builder, header),
                    builder.getIntValue(m_countType, 1),
                    kIRMemoryOrder_Relaxed);
            }
            break;
        case kIROp_EndDeinit:
            {
                // The error that the object runtime reports for a deinitializer that stored
                // `this` names the class as the program spells it. A module whose names were
                // stripped has only the name that the class has in the generated code. A class
                // is always lowered from a declaration, which gives it that name.
                UnownedStringSlice className;
                if (auto nameHint = classType->findDecoration<IRNameHintDecoration>())
                    className = nameHint->getName();
                else if (auto linkage = classType->findDecoration<IRLinkageDecoration>())
                    className = linkage->getMangledName();
                SLANG_ASSERT(className.getLength() != 0);
                IRInst* args[] = {
                    builder.emitBitCast(m_headerPtrType, inst->getOperand(0)),
                    builder.getNativeStringValue(className)};
                replacement = builder.emitCallInst(voidType, getEndDeinitFunc(), 2, args);
            }
            break;
        case kIROp_IsUniquelyReferenced:
            {
                // The operand is the address of the reference, so we read the reference first.
                auto header =
                    builder.emitBitCast(m_headerPtrType, builder.emitLoad(inst->getOperand(0)));
                replacement = builder.emitCallInst(
                    builder.getBoolType(),
                    getIsUniquelyReferencedFunc(),
                    1,
                    &header);
            }
            break;
        default:
            SLANG_UNEXPECTED("unhandled instruction on an object");
        }

        inst->transferDecorationsTo(replacement);
        inst->replaceUsesWith(replacement);
        inst->removeAndDeallocate();
    }

    /// Remove the `ReadNone` decoration from each function that holds one of `objectInsts`, and
    /// from each function that calls such a function, directly or through other functions.
    void removeReadNoneFromObjectFuncs(const List<ObjectInst>& objectInsts)
    {
        // `propagateFuncProperties` infers `ReadNone` while an object is a value: making a
        // string or an array object is an instruction without a side effect there. Consider:
        //
        //     String makeText() { return "text"; }
        //     String wrapText() { return makeText(); }
        //
        // Both functions are `ReadNone`, and the passes of this compiler that rely on that run
        // before `insertExplicitOwnership`. The LLVM emitter passes the decoration on as the
        // promise that the function accesses only the memory that its arguments point to. That
        // promise does not hold for a function that allocates, counts or frees an object, and
        // LLVM would evaluate `wrapText()` once for a loop that calls it in each iteration,
        // while each iteration releases the string that it received.
        List<IRFunc*> workList;
        HashSet<IRFunc*> visitedFuncs;
        auto addFuncOf = [&](IRInst* inst)
        {
            if (auto func = getParentFunc(inst))
            {
                if (visitedFuncs.add(func))
                    workList.add(func);
            }
        };
        for (const auto& objectInst : objectInsts)
            addFuncOf(objectInst.inst);

        // A function loses the decoration whether its callee had one or not: the helper
        // functions that `lowerStringType` adds have none, and their callers still do.
        for (Index i = 0; i < workList.getCount(); i++)
        {
            auto func = workList[i];
            if (auto decoration = func->findDecoration<IRReadNoneDecoration>())
                decoration->removeAndDeallocate();
            for (auto use = func->firstUse; use; use = use->nextUse)
            {
                if (auto call = as<IRCall>(use->getUser()); call && call->getCallee() == func)
                    addFuncOf(call);
            }
        }
    }

    /// Lower every class, every type of array object and every reference to a COM interface of
    /// the module, and every instruction on an instance of a class, on a reference to a COM
    /// interface or on an array object.
    void processModule()
    {
        List<IRClassDataType*> classTypes;
        List<IRRuntimeArrayObjectType*> arrayTypes;
        List<IRType*> comReferenceTypes;
        for (auto globalInst : m_module->getGlobalInsts())
        {
            if (auto classType = as<IRClassDataType>(globalInst))
                classTypes.add(classType);
            else if (auto arrayType = as<IRRuntimeArrayObjectType>(globalInst))
                arrayTypes.add(arrayType);
            else if (auto type = as<IRType>(globalInst); type && getReferencedComInterface(type))
                comReferenceTypes.add(type);
        }
        if (classTypes.getCount() == 0 && arrayTypes.getCount() == 0 &&
            comReferenceTypes.getCount() == 0)
            return;
        const auto errorCount = m_sink->getErrorCount();

        // What an instruction operates on is known from the `ClassRef`, the
        // `RuntimeArrayObject` or the `ComPtr` type of a reference, so we collect the
        // instructions before those types are gone. The functions that the pass adds are
        // written with the lowered types, and no collected instruction is one of theirs.
        List<ObjectInst> objectInsts;
        collectObjectInsts(m_module->getModuleInst(), objectInsts);
        removeReadNoneFromObjectFuncs(objectInsts);

        // A module that only refers to COM interfaces has no object of its own, and no object
        // header.
        if (classTypes.getCount() != 0 || arrayTypes.getCount() != 0)
            createObjectHeaderType();
        for (auto classType : classTypes)
        {
            auto structType = createStructOfClass(classType);
            m_structTypes.add(classType, structType);
            replaceClassRefTypes(classType, structType);
        }
        for (auto comReferenceType : comReferenceTypes)
            replaceComReferenceType(comReferenceType);

        // Every virtual table that the module needs exists by now. An interface whose bases
        // a virtual table cannot represent has been reported, and the instructions on it
        // cannot be lowered, so the pass leaves the module as it is for the caller, which
        // stops generating code.
        if (m_sink->getErrorCount() != errorCount)
            return;

        // Replacing a type changes the types that are made of it, such as an array of class
        // references or an array of strings, without making a new instruction for them, so the
        // array types that we listed are still the ones of the module.
        if (arrayTypes.getCount() != 0)
            createArrayObjectHeaderType();
        for (auto arrayType : arrayTypes)
            replaceArrayObjectType(arrayType);

        // The functions of a virtual table get the instance from the offset of the pointer to
        // the table, which the layout of the struct tells now that the fields that hold
        // references are pointers. An allocation stores the address of each table.
        for (auto classType : classTypes)
            createComVTablesOfClass(classType);

        // A class keeps its decorations until its instructions are lowered, because a release
        // takes the destroy function from them.
        for (const auto& objectInst : objectInsts)
            lowerObjectInst(objectInst);

        for (auto classType : classTypes)
            replaceClassType(classType, m_structTypes.getValue(classType));
    }

    IRModule* m_module;
    TargetProgram* m_targetProgram;
    DiagnosticSink* m_sink;

    /// The struct of the object header, and the type of a pointer to it.
    IRStructType* m_headerType = nullptr;
    IRType* m_headerPtrType = nullptr;
    /// The key of the reference count in the object header, and the type of the count.
    IRStructKey* m_referenceCountKey = nullptr;
    IRType* m_countType = nullptr;
    /// The key of the header in the struct of a class, of an array object, and of the header
    /// of an array object.
    IRStructKey* m_headerKey = nullptr;
    /// The type of a destroy function as the object runtime calls it.
    IRType* m_destroyFuncType = nullptr;

    /// The struct of the header of an array object, and the type of a pointer to it.
    IRStructType* m_arrayHeaderType = nullptr;
    IRType* m_arrayHeaderPtrType = nullptr;
    /// The keys of the element count and of the destroy function in the header of an array
    /// object, and the key of the elements in the struct of an array object.
    IRStructKey* m_elementCountKey = nullptr;
    IRStructKey* m_arrayDestroyKey = nullptr;
    IRStructKey* m_elementsKey = nullptr;

    /// The struct that each class of the module is lowered to.
    Dictionary<IRClassDataType*, IRStructType*> m_structTypes;
    /// The structs that the types of array objects of the module are lowered to.
    HashSet<IRStructType*> m_arrayStructTypes;

    /// The struct of the virtual table of `ISlangUnknown`, the keys of its three methods, and
    /// the type of the two methods that count, `addRef` and `release`.
    IRStructType* m_comUnknownVTableType = nullptr;
    IRStructKey* m_queryInterfaceKey = nullptr;
    IRStructKey* m_addRefKey = nullptr;
    IRStructKey* m_releaseKey = nullptr;
    IRFuncType* m_comCountFuncType = nullptr;
    /// The type of a reference to a COM interface as the functions of the pass take it: a
    /// pointer to a pointer to the virtual table of `ISlangUnknown`.
    IRType* m_comReferenceType = nullptr;
    /// The type `Ptr(Void)`, which a function of a virtual table receives `this` as.
    IRType* m_voidPtrType = nullptr;
    /// The struct of the virtual table of each COM interface of the module.
    Dictionary<IRInterfaceType*, IRStructType*> m_comVTableTypes;
    /// The COM interfaces that each class of the module implements, and the key of the pointer
    /// to the virtual table that an instance holds for each witness table of them.
    Dictionary<IRClassDataType*, List<ComInterfaceOfClass>> m_comInterfacesOfClasses;
    Dictionary<IRWitnessTable*, IRStructKey*> m_comInterfaceKeys;
    /// The struct of an entry of the table of the COM interfaces of a class, and the type of
    /// the last part of the identifier of an interface in it.
    IRStructType* m_comInterfaceEntryType = nullptr;
    IRType* m_guidBytesType = nullptr;

    /// The functions that the pass has added to the module so far.
    IRFunc* m_retainObjectFunc = nullptr;
    IRFunc* m_releaseObjectFunc = nullptr;
    IRFunc* m_releaseArrayObjectFunc = nullptr;
    IRFunc* m_isUniquelyReferencedFunc = nullptr;
    IRFunc* m_retainComObjectFunc = nullptr;
    IRFunc* m_releaseComObjectFunc = nullptr;
    IRFunc* m_isComObjectUniquelyReferencedFunc = nullptr;

    /// The functions of the object runtime that the pass has declared so far.
    IRFunc* m_allocObjectFunc = nullptr;
    IRFunc* m_allocArrayObjectFunc = nullptr;
    IRFunc* m_freeObjectFunc = nullptr;
    IRFunc* m_destroyObjectFunc = nullptr;
    IRFunc* m_endDeinitFunc = nullptr;
    IRFunc* m_queryComInterfaceFunc = nullptr;
};

} // namespace

void lowerClassTypes(IRModule* module, TargetProgram* targetProgram, DiagnosticSink* sink)
{
    ClassTypeLoweringContext context(module, targetProgram, sink);
    context.processModule();
}

} // namespace Slang
