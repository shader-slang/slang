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
// The pass works in this order (see `ClassTypeLoweringContext::processModule`):
//
// 1. It collects the instructions that operate on an object, together with the class of an
//    instance, which only the `ClassRef` type of the operand tells. A function that holds one
//    of them accesses the memory of an object from here on, so the pass removes the `ReadNone`
//    decoration from it and from its callers.
// 2. It makes the struct of each class and of each type of array object, and replaces each
//    `ClassRef` and each `RuntimeArrayObject` type with the pointer to the struct.
// 3. It lowers the collected instructions. The layout of a struct is known from here on,
//    because its fields that hold references are pointers now.
// 4. It replaces each class with its struct.
#include "slang-ir-lower-class-types.h"

#include "slang-ir-lower-buffer-element-type.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-layout.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"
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
    ClassTypeLoweringContext(IRModule* module, TargetProgram* targetProgram)
        : m_module(module), m_targetProgram(targetProgram)
    {
    }

    /// An instruction that operates on an object: on an instance of the class `classType`, or
    /// on an array object, in which case `classType` is null.
    struct ObjectInst
    {
        IRInst* inst;
        IRClassDataType* classType;
    };

    /// Add the instructions under `parent` that operate on an instance of a class or on an
    /// array object to `outInsts`.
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
            // references itself. The pass leaves an instruction on such a reference as it is.
            if (auto classType = getReferencedClassDataType(referenceType))
                outInsts.add(ObjectInst{child, classType});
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

    /// Create the struct of `classType`: the object header, followed by the fields of the class.
    IRStructType* createStructOfClass(IRClassDataType* classType)
    {
        IRBuilder builder(m_module);
        builder.setInsertBefore(classType);
        auto structType = builder.createStructType();
        builder.createStructField(structType, m_headerKey, m_headerType);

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
        builder.setInsertInto(m_module->getModuleInst());
        auto func = builder.createFunc();
        func->setFullType(builder.getFuncType(paramCount, paramTypes, resultType));
        builder.addNameHintDecoration(func, UnownedStringSlice(name));

        builder.setInsertInto(func);
        builder.emitBlock();
        for (UInt i = 0; i < paramCount; i++)
            outParams[i] = builder.emitParam(paramTypes[i]);
        return func;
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

    /// Return the function that adds a reference to an object, and create it on the first
    /// request.
    IRFunc* getRetainObjectFunc()
    {
        if (m_retainObjectFunc)
            return m_retainObjectFunc;

        //     func _retainObject(%object : Ptr(%ObjectHeader))
        //     {
        //         if (%object != null)
        //             atomicAdd(&%object.referenceCount, 1, relaxed)
        //     }
        //
        // A thread retains an object through a reference that it already holds, so the count
        // cannot drop to zero while the increment runs, and the increment needs no ordering
        // against the other operations on the object.
        IRBuilder builder(m_module);
        IRInst* object = nullptr;
        m_retainObjectFunc = beginHelperFunc(
            builder,
            "_retainObject",
            1,
            &m_headerPtrType,
            builder.getVoidType(),
            &object);

        IRBlock* retainBlock = nullptr;
        IRBlock* afterBlock = nullptr;
        builder.emitIfWithBlocks(
            builder.emitNeq(object, builder.getNullPtrValue(m_headerPtrType)),
            retainBlock,
            afterBlock);
        emitAtomicCountInst(
            builder,
            kIROp_AtomicAdd,
            m_countType,
            emitReferenceCountAddress(builder, object),
            builder.getIntValue(m_countType, 1),
            kIRMemoryOrder_Relaxed);
        builder.emitBranch(afterBlock);

        builder.setInsertInto(afterBlock);
        builder.emitReturn();
        return m_retainObjectFunc;
    }

    /// Return the function that drops a reference to an object and destroys the object when
    /// that was the last one, and create it on the first request.
    IRFunc* getReleaseObjectFunc()
    {
        if (m_releaseObjectFunc)
            return m_releaseObjectFunc;

        //     func _releaseObject(%object : Ptr(%ObjectHeader), %destroy : Func(Void, ...))
        //     {
        //         if (%object != null)
        //         {
        //             if (atomicSub(&%object.referenceCount, 1, acquireRelease) == 1)
        //                 _slang_rt_destroy_object(%object, %destroy)
        //         }
        //     }
        //
        // The thread that drops the last reference destroys the object, so its decrement has
        // to observe everything that other threads wrote to the object before they dropped
        // theirs. `atomicSub` gives the count from before the decrement. The object runtime
        // runs `%destroy`, the destroy function of the class, and bounds the depth of the
        // calls when an object releases the next one of a long chain.
        IRBuilder builder(m_module);
        IRType* paramTypes[] = {m_headerPtrType, m_destroyFuncType};
        IRInst* params[2] = {};
        m_releaseObjectFunc = beginHelperFunc(
            builder,
            "_releaseObject",
            2,
            paramTypes,
            builder.getVoidType(),
            params);
        auto object = params[0];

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
        builder.emitReturn();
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
        builder.emitCallInst(builder.getVoidType(), releaseObjectFunc, 2, args);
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

    /// Replace `objectInst`, an instruction on an instance of a class or on an array object,
    /// with the code that implements it.
    void lowerObjectInst(const ObjectInst& objectInst)
    {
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
                replacement = builder.emitCallInst(voidType, getRetainObjectFunc(), 1, &header);
            }
            break;
        case kIROp_Release:
            if (classType)
            {
                // A class has no subclasses, so the class of the released reference is the
                // class of the object, and its destroy function is the one to run when the
                // last reference is dropped.
                auto destroyDecoration =
                    classType->findDecoration<IRObjectDestroyFunctionDecoration>();
                SLANG_RELEASE_ASSERT(destroyDecoration);
                IRInst* args[] = {
                    builder.emitBitCast(m_headerPtrType, inst->getOperand(0)),
                    builder.emitBitCast(m_destroyFuncType, destroyDecoration->getDestroyFunc())};
                replacement = builder.emitCallInst(voidType, getReleaseObjectFunc(), 2, args);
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

    /// Lower every class and every type of array object of the module, and every instruction
    /// on an instance of a class or on an array object.
    void processModule()
    {
        List<IRClassDataType*> classTypes;
        List<IRRuntimeArrayObjectType*> arrayTypes;
        for (auto globalInst : m_module->getGlobalInsts())
        {
            if (auto classType = as<IRClassDataType>(globalInst))
                classTypes.add(classType);
            else if (auto arrayType = as<IRRuntimeArrayObjectType>(globalInst))
                arrayTypes.add(arrayType);
        }
        if (classTypes.getCount() == 0 && arrayTypes.getCount() == 0)
            return;

        // What an instruction operates on is known from the `ClassRef` or the
        // `RuntimeArrayObject` type of a reference, so we collect the instructions before
        // those types are gone. The functions that the pass adds are written with the lowered
        // types, and no collected instruction is one of theirs.
        List<ObjectInst> objectInsts;
        collectObjectInsts(m_module->getModuleInst(), objectInsts);
        removeReadNoneFromObjectFuncs(objectInsts);

        createObjectHeaderType();
        for (auto classType : classTypes)
        {
            auto structType = createStructOfClass(classType);
            m_structTypes.add(classType, structType);
            replaceClassRefTypes(classType, structType);
        }

        // Replacing a type changes the types that are made of it, such as an array of class
        // references or an array of strings, without making a new instruction for them, so the
        // array types that we listed are still the ones of the module.
        if (arrayTypes.getCount() != 0)
            createArrayObjectHeaderType();
        for (auto arrayType : arrayTypes)
            replaceArrayObjectType(arrayType);

        // A class keeps its decorations until its instructions are lowered, because a release
        // takes the destroy function from them.
        for (const auto& objectInst : objectInsts)
            lowerObjectInst(objectInst);

        for (auto classType : classTypes)
            replaceClassType(classType, m_structTypes.getValue(classType));
    }

    IRModule* m_module;
    TargetProgram* m_targetProgram;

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

    /// The functions that the pass has added to the module so far.
    IRFunc* m_retainObjectFunc = nullptr;
    IRFunc* m_releaseObjectFunc = nullptr;
    IRFunc* m_releaseArrayObjectFunc = nullptr;
    IRFunc* m_isUniquelyReferencedFunc = nullptr;

    /// The functions of the object runtime that the pass has declared so far.
    IRFunc* m_allocObjectFunc = nullptr;
    IRFunc* m_allocArrayObjectFunc = nullptr;
    IRFunc* m_freeObjectFunc = nullptr;
    IRFunc* m_destroyObjectFunc = nullptr;
    IRFunc* m_endDeinitFunc = nullptr;
};

} // namespace

void lowerClassTypes(IRModule* module, TargetProgram* targetProgram)
{
    ClassTypeLoweringContext context(module, targetProgram);
    context.processModule();
}

} // namespace Slang
