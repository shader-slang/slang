#include "slang-ir-lower-buffer-element-type.h"

#include "slang-ir-legalize-matrix-types.h"
#include "slang/ir/slang-ir-clone.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-layout.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"
#include "slang/slang-rich-diagnostics.h"

/// This file implements an important IR transformation pass in the Slang compiler
/// that rewrites buffer element types into valid storage types, a.k.a physical types
/// in SPIRV terminology.
///
/// Many of our targets have special restrictions on what is allowed to be used as a
/// buffer element. Examples are:
/// - In SPIRV, `bool` is considered a logical type, meaning it cannot appear inside
///   buffers. bool vectors and matrices needs to be lowered into arrays.
/// - In SPIRV, if `T` is used to declare a buffer, then every member in `T` must have
///   explicit offset. But if it is used to declare a local variable, then it cannot
///   have explicit member offset. This means that we cannot use the same `Foo` struct
///   inside a `StructuredBuffer<Foo>` and also use it to declare a local variable.
/// - In Metal, if we have a `struct Foo {Texture2D member; }` and
///   `ParameterBlock<Foo>`, then we should translate it to
///   `struct Foo_pb { Texture2D.Handle member; }` and `ParameterBlock<Foo_pb>`, so that
///    the resource legalization pass won't hoist the texture out of the parameter block.
/// - In Metal, pointer types in buffer pointee types are lowered to UIntPtr:
///   all pointers in storage buffers (the buffer itself adds a level of
///   indirection), and multi-level pointers (e.g. `int**`) in all buffer
///   kinds. This runs as a separate late invocation so that address-space
///   specialization sees real pointer types.
///
/// We use the terms "physical", "storage", or "lowered" types to refer to types that
/// are legal to use as buffer elements. In contrast, the terms "original" or "logical"
/// refers to types that are declared by the user in its original form.
/// For example, `bool4` is a "logical" type, and its lowered type is `int4`.
///
///
/// # Algorithm Overview
/// ----------------------
///
/// This pass performs the transformation to create one "storage" type for each type that
/// are used in each kind of buffer. For example, if user defined `Foo`, and used it in
/// `ConstantBuffer<Foo>` and `StructuredBuffer<Foo>` and is targeting SPIRV, this pass will
/// create `Foo_std140` and `Foo_std430` types, and update the buffer to be
/// `ConstantBuffer<Foo_std140>` and `StructuredBuffer<Foo_std430>`.
///
/// The pass will rewrite all the code that uses this buffers, and insert translations between
/// Foo_std140/Foo_std430 and Foo to keep types consistent.
///
/// For example, given:
/// ```
/// struct Foo {
///     bool4x4 v;
/// }
/// ConstantBuffer<Foo> cb;
/// bool test(Foo f) {
///     return f.v[0][1];
/// }
/// void main() { test(cb); }
/// ```
///
/// This pass will rewrite it as:
/// ```
/// struct Foo {
///     bool4x4 v;
/// }
/// struct Foo_std140 {
///     Matrix_bool4x4_std140 v;
/// };
/// struct Matrix_bool4x4_std140 {
///     int4 values[4];
/// };
/// ConstantBuffer<Foo_std140> cb;
/// bool test_1(Foo_std140 f) {
///     return f.v.values[0][1];
/// }
/// void main() { test_1(cb); }
/// ```
///
/// Note that the one important optimization here is we will defer the translation from
/// storage type to logical type at latest possible time. In the example above, we could
/// have loaded `cb` and then immediately translate it into `Foo` and call `test` with
/// the translated value. However that can lead to code that create unnecessary copies
/// that can't always be removed by the downstream compiler, particulary if there are
/// arrays whose element type needs non-trivial translation.
///
/// To avoid the performance issue, we will defer this translation until a logical value
/// is actually needed. This is done by pushing the translation to the use sites, and
/// across function call boundaries, specializing any functions being called along the
/// chain. This case, since we are calling `test()` from `main()` with `Foo_std140`, instead
/// of converting the `Foo_std140` to `Foo` before the call, we create a specialization
/// of `test` that accepts `Foo_std140` instead.
///
/// To enable this interprecedural transformation, the pass is organized as two phases:
/// 1. Create lowered / storage types for all buffer element types, and update
///    global buffer declarations to use storage types. This is implemented in `processModule()`
/// 2. Insert a `CastStorageToLogical(loweredBuffer)` inst, and replace all uses of
///    `loweredBuffer` with the cast inst. This is implemented in `processModule()`
/// 3. Push the `CastStorageToLogical` insts to as late as possible, which means if we see
///    `FieldAddress(CastStorageToLogical(storageAddr), memberKey)`, we should translate
///    it into `CastStorageToLogical(FieldAddress(storageAddr, memberKey)`.
///    If we see a `CastStorageToLogical` inst being used as argument to call a function `f`,
///    specialize `f` to take a pointer to the storage type instead, and insert a
///    `CastStorageToLogical(param)` to convert the param type to logical type at the
///    beginning of the specialized function. (implemented in `deferStorageToLogicalCasts()`)
///
/// Repeat step 2 and 3 until no more changes can be made, then proceed to step 4.
///
/// 4. Materialize all remaining `CastStorageToLogical(addr)` by replacing all `load` of such
///    cast insts with `call unpackStorage(addr)`, where `unpackStorage` is a function we
///    synthesize that reads from an address of a storage type and returns a logical type;
///    and replacing all `store(CastStorageToLogical(addr), value)` with `packStorage(addr, value)`,
///    where `packStorage` is a function we synthesis that writes a logical value into a storage
///    addr. This is implemented in `materializeStorageToLogicalCasts()`.
///
/// That's the main idea of the pass.
///
/// # Propagating through SSA values
///
/// Note that `kIROp_CastStorageToLogical` is a pseudo instruction introduced in this pass that
/// has the semantics of "converting a pointer to a storage value into a pointer to a logical
/// value". A dual of this inst is `kIROp_CastStorageToLogicalDeref`, which has an additional
/// builtin "load" semantic. That is, given `Ptr<StorageType> addr`, `CastStorageToLogical(addr)`
/// will have type `Ptr<LogicalType>`, and `CastStorageToLogicalDeref(addr)` will have type
/// `LogicalType`. In other words, `CastStorageToLogicalDeref(addr)` is equivalent to
/// `load(CastStorageToLogical(addr))`.
///
/// The `CastStorageToLogicalDeref` pseudo inst is needed to push defer through `load`s.
/// Consider the following example:
/// ```
///    ptr : StorageType* = ...
///    lptr : LogicalType* = CastStorageToLogical(ptr);
///    l = load(lptr)
///    m = fieldExtract(l, member)
///    call f, m
/// ```
/// In this case, only l.member is used, so we should avoid translating other unrelated members
/// from storage type to logical type. To achieve this we must be able to push the
/// `CastStorageToLogical` operation beyond the `load`. The steps to achieve this are:
/// 1. we process `lptr` inst by inspecting its users. We find that a `load` (l) uses it.
/// 2. replace the `load` with `CastStorageToLogicalDeref(ptr)`, the IR become:
/// ```
///    ptr : StorageType* = ...
///    l_1 = CastStorageToLogicalDeref(ptr);
///    m = fieldExtract(l_1, member);
///    call f, m
/// ```
/// 3. push the new `l_1` inst to worklist, and when it gets processed, we continue to inspect
///    its users, and find that it is being used by `fieldExtract`. We will rewrite the
///    `fieldExtract` into `CastStorageToLogicalDeref(fieldAddr(ptr, member))`, and the IR become:
///    ```
///       ptr : StorageType* = ...
///       m_ptr = FieldAddr(ptr, member)
///       m = CastStorageToLogicalDeref(m_ptr);
///       call f, m
///    ```
/// 4. Since there are no more uses of `m` that can be translated, stop. Note that it is possible
///    to continue specializing `f` and replace its first parameter's type to storage type. However
///    this implementation currently does not specialize functions whose parameter type is not a
///    pointer/reference type. When we target SPIRV, we will already be running the
///    `transformByValueParamsToBorrows` pass that would have converted `f` to take a `borrow in`
///    parameter. In this case, the initial IR would be in the form of
///    ```
///       ptr : StorageType* = ...
///       lptr : LogicalType* = CastStorageToLogical(ptr);
///       l = load(lptr)
///       m = fieldExtract(l, member)
///       var tmpVar : MemberLogiocalType  [[ImmutableTempVar]]
///       store tmpVar, m
///       call f, tmpVar
///    ```
///    To allow us to remove the `tmpVar` store introduced during `transformByValueParamsToBorrows`,
///    this pass also handles the propagation through temp var stores. After pushing the cast
///    through `m`, we will get IR to this form:
///    ```
///       ptr : StorageType* = ...
///       m_ptr = FieldAddr(ptr, member)
///       m = CastStorageToLogicalDeref(m_ptr);
///       var tmpVar : MemberLogiocalType  [[ImmutableTempVar]]
///       store tmpVar, m
///       call f, tmpVar
///    ```
///    This time, we will see that `m` is being used by a `store` into a `[[ImmutableTempVar]]` var,
///    and we can safely replace all uses of `tmpVar` to `m_ptr`, and therefore the IR will become:
///    ```
///       ptr : StorageType* = ...
///       m_ptr = FieldAddr(ptr, member)
///       m = CastStorageToLogical(m_ptr);
///       call f, m_ptr
///    ```
///    Now, we are in the case where a `CastStorageToLogical` is used as argument in a `call`.
///    This will trigger our function specialization rule to create `f_1` that accepets a
///    `StorageMember*`, and we will rewrite the IR again to:
///    ```
///       ptr : StorageType* = ...
///       m_ptr = FieldAddr(ptr, member)
///       call f_1, m_ptr
///    ```
///    Note that it is only correct to defer a load/CastStorageToLogicalDeref if the location
///    being loaded from is immutable. Otherwise, we might be changing the order of memory
///    operations and result in a change in application behavior. So this pass will also make sure
///    that we only create `CastStorageToLogicalDeref(x)` such that `x` is an immutable location,
///    such as an immutable temporary variable.
///
/// # Trailing Pointer Rewrite
///
/// Another transformation done in this pass is it also rewrites struct with unsized trailing
/// arrays. Since an unsized type isn't a physical type and cannot be used as a pointee type,
/// we will have problem translating the following code to SPIRV:
/// ```
/// struct Foo { int count; int[] values; }
/// uniform Foo* b;
/// ```
///
/// When we create a storage type for `Foo`, we will define it as:
/// ```
/// struct Foo_std430 { int count; }
/// ```
/// Where we removed the trailing array.
/// This makes `Foo_std430` an ordinary sized type that can be used freely as pointee type
/// in SPIRV.
///
/// However this does mean that we also need to translate things like `ptr->values[2]`
/// into `((int*)(ptr+1))[2]`. Which we also handle during step 2 of the algorithm.
/// (`maybeTranslateTrailingPointerGetElementAddress`)
///

namespace Slang
{

enum ConversionMethodKind
{
    Func,
    Opcode
};

struct ConversionMethod
{
    ConversionMethodKind kind = ConversionMethodKind::Func;
    union
    {
        IRFunc* func;
        IROp op;
    };
    ConversionMethod() { func = nullptr; }
    operator bool()
    {
        return kind == ConversionMethodKind::Func ? func != nullptr : op != kIROp_Nop;
    }
    ConversionMethod& operator=(IRFunc* f)
    {
        kind = ConversionMethodKind::Func;
        this->func = f;
        return *this;
    }
    ConversionMethod& operator=(IROp irop)
    {
        kind = ConversionMethodKind::Opcode;
        this->op = irop;
        return *this;
    }
    IRInst* apply(IRBuilder& builder, IRType* resultType, IRInst* operandAddr);
    void applyDestinationDriven(IRBuilder& builder, IRInst* dest, IRInst* operand);
};

struct TypeLoweringConfig
{
    AddressSpace addressSpace;
    IRTypeLayoutRuleName layoutRuleName;
    bool lowerToPhysicalType = true;

    static TypeLoweringConfig getLogicalTypeLoweringConfig(TypeLoweringConfig config)
    {
        TypeLoweringConfig result = config;
        result.lowerToPhysicalType = false;
        return result;
    }

    IRTypeLayoutRules* getLayoutRule() const { return IRTypeLayoutRules::get(layoutRuleName); }

    bool operator==(const TypeLoweringConfig& other) const
    {
        return addressSpace == other.addressSpace && layoutRuleName == other.layoutRuleName &&
               lowerToPhysicalType == other.lowerToPhysicalType;
    }
    HashCode getHashCode() const
    {
        return combineHash(
            Slang::getHashCode(addressSpace),
            Slang::getHashCode(layoutRuleName),
            Slang::getHashCode(lowerToPhysicalType));
    }
};

struct LoweredElementTypeInfo
{
    IRType* originalType;
    IRType* loweredType;
    IRType* loweredInnerArrayType =
        nullptr; // For matrix/array types that are lowered into a struct type, this is the
                 // inner array type of the data field.
    IRStructKey* loweredInnerStructKey =
        nullptr; // For matrix/array types that are lowered into a struct type, this is the
                 // struct key of the data field.
    ConversionMethod convertOriginalToLowered;
    ConversionMethod convertLoweredToOriginal;
};

/// Defines target-specific behavior of how to lower buffer element types.
struct BufferElementTypeLoweringPolicy : public RefObject
{
    /// Defines target-specific behavior of how to translate a non-composite logical type to a
    /// storage type.
    virtual LoweredElementTypeInfo lowerLeafLogicalType(
        IRType* type,
        TypeLoweringConfig config) = 0;

    /// Returns true if we should always create a fresh lowered storage type for a composite type,
    /// even if every member/element of the composite type is not changed by the lowering.
    virtual bool shouldAlwaysCreateLoweredStorageTypeForCompositeTypes(TypeLoweringConfig config)
    {
        SLANG_UNUSED(config);
        return false;
    }

    /// Returns true if the target requires all array of scalars or vectors inside a constant buffer
    /// to be translated into a 16-byte aligned vector type.
    virtual bool shouldTranslateArrayElementTo16ByteAlignedVectorForConstantBuffer()
    {
        return false;
    }

    /// Returns true if the target allows declaring a local var in Function address space with a
    /// StorageType that may have explicit layout. This is currently true for all targets except
    /// SPIRV.
    virtual bool canUseStorageTypeInLocalVar() { return true; }

    /// Returns true if a load from a location that a callee can borrow, such as a
    /// `ConstantBuffer`, can pass the address of that location to the callee in place of the
    /// address of a local copy. See `isBorrowableImmutableAddress`.
    virtual bool canForwardBorrowableAddressToCallee() { return true; }

    /// Returns whether this policy should lower the top-level element of a buffer or pointer.
    /// Use the enclosing buffer's configuration when inspecting inline fields. For example,
    /// a uint* field can stay a pointer in a Metal parameter block but needs integer storage
    /// in a structured buffer.
    ///
    /// A false positive can change type identity. With a non-natural layout, the framework
    /// can rebuild a struct even when all its fields keep their original representation.
    virtual bool needsElementLowering(IRType* elementType, TypeLoweringConfig config)
    {
        SLANG_UNUSED(config);
        return as<IRStructType>(elementType) || as<IRMatrixType>(elementType) ||
               as<IRArrayType>(elementType) || as<IRBoolType>(elementType);
    }

    /// Controls whether a pass invocation re-processes types that a prior
    /// invocation already decorated with [PhysicalType]. This is a pass-level
    /// policy decision, not a type-level predicate — it governs the
    /// relationship between multiple invocations of lowerBufferElementTypeToStorageType.
    ///
    /// The default (true) skips already-processed types to avoid double-lowering.
    /// Override to false when running a late pass that needs to further lower
    /// fields in types that were already partially processed by an earlier run.
    virtual bool shouldSkipPhysicalTypes() { return true; }
};

BufferElementTypeLoweringPolicy* getBufferElementTypeLoweringPolicy(
    BufferElementTypeLoweringPolicyKind kind,
    TargetProgram* target,
    BufferElementTypeLoweringOptions options);

TypeLoweringConfig getTypeLoweringConfigForBuffer(TargetProgram* target, IRType* bufferType);

IRInst* ConversionMethod::apply(IRBuilder& builder, IRType* resultType, IRInst* operandAddr)
{
    if (!*this)
        return builder.emitLoad(operandAddr);
    if (kind == ConversionMethodKind::Func)
        return builder.emitCallInst(resultType, func, 1, &operandAddr);
    else
    {
        auto val = builder.emitLoad(operandAddr);
        return builder.emitIntrinsicInst(resultType, op, 1, &val);
    }
}

void ConversionMethod::applyDestinationDriven(IRBuilder& builder, IRInst* dest, IRInst* operand)
{
    if (!*this)
    {
        builder.emitStore(dest, operand);
        return;
    }
    if (kind == ConversionMethodKind::Func)
    {
        IRInst* operands[] = {dest, operand};
        builder.emitCallInst(builder.getVoidType(), func, 2, operands);
    }
    else
    {
        auto val = builder.emitIntrinsicInst(
            tryGetPointedToOrBufferElementType(&builder, dest->getDataType()),
            op,
            1,
            &operand);
        builder.emitStore(dest, val);
    }
}

// Returns the number of elements N that ensures the IRVectorType(elementType,N)
// has 16-byte aligned size and N is no less than `minCount`.
IRIntegerValue get16ByteAlignedVectorElementCount(
    TargetProgram* target,
    IRType* elementType,
    IRIntegerValue minCount)
{
    IRSizeAndAlignment sizeAlignment;
    getNaturalSizeAndAlignment(target->getTargetReq(), elementType, &sizeAlignment);
    if (sizeAlignment.size)
        return align(sizeAlignment.size * minCount, 16) / sizeAlignment.size;
    return 4;
}

const char* getLayoutName(IRTypeLayoutRuleName name)
{
    switch (name)
    {
    case IRTypeLayoutRuleName::Std140:
        return "std140";
    case IRTypeLayoutRuleName::Std430:
        return "std430";
    case IRTypeLayoutRuleName::Natural:
        return "natural";
    case IRTypeLayoutRuleName::C:
        return "c";
    default:
        return "default";
    }
}

void maybeAddPhysicalTypeDecoration(IRBuilder& builder, IRInst* type, TypeLoweringConfig config)
{
    if (config.lowerToPhysicalType)
        builder.addPhysicalTypeDecoration(type);
}

struct LoweredElementTypeContext
{
    static const IRIntegerValue kMaxArraySizeToUnroll = 32;

    struct LoweredTypeMap : RefObject
    {
        Dictionary<IRType*, LoweredElementTypeInfo> loweredTypeInfo;
        Dictionary<IRType*, LoweredElementTypeInfo> mapLoweredTypeToInfo;
    };

    Dictionary<TypeLoweringConfig, RefPtr<LoweredTypeMap>> loweredTypeInfoMaps;
    RefPtr<BufferElementTypeLoweringPolicy> leafTypeLoweringPolicy;

    struct ConversionMethodKey
    {
        IRType* toType;
        IRType* fromType;
        bool operator==(const ConversionMethodKey& other) const
        {
            return toType == other.toType && fromType == other.fromType;
        }
        HashCode64 getHashCode() const
        {
            return combineHash(Slang::getHashCode(toType), Slang::getHashCode(fromType));
        }
    };

    Dictionary<ConversionMethodKey, ConversionMethod> conversionMethodMap;
    ConversionMethod getConversionMethod(IRType* toType, IRType* fromType)
    {
        ConversionMethodKey key;
        key.toType = toType;
        key.fromType = fromType;
        ConversionMethod method;
        conversionMethodMap.tryGetValue(key, method);
        return method;
    }

    SlangMatrixLayoutMode defaultMatrixLayout = SLANG_MATRIX_LAYOUT_ROW_MAJOR;
    TargetProgram* target;
    DiagnosticSink* sink;
    BufferElementTypeLoweringOptions options;

    struct SpecializationKey
    {
        IRFunc* callee;
        IRFuncType* specializedFuncType;
        bool operator==(const SpecializationKey& other) const
        {
            return (callee == other.callee && specializedFuncType == other.specializedFuncType);
        }
        HashCode64 getHashCode() const
        {
            return combineHash(Slang::getHashCode(callee), Slang::getHashCode(specializedFuncType));
        }
    };
    // Specialized functions that takes storage-typed pointers instead of logical-typed pointers.
    Dictionary<SpecializationKey, IRFunc*> specializedFuncs;
    Dictionary<IRFunc*, List<IRFunc*>> specializedFuncsByOriginal;

    LoweredElementTypeContext(
        TargetProgram* target,
        DiagnosticSink* inSink,
        BufferElementTypeLoweringOptions inOptions)
        : target(target), sink(inSink), options(inOptions)
    {
        leafTypeLoweringPolicy =
            getBufferElementTypeLoweringPolicy(options.loweringPolicyKind, target, options);
    }

    IRFunc* createArrayUnpackFunc(
        IRArrayType* arrayType,
        IRStructType* structType,
        IRStructKey* dataKey,
        LoweredElementTypeInfo innerTypeInfo)
    {
        IRBuilder builder(structType);
        builder.setInsertAfter(structType);
        auto func = builder.createFunc();
        auto refStructType = builder.getRefParamType(structType, AddressSpace::Generic);
        auto funcType = builder.getFuncType(1, (IRType**)&refStructType, arrayType);
        func->setFullType(funcType);
        builder.addNameHintDecoration(func, UnownedStringSlice("unpackStorage"));
        builder.addForceInlineDecoration(func);
        builder.setInsertInto(func);
        builder.emitBlock();
        auto packedParam = builder.emitParam(refStructType);
        auto packedArray = builder.emitFieldAddress(packedParam, dataKey);
        auto count = getArraySizeVal(arrayType->getElementCount());
        IRInst* result = nullptr;
        if (count <= kMaxArraySizeToUnroll)
        {
            // If the array is small enough, just process each element directly.
            List<IRInst*> args;
            args.setCount((Index)count);
            for (IRIntegerValue ii = 0; ii < count; ++ii)
            {
                auto packedElementAddr = builder.emitElementAddress(packedArray, ii);
                auto originalElement = innerTypeInfo.convertLoweredToOriginal.apply(
                    builder,
                    innerTypeInfo.originalType,
                    packedElementAddr);
                args[(Index)ii] = originalElement;
            }
            result = builder.emitMakeArray(arrayType, (UInt)args.getCount(), args.getBuffer());
        }
        else
        {
            // The general case for large arrays is to emit a loop through the elements.
            IRVar* resultVar = builder.emitVar(arrayType);
            IRBlock* loopBodyBlock;
            IRBlock* loopBreakBlock;
            auto loopParam = emitLoopBlocks(
                &builder,
                builder.getIntValue(builder.getIntType(), 0),
                builder.getIntValue(builder.getIntType(), count),
                loopBodyBlock,
                loopBreakBlock);

            builder.setInsertBefore(loopBodyBlock->getFirstOrdinaryInst());
            auto packedElementAddr = builder.emitElementAddress(packedArray, loopParam);
            auto originalElement = innerTypeInfo.convertLoweredToOriginal.apply(
                builder,
                innerTypeInfo.originalType,
                packedElementAddr);
            auto varPtr = builder.emitElementAddress(resultVar, loopParam);
            builder.emitStore(varPtr, originalElement);
            builder.setInsertInto(loopBreakBlock);
            result = builder.emitLoad(resultVar);
        }
        builder.emitReturn(result);
        return func;
    }

    IRFunc* createArrayPackFunc(
        IRArrayType* arrayType,
        IRStructType* structType,
        IRStructKey* arrayStructKey,
        LoweredElementTypeInfo innerTypeInfo)
    {
        IRBuilder builder(structType);
        builder.setInsertAfter(structType);
        auto func = builder.createFunc();
        auto outLoweredType = builder.getRefParamType(structType, AddressSpace::Generic);
        IRType* paramTypes[] = {outLoweredType, structType};
        auto funcType = builder.getFuncType(2, paramTypes, builder.getVoidType());
        func->setFullType(funcType);
        builder.addNameHintDecoration(func, UnownedStringSlice("packStorage"));
        builder.addForceInlineDecoration(func);
        builder.setInsertInto(func);
        builder.emitBlock();
        auto outParam = builder.emitParam(outLoweredType);
        auto originalParam = builder.emitParam(arrayType);
        auto count = getArraySizeVal(arrayType->getElementCount());
        auto destArray = builder.emitFieldAddress(outParam, arrayStructKey);
        if (count <= kMaxArraySizeToUnroll)
        {
            // If the array is small enough, just process each element directly.
            List<IRInst*> args;
            args.setCount((Index)count);
            for (IRIntegerValue ii = 0; ii < count; ++ii)
            {
                auto originalElement = builder.emitElementExtract(originalParam, ii);
                auto destArrayElement = builder.emitElementAddress(destArray, ii);
                innerTypeInfo.convertOriginalToLowered.applyDestinationDriven(
                    builder,
                    destArrayElement,
                    originalElement);
            }
        }
        else
        {
            // The general case for large arrays is to emit a loop through the elements.
            IRBlock* loopBodyBlock;
            IRBlock* loopBreakBlock;
            auto loopParam = emitLoopBlocks(
                &builder,
                builder.getIntValue(builder.getIntType(), 0),
                builder.getIntValue(builder.getIntType(), count),
                loopBodyBlock,
                loopBreakBlock);

            builder.setInsertBefore(loopBodyBlock->getFirstOrdinaryInst());
            auto originalElement = builder.emitElementExtract(originalParam, loopParam);
            auto varPtr = builder.emitElementAddress(destArray, loopParam);
            innerTypeInfo.convertOriginalToLowered.applyDestinationDriven(
                builder,
                varPtr,
                originalElement);
            builder.setInsertInto(loopBreakBlock);
        }
        builder.emitReturn();
        return func;
    }

    LoweredElementTypeInfo getLoweredTypeInfoImpl(IRType* type, TypeLoweringConfig config)
    {
        IRBuilder builder(type);
        builder.setInsertAfter(type);

        LoweredElementTypeInfo info;
        info.originalType = type;
        if (auto arrayTypeBase = as<IRArrayTypeBase>(type))
        {
            auto loweredInnerTypeInfo = getLoweredTypeInfo(arrayTypeBase->getElementType(), config);

            if (config.layoutRuleName == IRTypeLayoutRuleName::Std140 &&
                leafTypeLoweringPolicy
                    ->shouldTranslateArrayElementTo16ByteAlignedVectorForConstantBuffer())
            {
                // For constant buffer layout, we need to use 16-byte-aligned vector if
                // we are required to ensure array element types has 16-byte stride.
                // We only need to handle the case where the element type is a scalar or vector
                // type here, because if the element type is a matrix type or struct type,
                // the size promotion will be handled during lowering of the element type.
                IRType* packedVectorType = nullptr;
                if (auto vectorType = as<IRVectorType>(loweredInnerTypeInfo.loweredType))
                {
                    packedVectorType = builder.getVectorType(
                        vectorType->getElementType(),
                        builder.getIntValue(get16ByteAlignedVectorElementCount(
                            target,
                            vectorType->getElementType(),
                            getIntVal(vectorType->getElementCount()))));
                    if (packedVectorType != loweredInnerTypeInfo.originalType)
                    {
                        loweredInnerTypeInfo.convertLoweredToOriginal = kIROp_VectorReshape;
                        loweredInnerTypeInfo.convertOriginalToLowered = kIROp_VectorReshape;
                    }
                }
                else if (auto scalarType = as<IRBasicType>(loweredInnerTypeInfo.loweredType))
                {
                    packedVectorType = builder.getVectorType(
                        loweredInnerTypeInfo.loweredType,
                        get16ByteAlignedVectorElementCount(target, scalarType, 1));
                    loweredInnerTypeInfo.convertLoweredToOriginal = kIROp_VectorReshape;
                    loweredInnerTypeInfo.convertOriginalToLowered = kIROp_MakeVectorFromScalar;
                }
                if (packedVectorType)
                {
                    loweredInnerTypeInfo.loweredType = packedVectorType;
                    if (loweredInnerTypeInfo.convertLoweredToOriginal)
                        conversionMethodMap[ConversionMethodKey{
                            packedVectorType,
                            loweredInnerTypeInfo.originalType}] =
                            loweredInnerTypeInfo.convertOriginalToLowered;
                    if (loweredInnerTypeInfo.convertOriginalToLowered)
                        conversionMethodMap[ConversionMethodKey{
                            loweredInnerTypeInfo.originalType,
                            packedVectorType}] = loweredInnerTypeInfo.convertLoweredToOriginal;
                }
            }

            // We can skip lowering this type if all field types are unchanged, unless the target
            // specific policy tells us to always create a lowered type.
            if (!leafTypeLoweringPolicy->shouldAlwaysCreateLoweredStorageTypeForCompositeTypes(
                    config))
            {
                if (!loweredInnerTypeInfo.convertLoweredToOriginal)
                {
                    info.loweredType = type;
                    return info;
                }
            }

            bool needExplicitLayout = config.lowerToPhysicalType;
            auto arrayType = as<IRArrayType>(arrayTypeBase);
            if (arrayType)
            {
                auto loweredType = builder.createStructType();
                maybeAddPhysicalTypeDecoration(builder, loweredType, config);

                info.loweredType = loweredType;
                StringBuilder nameSB;
                nameSB << "_Array_" << getLayoutName(config.layoutRuleName) << "_";
                getTypeNameHint(nameSB, arrayType->getElementType());
                if (!config.lowerToPhysicalType)
                    nameSB << "_logical";
                nameSB << getArraySizeVal(arrayType->getElementCount());

                builder.addNameHintDecoration(
                    loweredType,
                    nameSB.produceString().getUnownedSlice());
                auto structKey = builder.createStructKey();
                builder.addNameHintDecoration(structKey, UnownedStringSlice("data"));
                IRSizeAndAlignment elementSizeAlignment;
                getSizeAndAlignment(
                    target->getTargetReq(),
                    config.getLayoutRule(),
                    loweredInnerTypeInfo.loweredType,
                    &elementSizeAlignment);
                elementSizeAlignment =
                    config.getLayoutRule()->alignCompositeElement(elementSizeAlignment);
                auto innerArrayType = builder.getArrayType(
                    loweredInnerTypeInfo.loweredType,
                    arrayType->getElementCount(),
                    needExplicitLayout ? builder.getIntValue(
                                             builder.getUIntType(),
                                             elementSizeAlignment.getStride())
                                       : nullptr);
                builder.createStructField(loweredType, structKey, innerArrayType);
                info.loweredInnerArrayType = innerArrayType;
                info.loweredInnerStructKey = structKey;
                info.convertLoweredToOriginal =
                    createArrayUnpackFunc(arrayType, loweredType, structKey, loweredInnerTypeInfo);
                info.convertOriginalToLowered =
                    createArrayPackFunc(arrayType, loweredType, structKey, loweredInnerTypeInfo);
            }
            else
            {
                IRSizeAndAlignment elementSizeAlignment;
                getSizeAndAlignment(
                    target->getTargetReq(),
                    config.getLayoutRule(),
                    loweredInnerTypeInfo.loweredType,
                    &elementSizeAlignment);
                elementSizeAlignment =
                    config.getLayoutRule()->alignCompositeElement(elementSizeAlignment);
                auto innerArrayType = builder.getArrayTypeBase(
                    arrayTypeBase->getOp(),
                    loweredInnerTypeInfo.loweredType,
                    nullptr,
                    needExplicitLayout ? builder.getIntValue(
                                             builder.getUIntType(),
                                             elementSizeAlignment.getStride())
                                       : nullptr);
                maybeAddPhysicalTypeDecoration(builder, innerArrayType, config);
                info.loweredType = innerArrayType;
            }
            return info;
        }
        else if (auto structType = as<IRStructType>(type))
        {
            List<LoweredElementTypeInfo> fieldLoweredTypeInfo;
            bool isTrivial = true;
            for (auto field : structType->getFields())
            {
                auto loweredFieldTypeInfo = getLoweredTypeInfo(field->getFieldType(), config);
                fieldLoweredTypeInfo.add(loweredFieldTypeInfo);
                if (loweredFieldTypeInfo.convertLoweredToOriginal ||
                    config.layoutRuleName != IRTypeLayoutRuleName::Natural)
                    isTrivial = false;
            }

            // We can skip lowering this type if all field types are unchanged, unless the target
            // specific policy tells us to always create a lowered type.
            if (!leafTypeLoweringPolicy->shouldAlwaysCreateLoweredStorageTypeForCompositeTypes(
                    config))
            {
                if (isTrivial)
                {
                    info.loweredType = type;
                    return info;
                }
            }
            auto loweredType = builder.createStructType();
            maybeAddPhysicalTypeDecoration(builder, loweredType, config);

            StringBuilder nameSB;
            getTypeNameHint(nameSB, type);
            nameSB << "_" << getLayoutName(config.layoutRuleName);
            if (!config.lowerToPhysicalType)
                nameSB << "_logical";
            builder.addNameHintDecoration(loweredType, nameSB.produceString().getUnownedSlice());
            info.loweredType = loweredType;
            // Create fields.
            {
                Index fieldId = 0;
                for (auto field : structType->getFields())
                {
                    auto& loweredFieldTypeInfo = fieldLoweredTypeInfo[fieldId];
                    // When lowering type for user pointer, skip fields that are unsized array.
                    if (config.addressSpace == AddressSpace::UserPointer &&
                        as<IRUnsizedArrayType>(loweredFieldTypeInfo.loweredType))
                    {
                        fieldId++;
                        loweredFieldTypeInfo.loweredType = builder.getVoidType();
                        continue;
                    }
                    builder.createStructField(
                        loweredType,
                        field->getKey(),
                        loweredFieldTypeInfo.loweredType);
                    fieldId++;
                }
            }

            // Create unpack func.
            {
                builder.setInsertAfter(loweredType);
                info.convertLoweredToOriginal = builder.createFunc();
                builder.setInsertInto(info.convertLoweredToOriginal.func);
                builder.addNameHintDecoration(
                    info.convertLoweredToOriginal.func,
                    UnownedStringSlice("unpackStorage"));
                builder.addForceInlineDecoration(info.convertLoweredToOriginal.func);
                auto refLoweredType = builder.getRefParamType(loweredType, AddressSpace::Generic);
                info.convertLoweredToOriginal.func->setFullType(
                    builder.getFuncType(1, (IRType**)&refLoweredType, type));
                builder.emitBlock();
                auto loweredParam = builder.emitParam(refLoweredType);
                List<IRInst*> args;
                Index fieldId = 0;
                for (auto field : structType->getFields())
                {
                    if (as<IRVoidType>(fieldLoweredTypeInfo[fieldId].loweredType))
                    {
                        fieldId++;
                        continue;
                    }
                    auto storageField = builder.emitFieldAddress(loweredParam, field->getKey());
                    auto unpackedField =
                        fieldLoweredTypeInfo[fieldId].convertLoweredToOriginal.apply(
                            builder,
                            field->getFieldType(),
                            storageField);
                    args.add(unpackedField);
                    fieldId++;
                }
                auto result = builder.emitMakeStruct(type, args);
                builder.emitReturn(result);
            }

            // Create pack func.
            {
                builder.setInsertAfter(info.convertLoweredToOriginal.func);
                info.convertOriginalToLowered = builder.createFunc();
                builder.setInsertInto(info.convertOriginalToLowered.func);
                builder.addNameHintDecoration(
                    info.convertOriginalToLowered.func,
                    UnownedStringSlice("packStorage"));
                builder.addForceInlineDecoration(info.convertOriginalToLowered.func);

                auto outLoweredType = builder.getRefParamType(loweredType, AddressSpace::Generic);
                IRType* paramTypes[] = {outLoweredType, type};
                info.convertOriginalToLowered.func->setFullType(
                    builder.getFuncType(2, paramTypes, builder.getVoidType()));
                builder.emitBlock();
                auto outParam = builder.emitParam(outLoweredType);
                auto param = builder.emitParam(type);
                List<IRInst*> args;
                Index fieldId = 0;
                for (auto field : structType->getFields())
                {
                    if (as<IRVoidType>(fieldLoweredTypeInfo[fieldId].loweredType))
                    {
                        fieldId++;
                        continue;
                    }
                    auto fieldVal =
                        builder.emitFieldExtract(field->getFieldType(), param, field->getKey());
                    auto destAddr = builder.emitFieldAddress(outParam, field->getKey());

                    fieldLoweredTypeInfo[fieldId].convertOriginalToLowered.applyDestinationDriven(
                        builder,
                        destAddr,
                        fieldVal);
                    fieldId++;
                }
                builder.emitReturn();
            }

            return info;
        }
        return leafTypeLoweringPolicy->lowerLeafLogicalType(type, config);
    }

    LoweredTypeMap& getTypeLoweringMap(TypeLoweringConfig config)
    {
        RefPtr<LoweredTypeMap> map;
        if (loweredTypeInfoMaps.tryGetValue(config, map))
            return *map;
        map = new LoweredTypeMap();
        loweredTypeInfoMaps.add(config, map);
        return *map;
    }

    LoweredElementTypeInfo getLoweredTypeInfo(IRType* type, TypeLoweringConfig config)
    {
        // If `type` is already a lowered type, no more lowering is required.
        LoweredElementTypeInfo info;
        auto& map = getTypeLoweringMap(config);
        auto& mapLoweredTypeToInfo = map.mapLoweredTypeToInfo;
        auto& loweredTypeInfo = map.loweredTypeInfo;
        if (mapLoweredTypeToInfo.tryGetValue(type))
        {
            info.originalType = type;
            info.loweredType = type;
            return info;
        }
        if (loweredTypeInfo.tryGetValue(type, info))
            return info;
        info = getLoweredTypeInfoImpl(type, config);
        IRSizeAndAlignment sizeAlignment;
        getSizeAndAlignment(
            target->getTargetReq(),
            config.getLayoutRule(),
            info.loweredType,
            &sizeAlignment);
        loweredTypeInfo.set(type, info);
        mapLoweredTypeToInfo.set(info.loweredType, info);
        conversionMethodMap[{info.originalType, info.loweredType}] = info.convertLoweredToOriginal;
        conversionMethodMap[{info.loweredType, info.originalType}] = info.convertOriginalToLowered;
        return info;
    }

    IRType* getLoweredPtrLikeType(IRType* originalPtrLikeType, IRType* newElementType)
    {
        IRBuilder builder(newElementType);
        builder.setInsertAfter(newElementType);
        if (auto ptrType = as<IRPtrTypeBase>(originalPtrLikeType))
        {
            return builder.getPtrType(newElementType, ptrType);
        }

        if (as<IRPointerLikeType>(originalPtrLikeType) ||
            as<IRHLSLStructuredBufferTypeBase>(originalPtrLikeType) ||
            as<IRGLSLShaderStorageBufferType>(originalPtrLikeType))
        {
            ShortList<IRInst*> operands;
            operands.add(newElementType);
            for (UInt i = 1; i < originalPtrLikeType->getOperandCount(); i++)
            {
                operands.add(originalPtrLikeType->getOperand(i));
            }
            return (IRType*)builder.emitIntrinsicInst(
                builder.getTypeKind(),
                originalPtrLikeType->getOp(),
                (UInt)operands.getCount(),
                operands.getArrayView().getBuffer());
        }
        SLANG_UNREACHABLE("unhandled ptr like or buffer type");
    }

    IRInst* getStoreVal(IRInst* storeInst)
    {
        if (auto store = as<IRStore>(storeInst))
            return store->getVal();
        else if (auto sbStore = as<IRRWStructuredBufferStore>(storeInst))
            return sbStore->getVal();
        return nullptr;
    }

    struct MatrixAddrWorkItem
    {
        IRInst* matrixAddrInst;
        TypeLoweringConfig config;
    };

    IRInst* getBufferAddr(IRBuilder& builder, IRInst* loadStoreInst, IRInst* baseAddr)
    {
        switch (loadStoreInst->getOp())
        {
        case kIROp_Load:
        case kIROp_Store:
            return baseAddr;
        case kIROp_StructuredBufferLoad:
        case kIROp_StructuredBufferLoadStatus:
        case kIROp_RWStructuredBufferLoad:
        case kIROp_RWStructuredBufferLoadStatus:
        case kIROp_RWStructuredBufferStore:
            {
                auto elementType =
                    tryGetPointedToOrBufferElementType(&builder, baseAddr->getDataType());
                return builder.emitRWStructuredBufferGetElementPtr(
                    getPointerTypeWithBufferLayout(builder, baseAddr->getDataType(), elementType),
                    baseAddr,
                    loadStoreInst->getOperand(1));
            }
        default:
            return nullptr;
        }
    }

    bool maybeTranslateTrailingPointerGetElementAddress(
        IRBuilder& builder,
        IRFieldAddress* fieldAddr,
        IRCastStorageToLogicalBase* castInst,
        TypeLoweringConfig& config,
        List<IRCastStorageToLogicalBase*>& castInstWorkList)
    {
        // If we are accessing an unsized array element from a pointer, we need to
        // compute
        // the trailing ptr that points to the first element of the array.
        // And then replace all getElementPtr(arrayPtr, index) with
        // getOffsetPtr(trailingPtr, index).

        auto ptrType = as<IRPtrTypeBase>(fieldAddr->getDataType());
        if (!ptrType)
            return false;
        if (ptrType->getAddressSpace() != AddressSpace::UserPointer)
            return false;
        if (auto unsizedArrayType = as<IRUnsizedArrayType>(ptrType->getValueType()))
        {
            builder.setInsertBefore(fieldAddr);
            auto newArrayPtrVal = fieldAddr->getBase();
            auto loweredInnerType = getLoweredTypeInfo(unsizedArrayType->getElementType(), config);

            IRSizeAndAlignment arrayElementSizeAlignment;
            getSizeAndAlignment(
                target->getTargetReq(),
                config.getLayoutRule(),
                loweredInnerType.loweredType,
                &arrayElementSizeAlignment);
            IRSizeAndAlignment baseSizeAlignment;
            getSizeAndAlignment(
                target->getTargetReq(),
                config.getLayoutRule(),
                tryGetPointedToOrBufferElementType(&builder, fieldAddr->getBase()->getDataType()),
                &baseSizeAlignment);

            // Convert pointer to uint64 and adjust offset.
            IRIntegerValue offset = baseSizeAlignment.size;
            offset = align(offset, arrayElementSizeAlignment.alignment);
            if (offset != 0)
            {
                auto rawPtr = builder.emitBitCast(builder.getUInt64Type(), newArrayPtrVal);
                newArrayPtrVal = builder.emitAdd(
                    rawPtr->getFullType(),
                    rawPtr,
                    builder.getIntValue(builder.getUInt64Type(), offset));
            }
            newArrayPtrVal = builder.emitBitCast(
                builder.getPtrType(loweredInnerType.loweredType, ptrType),
                newArrayPtrVal);
            traverseUses(
                fieldAddr,
                [&](IRUse* fieldAddrUse)
                {
                    auto fieldAddrUser = fieldAddrUse->getUser();
                    if (fieldAddrUser->getOp() == kIROp_GetElementPtr)
                    {
                        builder.setInsertBefore(fieldAddrUser);
                        auto newElementPtr =
                            builder.emitGetOffsetPtr(newArrayPtrVal, fieldAddrUser->getOperand(1));
                        auto castedGEP = builder.emitCastStorageToLogical(
                            fieldAddrUser->getFullType(),
                            newElementPtr,
                            castInst->getLayoutConfig());
                        fieldAddrUser->replaceUsesWith(castedGEP);
                        fieldAddrUser->removeAndDeallocate();
                        if (auto castStorage = as<IRCastStorageToLogicalBase>(castedGEP))
                            castInstWorkList.add(castStorage);
                    }
                    else if (fieldAddrUser->getOp() == kIROp_GetOffsetPtr)
                    {
                    }
                    else
                    {
                        SLANG_UNEXPECTED("unknown use of pointer to unsized array.");
                    }
                });
            SLANG_ASSERT(!fieldAddr->hasUses());
            fieldAddr->removeAndDeallocate();
            return true;
        }
        return false;
    }


    // Helper function to discover all `call`s in `func` that has at least one argument
    // that is `CastStorageToPhysical`.
    void discoverCallsToProcess(List<IRCall*>& callWorkList, IRFunc* func)
    {
        for (auto block : func->getBlocks())
        {
            for (auto inst : block->getChildren())
            {
                auto call = as<IRCall>(inst);
                if (!call)
                    continue;
                for (UInt i = 0; i < call->getArgCount(); i++)
                {
                    auto arg = call->getArg(i);
                    if (arg->getOp() == kIROp_CastStorageToLogical)
                    {
                        callWorkList.add(call);
                        break;
                    }
                }
            }
        }
    }

    // Given a load/structured-buffer-load instruction `loadInst`, and a new base pointer
    // `newBasePtr`, return the source address that can be used to represent the source address
    // of the load instruction, but with `newBasePtr` as the base structured buffer pointer.
    IRInst* getSourceAddrFromLoadInstWithNewBase(
        IRBuilder& builder,
        IRInst* loadInst,
        IRInst* newBasePtr)
    {
        switch (loadInst->getOp())
        {
        case kIROp_Load:
            // A simple load does not have any extra access chain info, so we
            // can simply return the new base pointer.
            return newBasePtr;
        case kIROp_StructuredBufferLoad:
        case kIROp_StructuredBufferLoadStatus:
        case kIROp_RWStructuredBufferLoad:
        case kIROp_RWStructuredBufferLoadStatus:
            // For structured buffer loads, the new address can be obtained by
            // getting the element pointer from the new base pointer and the original
            // index operand.
            {
                auto elementType =
                    tryGetPointedToOrBufferElementType(&builder, newBasePtr->getDataType());
                return builder.emitRWStructuredBufferGetElementPtr(
                    getPointerTypeWithBufferLayout(builder, newBasePtr->getDataType(), elementType),
                    newBasePtr,
                    loadInst->getOperand(1));
            }
        default:
            return nullptr;
        }
    }

    IRMakeStorageTypeLoweringConfig* emitTypeLoweringConfigToIR(
        IRBuilder& builder,
        TypeLoweringConfig config)
    {
        return builder.emitMakeStorageTypeLoweringConfig(
            config.addressSpace,
            config.layoutRuleName,
            config.lowerToPhysicalType);
    }

    TypeLoweringConfig getTypeLoweringConfigFromInst(IRMakeStorageTypeLoweringConfig* inst)
    {
        SLANG_ASSERT(inst);
        TypeLoweringConfig config;
        config.addressSpace = (AddressSpace)getIntVal(inst->getAddressSpace());
        config.layoutRuleName = (IRTypeLayoutRuleName)getIntVal(inst->getLayoutRule());
        config.lowerToPhysicalType = getIntVal(inst->getLowerToPhysicalType()) != 0;
        return config;
    }

    // Locations that have already been reported as taking the address of a buffer element
    // whose type requires layout conversion. A single address expression can reach the
    // check through several cast-push-through steps, and one error per source location
    // keeps the diagnostic readable.
    HashSet<SourceLoc::RawValue> diagnosedAddressOfBufferElementRequiringLayoutConversionLocs;

    // Determine whether re-emitting `fieldAddress` against `basePtr` can succeed: the type
    // that `basePtr` points to must define a field for `fieldKey`. Every legal use of this
    // pass's push-through satisfies this, because the field key and the storage struct come
    // from the same TypeLoweringConfig. A function specialized to take a storage-typed
    // pointer can instead mix two configs: the body was rewritten against the parameter's
    // natural layout while the argument points into a buffer whose element type uses a
    // target layout (std430 and friends). The wrapper structs those configs mint are
    // distinct types with distinct field keys, so the key lookup fails and the address
    // cannot be lowered.
    //
    // The base-type case analysis mirrors `IRBuilder::emitFieldAddress`, which resolves the
    // same lookup: both call sites pass the storage operand of a cast (always a pointer) or
    // an address re-emitted against it, and a non-pointer base cannot get past that builder
    // without tripping its own asserts. Treating such a base as unresolvable is the safe
    // outcome for every input the re-emission can receive.
    bool canResolveFieldAddressAgainstStorageBase(IRInst* basePtr, IRStructKey* fieldKey)
    {
        auto basePtrType = unwrapAttributedType(basePtr->getDataType());
        IRType* valueType = nullptr;
        if (auto ptrType = as<IRPtrTypeBase>(basePtrType))
        {
            valueType = ptrType->getValueType();
        }
        else if (auto ptrLikeType = as<IRPointerLikeType>(basePtrType))
        {
            valueType = ptrLikeType->getElementType();
        }
        else
        {
            return false;
        }
        return findStructField(valueType, fieldKey) != nullptr;
    }

    // Report that the address of a buffer element whose type requires layout conversion is
    // being used as a pointer, and neutralize the addressing instruction so no later phase
    // trips over the storage type it cannot resolve. Consider this example:
    //
    //     struct Foo { uint64_t vals[64]; }
    //     RWStructuredBuffer<Foo> buf;
    //     uint64_t test(Foo* f) { return f.vals[0]; }
    //     test(&buf[0]);
    //
    // The pass lowers `uint64_t[64]` twice, once as the buffer's element type (std430) and
    // once as the pointee of `test`'s parameter (natural). Each lowering wraps the array in
    // its own struct with its own field key, so pushing the call-site cast into the
    // specialized callee re-emits a field address whose key the std430 storage struct does
    // not define. We report that as a user error and replace the address with a poison
    // value.
    //
    // The caller must not reference `inst` after this call: it has been removed from the
    // IR (with all its uses replaced by the poison), and both call sites return immediately
    // from the use traversal on that account — nothing else in the traversal may observe
    // the unlowerable address.
    //
    // The poison must survive the IR passes that still run after this one; it never reaches
    // a target emitter, because compilation stops with the reported error before emission.
    void diagnoseAndNeutralizeAddressOfBufferElementRequiringLayoutConversion(
        IRBuilder& builder,
        IRInst* inst)
    {
        auto loc = getDiagnosticSourceLoc(inst);
        // An invalid location is never deduplicated: every locationless failure shares
        // the same raw value, so collapsing them would report one error for what may be
        // many distinct unsupported sites.
        if (!loc.isValid() ||
            diagnosedAddressOfBufferElementRequiringLayoutConversionLocs.add(loc.getRaw()))
        {
            sink->diagnose(
                Diagnostics::AddressOfBufferElementRequiringLayoutConversion{.location = loc});
        }
        builder.setInsertBefore(inst);
        inst->replaceUsesWith(builder.getPoison(inst->getFullType()));
        inst->removeAndDeallocate();
    }

    // Push each `CastStorageToLogical` toward the instructions that consume the logical
    // value, so packing and unpacking happen only at the fields actually used. Call
    // instructions are processed after the other users, once every cast has been pushed
    // into the call argument lists. Addressing that crosses a mixed-config chain cannot be
    // lowered (see `canResolveFieldAddressAgainstStorageBase`); this function reports it
    // through `sink` and replaces the offending instruction with poison, after which the
    // use-traversal callback must return at once: the neutralized instruction no longer
    // exists.
    void deferStorageToLogicalCasts(
        IRModule* module,
        List<IRCastStorageToLogicalBase*> castInstWorkList)
    {
        IRBuilder builder(module);

        while (castInstWorkList.getCount())
        {
            // We process call instructions after other instructions, so we
            // can be sure that all castStorageToLogical insts have already
            // been pushed to the call argument lists before we process it.
            HashSet<IRCall*> callWorkListSet;
            // Defer the storage-to-logical cast operation to latest possible time to avoid
            // unnecessary packing/unpacking.
            for (Index i = 0; i < castInstWorkList.getCount(); i++)
            {
                auto castInst = castInstWorkList[i];
                auto ptrVal = castInst->getOperand(0);
                auto config = getTypeLoweringConfigFromInst(castInst->getLayoutConfig());
                traverseUses(
                    castInst,
                    [&](IRUse* use)
                    {
                        auto user = use->getUser();
                        switch (user->getOp())
                        {
                        case kIROp_FieldAddress:
                            if (!isUseBaseAddrOperand(use, user))
                                break;
                            // If our logical struct type ends with an unsized array field, the
                            // storage struct type won't have this field defined.
                            // Therefore, all fieldAddress(obj, lastField) inst retrieving the last
                            // field of such struct should be translated into
                            // `(ArrayElementType*)((StorageStruct*)(obj)+1) + idx`.
                            // That is, we should first compute the tailing pointer of the
                            // struct, and replace all getElementPtr(fieldAddr, idx) with
                            // getOffsetPtr(tailingPtr, idx).
                            if (maybeTranslateTrailingPointerGetElementAddress(
                                    builder,
                                    (IRFieldAddress*)user,
                                    castInst,
                                    config,
                                    castInstWorkList))
                                return;
                            [[fallthrough]];
                        case kIROp_GetElementPtr:
                        case kIROp_GetOffsetPtr:
                        case kIROp_RWStructuredBufferGetElementPtr:
                            {
                                // gep(castStorageToLogical(x)) ==> castStorageToLogical(gep(x))
                                if (!isUseBaseAddrOperand(use, user))
                                    break;
                                auto logicalBaseType = castInst->getDataType();
                                auto logicalType = user->getDataType();
                                IRInst* storageBaseAddr = ptrVal;
                                IRPtrTypeBase* ptrType = as<IRPtrTypeBase>(logicalType);
                                auto originalBaseValueType =
                                    tryGetPointedToOrBufferElementType(&builder, logicalBaseType);
                                if (user->getOp() == kIROp_GetElementPtr)
                                {
                                    // If original type is an array, the lowered type will be a
                                    // struct. In that case, all existing address insts should be
                                    // appended with a field extract.
                                    if (as<IRArrayType>(originalBaseValueType))
                                    {
                                        auto arrayLowerInfo =
                                            getLoweredTypeInfo(originalBaseValueType, config);
                                        if (arrayLowerInfo.loweredInnerArrayType)
                                        {
                                            // This check is defense-in-depth: it guards a
                                            // wrapper access keyed by the cast's `config`
                                            // against a storage base that config did not
                                            // lower, which no known input produces today —
                                            // the callee's own rewriting round decomposes
                                            // array addressing into wrapper field addresses
                                            // first, so mixed-config failures reach the
                                            // FieldAddress key check in the push-through
                                            // switch instead. A future caller that
                                            // synthesizes a config-keyed wrapper access
                                            // against a foreign storage base is caught
                                            // here rather than by a builder assertion.
                                            if (!canResolveFieldAddressAgainstStorageBase(
                                                    ptrVal,
                                                    arrayLowerInfo.loweredInnerStructKey))
                                            {
                                                diagnoseAndNeutralizeAddressOfBufferElementRequiringLayoutConversion(
                                                    builder,
                                                    user);
                                                return;
                                            }
                                            builder.setInsertBefore(user);
                                            List<IRInst*> args;
                                            for (UInt i = 0; i < user->getOperandCount(); i++)
                                                args.add(user->getOperand(i));
                                            storageBaseAddr = builder.emitFieldAddress(
                                                builder.getPtrType(
                                                    arrayLowerInfo.loweredInnerArrayType,
                                                    ptrType),
                                                ptrVal,
                                                arrayLowerInfo.loweredInnerStructKey);
                                            // The synthesized chain replaces `user`, and a
                                            // later cast-push-through round re-emits against
                                            // it in turn. The chain carries `user`'s location,
                                            // so a diagnostic raised against it still points
                                            // at user code.
                                            storageBaseAddr->sourceLoc = user->sourceLoc;
                                        }
                                    }
                                    if (as<IRMatrixType>(originalBaseValueType))
                                    {
                                        // We are trying to get a pointer to a lowered matrix
                                        // element. We process these insts at a later phase.
                                        // Matrix addressing that crosses a mixed-config chain
                                        // does not dispatch here: the callee's own rewriting
                                        // round has already decomposed it into wrapper field
                                        // addresses, so the FieldAddress guard below is what
                                        // reports it.
                                        SLANG_ASSERT(user->getOp() == kIROp_GetElementPtr);
                                        lowerMatrixAddresses(
                                            module,
                                            MatrixAddrWorkItem{user, config});
                                        break;
                                    }
                                }

                                builder.setInsertBefore(user);
                                IRInst* storageGEP = nullptr;
                                switch (user->getOp())
                                {
                                case kIROp_GetElementPtr:
                                case kIROp_FieldAddress:
                                    {
                                        // Only a FieldAddress can fail the key check here: it
                                        // names a field by its per-config struct key, while a
                                        // GetElementPtr names an element by position. The
                                        // failing input shape is a mixed-config chain whose
                                        // callee body was already rewritten into wrapper
                                        // field addresses (array and matrix members alike),
                                        // so the key belongs to a config the storage base was
                                        // not lowered under.
                                        if (user->getOp() == kIROp_FieldAddress &&
                                            !canResolveFieldAddressAgainstStorageBase(
                                                storageBaseAddr,
                                                as<IRStructKey>(
                                                    ((IRFieldAddress*)user)->getField())))
                                        {
                                            diagnoseAndNeutralizeAddressOfBufferElementRequiringLayoutConversion(
                                                builder,
                                                user);
                                            return;
                                        }
                                        // For standard gep instructions, use the
                                        // IR builder to auto-deduce result type
                                        // of the new GEP inst.
                                        ShortList<IRInst*> newArgs;
                                        for (UInt i = 1; i < user->getOperandCount(); i++)
                                            newArgs.add(user->getOperand(i));
                                        storageGEP = builder.emitElementAddress(
                                            storageBaseAddr,
                                            newArgs.getArrayView().arrayView);
                                        break;
                                    }
                                default:
                                    {
                                        // For non-standard gep instructions, e.g.
                                        // RWStructuredBufferGetElementPtr,
                                        // manually create the inst here.
                                        ShortList<IRInst*> newArgs;
                                        newArgs.add(storageBaseAddr);
                                        for (UInt i = 1; i < user->getOperandCount(); i++)
                                            newArgs.add(user->getOperand(i));
                                        auto logicalValueType = tryGetPointedToOrBufferElementType(
                                            &builder,
                                            logicalType);
                                        auto storageTypeInfo =
                                            getLoweredTypeInfo(logicalValueType, config);
                                        storageGEP = builder.emitIntrinsicInst(
                                            builder.getPtrType(
                                                storageTypeInfo.loweredType,
                                                ptrType),
                                            user->getOp(),
                                            newArgs.getCount(),
                                            newArgs.getArrayView().getBuffer());
                                        break;
                                    }
                                }
                                // The re-emitted addressing chain replaces `user`, and a
                                // later cast-push-through round re-emits against these insts
                                // in turn. The chain carries `user`'s location, so a
                                // diagnostic raised against it still points at user code.
                                storageGEP->sourceLoc = user->sourceLoc;
                                auto castOfGEP = builder.emitCastStorageToLogical(
                                    logicalType,
                                    storageGEP,
                                    castInst->getLayoutConfig());
                                castOfGEP->sourceLoc = user->sourceLoc;
                                user->replaceUsesWith(castOfGEP);
                                user->removeAndDeallocate();
                                if (auto castStorage = as<IRCastStorageToLogical>(castOfGEP))
                                    castInstWorkList.add(castStorage);
                                break;
                            }
                        case kIROp_Call:
                            {
                                // call(f, castStorageToLogical(x)) ==> call(f', x)
                                //
                                // If we see a call that takes a logical typed pointer, we will
                                // specialize the callee to take a storage typed pointer instead,
                                // and push the cast to inside the callee.
                                // We will process calls after other gep insts, so for now just add
                                // it into a separate worklist.
                                callWorkListSet.add((IRCall*)user);
                                break;
                            }
                        case kIROp_Load:
                        case kIROp_StructuredBufferLoad:
                        case kIROp_RWStructuredBufferLoad:
                        case kIROp_StructuredBufferLoadStatus:
                        case kIROp_RWStructuredBufferLoadStatus:
                        case kIROp_StructuredBufferConsume:
                            {
                                // If we see a load(CastStorageToLogical(storageAddr)),
                                // then based on what `storageAddr` is, we will push down
                                // the cast differently.
                                // - If `storageAddr` is already a tempVar that we introduced to
                                //   hold the value of a buffer resource load, we can simply
                                //   convert this into `CastStorageToLogicalDeref(storageAddr)`.
                                // - Otherwise, if `storageAddr` is a buffer location, we will
                                //   create a temp var to hold the result of the memory load,
                                //   Then we create a `CastStorageToLogicalDeref(tempVar)`
                                //   structure and use it to replace `user`.
                                // Note that it is important to introduce a temp var and preserve
                                // the buffer load operation, so we are not changing the memory
                                // semantics of the original program.
                                if (!isUseBaseAddrOperand(use, user))
                                    break;
                                // If loaded value is itself a pointer or buffer,
                                // stop pushing the cast along the resulting address.
                                // we will handle loads from the pointer separately.
                                if (as<IRPointerLikeType>(user->getDataType()) ||
                                    as<IRPtrTypeBase>(user->getDataType()) ||
                                    as<IRHLSLStructuredBufferTypeBase>(user->getDataType()))
                                    break;
                                // Don't push the cast beyond the load if we are already
                                // a simple type.
                                if (!isCompositeType(user->getDataType()))
                                    break;
                                // A load from an immutable location can be deferred without a
                                // copy, because no write can happen between the load and a
                                // later use. Such a location is a temp var that this pass made,
                                // or a location that a callee can borrow, such as a
                                // `ConstantBuffer`. A callee that takes the loaded value by
                                // value then gets the address of the buffer in place of the
                                // address of a local copy.
                                IRInst* immutableAddr = nullptr;
                                if (as<IRLoad>(user) &&
                                    leafTypeLoweringPolicy->canForwardBorrowableAddressToCallee() &&
                                    isBorrowableImmutableAddress(ptrVal))
                                    immutableAddr = ptrVal;
                                TypeLoweringConfig newLoweringConfig = config;
                                builder.setInsertBefore(user);
                                if (!immutableAddr)
                                {
                                    // If the load is not from an immutable location, we
                                    // must preserve the load and keep the result in a local
                                    // var.
                                    auto elementStorageType = tryGetPointedToOrBufferElementType(
                                        &builder,
                                        ptrVal->getDataType());

                                    if (!leafTypeLoweringPolicy->canUseStorageTypeInLocalVar())
                                    {
                                        // Unfortunately, SPIRV disallow a physical type (type with
                                        // explicit layout) to be used to declare a local variable.
                                        // Therefore for SPIRV target only, we want to create a
                                        // clone of the storage type such that it doesn't have SPIRV
                                        // "explicit layout" decorations, but is otherwise the same
                                        // as the lowered storage type. We will declare a temporary
                                        // variable of this "logical storage" type to hold the
                                        // loaded value in Function address space.
                                        newLoweringConfig =
                                            TypeLoweringConfig::getLogicalTypeLoweringConfig(
                                                config);
                                        auto logicalStorageTypeInfo = getLoweredTypeInfo(
                                            user->getDataType(),
                                            newLoweringConfig);

                                        // Try emit an inst that represent the address the load inst
                                        // is loading from.
                                        auto srcPtr = getSourceAddrFromLoadInstWithNewBase(
                                            builder,
                                            user,
                                            ptrVal);

                                        // If there isn't a way to get a pointer to the source data
                                        // from the load inst, there isn't anything we can do other
                                        // than translate the loaded value to logical type now.
                                        if (!srcPtr)
                                            break;
                                        immutableAddr =
                                            builder.emitVar(logicalStorageTypeInfo.loweredType);

                                        // `newLoad` currently has storage type, but `immutableAddr`
                                        // has the "logical storage" type, so we need to convert the
                                        // loaded value into the "logical storage" type using a
                                        // `CopyLogical` inst, before storing it into
                                        // `immutableAddr`.
                                        if (logicalStorageTypeInfo.loweredType !=
                                            elementStorageType)
                                        {
                                            builder.emitCopyLogical(immutableAddr, srcPtr, user);
                                        }
                                        else
                                        {
                                            builder.emitStore(
                                                immutableAddr,
                                                builder.emitLoad(srcPtr));
                                        }
                                    }
                                    else
                                    {
                                        // The normal case is easy, we simply need to declare a
                                        // local var directly using the lowered storage type, and
                                        // write `newLoad` into it.
                                        immutableAddr = builder.emitVar(elementStorageType);
                                        builder.addDecoration(
                                            immutableAddr,
                                            kIROp_TempCallArgImmutableVarDecoration);

                                        // Emit `load_op(ptrVal, ...)`, where first operand is
                                        // replaced from `castInst` to `ptrVal`, while the opcode
                                        // and remaining operands remains the same as `user`.
                                        IRCloneEnv cloneEnv;
                                        cloneEnv.mapOldValToNew[castInst] = ptrVal;
                                        auto newLoad = cloneInst(&cloneEnv, &builder, user);
                                        newLoad->setFullType(elementStorageType);

                                        builder.emitStore(immutableAddr, newLoad);
                                    }
                                }
                                auto newCast = builder.emitCastStorageToLogicalDeref(
                                    user->getFullType(),
                                    immutableAddr,
                                    emitTypeLoweringConfigToIR(builder, newLoweringConfig));
                                user->replaceUsesWith(newCast);
                                user->removeAndDeallocate();
                                if (auto newCastStorage = as<IRCastStorageToLogicalBase>(newCast))
                                    castInstWorkList.add(newCastStorage);
                                break;
                            }
                        case kIROp_FieldExtract:
                        case kIROp_GetElement:
                            {
                                if (!isUseBaseAddrOperand(use, user))
                                    break;
                                // elementExtract(castStorageToLogicalDeref(addr), key)
                                // ==> load(gep(castStorageToLogical(addr), key)
                                builder.setInsertBefore(user);
                                auto castAddr = builder.emitCastStorageToLogical(
                                    builder.getPtrType(castInst->getDataType()),
                                    ptrVal,
                                    castInst->getLayoutConfig());
                                IRInst* gep = nullptr;
                                if (user->getOp() == kIROp_GetElement)
                                    gep = builder.emitElementAddress(castAddr, user->getOperand(1));
                                else
                                    gep = builder.emitFieldAddress(castAddr, user->getOperand(1));
                                auto load = builder.emitLoad(gep);
                                user->replaceUsesWith(load);
                                user->removeAndDeallocate();
                                if (auto castStorage = as<IRCastStorageToLogical>(castAddr))
                                    castInstWorkList.add(castStorage);
                                break;
                            }
                        case kIROp_Store:
                            {
                                // If we see `store(tempVar, castStorageToLogicalDeref(addr))`,
                                // replace `tempVar` with `castStorageToLogical(addr)` and remove
                                // the store. `tempVar` is write-once, so the store is its only
                                // write. If we kept the store, it would become a store to `addr`,
                                // which can be a `ConstantBuffer` that the target cannot write.
                                if (castInst->getOp() != kIROp_CastStorageToLogicalDeref)
                                    break;
                                auto store = as<IRStore>(user);
                                if (store->getVal() != castInst)
                                    break;
                                auto dest = store->getPtr();
                                if (!dest->findDecorationImpl(
                                        kIROp_TempCallArgImmutableVarDecoration))
                                    break;
                                builder.setInsertBefore(user);
                                auto castAddr = builder.emitCastStorageToLogical(
                                    builder.getPtrType(castInst->getDataType()),
                                    ptrVal,
                                    castInst->getLayoutConfig());
                                store->removeAndDeallocate();
                                dest->replaceUsesWith(castAddr);
                                dest->removeAndDeallocate();
                                if (auto castStorage = as<IRCastStorageToLogical>(castAddr))
                                    castInstWorkList.add(castStorage);
                                break;
                            }
                        }
                    });
            }

            // Now that we have processed all GEP instructions, we can now proceed to
            // process all calls. This is done by making a clone of the callee, and change
            // the parameter type from logical type to storage type, and insert a
            // castStorageToLogical on the parameter. Then we go back to the beginning and make sure
            // we process those newly created castStorageToLogical insts.
            List<IRCastStorageToLogicalBase*> newCasts;
            List<IRCall*> callWorkList;
            for (auto call : callWorkListSet)
                callWorkList.add(call);
            for (Index c = 0; c < callWorkList.getCount(); c++)
            {
                auto call = callWorkList[c];
                auto calleeFunc = cast<IRFunc>(call->getCallee());
                // We compute the func type for the specialized func based on the arguments
                // provided, and check the specialization cache to reuse existing specialization
                // when possible.
                List<IRType*> oldParamTypes;
                for (auto paramType : calleeFunc->getDataType()->getParamTypes())
                    oldParamTypes.add(paramType);

                SLANG_ASSERT(oldParamTypes.getCount() == (Index)call->getArgCount());

                ShortList<IRType*> paramTypes;
                ShortList<IRInst*> newArgs;
                for (UInt i = 0; i < call->getArgCount(); i++)
                {
                    auto arg = call->getArg(i);
                    if (auto castArg = as<IRCastStorageToLogical>(arg))
                    {
                        auto oldParamPtrType = oldParamTypes[i];
                        auto storageValueType = tryGetPointedToOrBufferElementType(
                            &builder,
                            castArg->getOperand(0)->getDataType());
                        auto storagePtrType =
                            getLoweredPtrLikeType(oldParamPtrType, storageValueType);
                        paramTypes.add(storagePtrType);
                        newArgs.add(castArg->getOperand(0));
                    }
                    else if (auto castArgDeref = as<IRCastStorageToLogicalDeref>(arg))
                    {
                        auto storageValueType = tryGetPointedToOrBufferElementType(
                            &builder,
                            castArgDeref->getOperand(0)->getDataType());
                        auto storagePtrType =
                            builder.getBorrowInParamType(storageValueType, AddressSpace::Generic);
                        paramTypes.add(storagePtrType);
                        newArgs.add(castArgDeref->getOperand(0));
                    }
                    else
                    {
                        paramTypes.add(arg->getDataType());
                        newArgs.add(arg);
                    }
                }

                auto specializedFuncType = builder.getFuncType(
                    (UInt)paramTypes.getCount(),
                    paramTypes.getArrayView().getBuffer(),
                    call->getDataType());
                auto key = SpecializationKey{calleeFunc, specializedFuncType};
                IRFunc* specializedFunc = nullptr;
                if (!specializedFuncs.tryGetValue(key, specializedFunc))
                {
                    specializedFunc = createSpecializedFuncThatUseStorageType(
                        call,
                        specializedFuncType,
                        newCasts);
                    specializedFuncs[key] = specializedFunc;
                }
                builder.setInsertBefore(call);
                auto newCall = builder.emitCallInst(
                    call->getFullType(),
                    specializedFunc,
                    newArgs.getArrayView().arrayView);
                call->replaceUsesWith(newCall);
                call->removeAndDeallocate();
            }

            // Remove any casts that have no more uses.
            for (auto cast : castInstWorkList)
            {
                if (!cast->hasUses())
                    cast->removeAndDeallocate();
            }

            // Continue to process new casts added during function specialization.
            castInstWorkList.swapWith(newCasts);
        }
    }

    IRFunc* createSpecializedFuncThatUseStorageType(
        IRCall* call,
        IRFuncType* specializedFuncType,
        List<IRCastStorageToLogicalBase*>& outNewCasts)
    {
        // Specializing the callee at a call site is where a mixed TypeLoweringConfig chain
        // is born: the cloned callee's body was already rewritten against the config of its
        // (pointer) parameters, while the storage-typed argument comes from the config of
        // the buffer it was taken from. Any re-emission of addressing inside the clone must
        // therefore pre-check that the storage struct defines the field key it names — the
        // canonical definition of the mixed-config shape is on
        // `canResolveFieldAddressAgainstStorageBase`, and its call sites in
        // `deferStorageToLogicalCasts` do the check — instead of emitting against the
        // foreign key.
        IRBuilder builder(call);
        builder.setInsertBefore(call->getCallee());

        // Create a clone of the callee.
        IRCloneEnv cloneEnv;
        auto clonedFunc = as<IRFunc>(cloneInst(&cloneEnv, &builder, call->getCallee()));
        List<IRUse*> uses;

        // If our cloned function has uses already, that means it may be calling
        // itself (is recursive). There are also other potential causes, such as
        // decorations, but this condition is basically only here to skip
        // unnecessary extra work on the vast majority of non-recursive cases.
        // Running the code inside is harmless but useless when the function is
        // not calling itself.
        //
        // In this context, it is actually more correct for the recursive calls
        // in a cloned function to call the original function instead of the new
        // clone. First, the cloned function has a different type signature, but
        // the `cloneInst` retains the old arguments for recursive calls, which
        // already can cause type mismatches in the IR.
        //
        // Second, the CastStorageToLogical insts in the arguments of the
        // cloned call get recorded in outNewCasts, causing the function call to
        // the clone to get handled as if it had not been specialized in
        // `deferStorageToLogicalCasts`. As the cloned function won't be
        // recorded in `specializedFuncs` yet, it leads to
        // `createSpecializedFuncThatUseStorageType` being called again for the
        // clone. This sets up an infinite loop of cloning and specializing.
        //
        // By swapping the callees from the cloned function to the original
        // function, we can fix both issues: we won't get type signature issues
        // and the function is found in `specializedFuncs` during the next
        // iteration in `deferStorageToLogicalCasts`.
        if (clonedFunc->hasUses())
        {
            // Replace all self-calls with the original function.
            cloneEnv.mapOldValToNew.remove(clonedFunc);
            cloneEnv.mapOldValToNew.add(clonedFunc, call->getCallee());
            traverseUsers<IRCall>(
                clonedFunc,
                [&](IRCall* user)
                {
                    // Ensure that the use is specifically as the callee.
                    if (user->getCallee() == clonedFunc)
                    {
                        builder.setInsertBefore(user);
                        auto newCall = cloneInst(&cloneEnv, &builder, user);
                        user->replaceUsesWith(newCall);
                        user->removeAndDeallocate();
                    }
                });
        }

        // If a parameter is being translated to storage type,
        // insert a cast to convert it to logical type.
        auto params = collectParams(clonedFunc);
        for (UInt i = 0; i < (UInt)params.getCount(); i++)
        {
            auto param = params[i];
            SLANG_RELEASE_ASSERT(i < call->getArgCount());
            auto arg = call->getArg(i);
            auto cast = as<IRCastStorageToLogicalBase>(arg);
            if (!cast)
                continue;
            auto logicalParamType = param->getFullType();
            auto storageType = specializedFuncType->getParamType(i);
            param->setFullType((IRType*)storageType);
            setInsertAfterOrdinaryInst(&builder, param);

            // Store uses of param before creating a cast inst that uses it.
            uses.clear();
            for (auto use = param->firstUse; use; use = use->nextUse)
                uses.add(use);
            IRInst* castedParam = nullptr;
            if (arg->getOp() == kIROp_CastStorageToLogical)
            {
                castedParam = builder.emitCastStorageToLogical(
                    logicalParamType,
                    param,
                    cast->getLayoutConfig());
            }
            else
            {
                castedParam = builder.emitCastStorageToLogicalDeref(
                    logicalParamType,
                    param,
                    cast->getLayoutConfig());
            }

            // Replace all previous uses of param to use castedParam instead.
            for (auto use : uses)
                builder.replaceOperand(use, castedParam);
        }
        clonedFunc->setFullType(specializedFuncType);
        // Keep track of the specialized functions. This is used to remove
        // clashing linkage decorations if we need to retain the original too.
        specializedFuncsByOriginal[(IRFunc*)call->getCallee()].add(clonedFunc);

        // Add all `CastStorageToLogical` insts in the cloned func to the worklist
        // for further processing.
        for (auto block : clonedFunc->getBlocks())
        {
            for (auto child : block->getChildren())
            {
                if (auto castStorage = as<IRCastStorageToLogicalBase>(child))
                    outNewCasts.add(castStorage);
            }
        }
        return clonedFunc;
    }

    void processModule(IRModule* module)
    {
        IRBuilder builder(module);

        // Fix the pointer types of `RWStructuredBufferGetElementPtr` and
        // `FieldAddress` to be layout-aware.
        fixBufferAccessPointerTypes(module->getModuleInst());

        struct BufferTypeInfo
        {
            IRType* bufferType;
            IRType* elementType;
            TypeLoweringConfig config;
            IRType* loweredBufferType = nullptr;
        };
        List<BufferTypeInfo> bufferTypeInsts;
        for (auto globalInst : module->getGlobalInsts())
        {
            IRType* elementType = nullptr;

            if (auto ptrType = as<IRPtrTypeBase>(globalInst))
            {
                switch (ptrType->getAddressSpace())
                {
                case AddressSpace::UserPointer:
                case AddressSpace::Input:
                case AddressSpace::Output:
                    elementType = ptrType->getValueType();
                    break;
                }
            }
            else if (auto constBuffer = as<IRUniformParameterGroupType>(globalInst))
                elementType = constBuffer->getElementType();
            else if (auto storageBuffer = as<IRGLSLShaderStorageBufferType>(globalInst))
                elementType = storageBuffer->getElementType();

            if (as<IRTextureBufferType>(globalInst))
                continue;

            auto structBuffer = as<IRHLSLStructuredBufferTypeBase>(globalInst);
            if (!structBuffer && !elementType)
                continue;

            auto bufferType = cast<IRType>(globalInst);
            auto config = getTypeLoweringConfigForBuffer(target, bufferType);
            if (structBuffer)
            {
                elementType = structBuffer->getElementType();

                // Create size and alignment decoration for potential use
                // in `StructuredBufferGetDimensions`, even if no fields need lowering.
                IRSizeAndAlignment sizeAlignment;
                getSizeAndAlignment(
                    target->getTargetReq(),
                    config.getLayoutRule(),
                    elementType,
                    &sizeAlignment);
                SLANG_UNUSED(sizeAlignment);
            }

            if (!leafTypeLoweringPolicy->needsElementLowering(elementType, config))
                continue;
            bufferTypeInsts.add(BufferTypeInfo{bufferType, elementType, config});
        }

        List<IRCastStorageToLogicalBase*> castInstWorkList;

        for (auto& bufferTypeInfo : bufferTypeInsts)
        {
            auto bufferType = bufferTypeInfo.bufferType;
            auto elementType = bufferTypeInfo.elementType;

            // Types already decorated with [PhysicalType] were processed
            // by an earlier invocation of this pass. Most policies skip
            // them to avoid double-lowering. Policies that need to
            // further process already-decorated types override
            // shouldSkipPhysicalTypes() to false — see the policy's
            // override for which predecessors it re-processes.
            //
            if (elementType->findDecoration<IRPhysicalTypeDecoration>() &&
                leafTypeLoweringPolicy->shouldSkipPhysicalTypes())
                continue;

            auto config = bufferTypeInfo.config;
            auto loweredBufferElementTypeInfo = getLoweredTypeInfo(elementType, config);

            // If the lowered type is the same as original type, no change is required.
            if (loweredBufferElementTypeInfo.loweredType ==
                loweredBufferElementTypeInfo.originalType)
                continue;

            builder.setInsertBefore(bufferType);

            ShortList<IRInst*> typeOperands;
            for (UInt i = 0; i < bufferType->getOperandCount(); i++)
                typeOperands.add(bufferType->getOperand(i));
            typeOperands[0] = loweredBufferElementTypeInfo.loweredType;
            auto loweredBufferType = builder.getType(
                bufferType->getOp(),
                (UInt)typeOperands.getCount(),
                typeOperands.getArrayView().getBuffer());

            // Replace all global buffer declarations to use the storage type instead,
            // and insert initial `castStorageToLogical` instructions to convert the
            // storage-typed pointer to logical-typed pointer.

            traverseUses(
                bufferType,
                [&](IRUse* use)
                {
                    auto user = use->getUser();
                    if (use != &user->typeUse)
                        return;
                    // We don't want to insert cast instructions for uses of
                    // intermediate address instruction that are themselves
                    // derived from some other base address. We will let
                    // the later part of the pass to systematically propagate
                    // the cast through them.
                    if (isAddressInst(user))
                        return;
                    auto ptrVal = use->getUser();
                    setInsertAfterOrdinaryInst(&builder, ptrVal);
                    builder.replaceOperand(use, loweredBufferType);
                    auto logicalBufferType = getLoweredPtrLikeType(bufferType, elementType);
                    auto castStorageToLogical = builder.emitCastStorageToLogical(
                        logicalBufferType,
                        ptrVal,
                        emitTypeLoweringConfigToIR(builder, config));
                    traverseUses(
                        ptrVal,
                        [&](IRUse* ptrUse)
                        {
                            if (ptrUse->getUser() != castStorageToLogical)
                                builder.replaceOperand(ptrUse, castStorageToLogical);
                        });
                    if (auto castStorage = as<IRCastStorageToLogical>(castStorageToLogical))
                        castInstWorkList.add(castStorage);
                });
            bufferTypeInfo.loweredBufferType = loweredBufferType;
        }

        // Push down `CastStorageToLogical` insts we inserted above to latest possible locations,
        // specializing all function calls along the way, until we truly need the the logical value.
        // This means that `FieldAddr(CastStorageToLogical(buffer), field0))` is translated to
        // `CastStorageToLogical(FieldAddr(buffer, field0))`. This way we can be sure that we are
        // doing minimal packing/unpacking.
        deferStorageToLogicalCasts(module, _Move(castInstWorkList));

        // Now translate the `CastStorageToLogical` into actual packing/unpacking code.
        materializeStorageToLogicalCasts(module->getModuleInst());

        // Replace all remaining uses of bufferType to loweredBufferType, these uses are
        // non-operational and should be directly replaceable, such as uses in `IRFuncType`.
        for (auto bufferTypeInst : bufferTypeInsts)
        {
            if (!bufferTypeInst.loweredBufferType)
                continue;
            bufferTypeInst.bufferType->replaceUsesWith(bufferTypeInst.loweredBufferType);
            bufferTypeInst.bufferType->removeAndDeallocate();
        }

        // Remove linkage decorations from specialized functions if they don't
        // cleanly replace the original.
        for (auto& [original, specializations] : specializedFuncsByOriginal)
        {
            if (original->hasUses() || specializations.getCount() > 1)
            {
                for (auto specialization : specializations)
                    removeLinkageDecorations(specialization);
            }
            else
            {
                // Remove original, because the specialized function replaced
                // it. If we don't remove it, the linkage decorations clash.
                original->removeAndDeallocate();
            }
        }
    }

    void copyLogical(IRBuilder& builder, IRInst* dest, IRInst* src)
    {
        auto destValType = tryGetPointedToType(&builder, dest->getDataType());
        auto srcValType = tryGetPointedToType(&builder, src->getDataType());
        if (isTypeEqual(destValType, srcValType))
        {
            builder.emitStore(dest, builder.emitLoad(src));
        }
        else
        {
            builder.emitCopyLogical(dest, src, nullptr);
        }
    }

    void materializeStorageToLogicalCastsImpl(IRCastStorageToLogicalBase* castInst)
    {
        IRBuilder builder(castInst);
        if (!castInst->hasUses())
        {
            castInst->removeAndDeallocate();
            return;
        }
        if (castInst->getOp() == kIROp_CastStorageToLogicalDeref)
        {
            // Convert CastStorageToLogicalDeref to load(CastStorageToLogical) to reuse
            // the same materialization logic for CastStorageToLogical.
            //
            builder.setInsertBefore(castInst);
            auto ptrType = builder.getPtrType(castInst->getDataType());
            auto castPtr = builder.emitCastStorageToLogical(
                (IRType*)ptrType,
                castInst->getVal(),
                castInst->getLayoutConfig());
            auto load = builder.emitLoad(castPtr);
            castInst->replaceUsesWith(load);
            castInst->removeAndDeallocate();
            if (auto castStorage = as<IRCastStorageToLogical>(castPtr))
                materializeStorageToLogicalCastsImpl(castStorage);
            return;
        }

        // Translate the values to use new lowered buffer type instead.

        auto ptrVal = castInst->getOperand(0);
        auto oldPtrType = castInst->getFullType();
        auto originalElementType = oldPtrType->getOperand(0);
        auto config = getTypeLoweringConfigFromInst(castInst->getLayoutConfig());

        LoweredElementTypeInfo loweredElementTypeInfo = {};
        if (auto getElementPtr = as<IRGetElementPtr>(ptrVal))
        {
            if (auto arrayType = as<IRArrayTypeBase>(tryGetPointedToOrBufferElementType(
                    &builder,
                    getElementPtr->getBase()->getDataType())))
            {
                // For WGSL, an array of scalar or vector type will always be converted to
                // an array of 16-byte aligned vector type. In this case, we will run into a
                // GetElementPtr where the result type is different from the element type of
                // the base array.
                // We should setup loweredElementTypeInfo so the remaining logic can handle
                // this case and insert proper packing/unpacking logic around it.
                if (arrayType->getElementType() != originalElementType &&
                    isScalarOrVectorType(originalElementType))
                {
                    loweredElementTypeInfo.loweredType = arrayType->getElementType();
                    loweredElementTypeInfo.originalType = (IRType*)originalElementType;
                    loweredElementTypeInfo.convertLoweredToOriginal = getConversionMethod(
                        loweredElementTypeInfo.originalType,
                        loweredElementTypeInfo.loweredType);
                    loweredElementTypeInfo.convertOriginalToLowered = getConversionMethod(
                        loweredElementTypeInfo.loweredType,
                        loweredElementTypeInfo.originalType);
                }
            }
        }

        // For general cases we simply check if the element type needs lowering.
        // If so we will insert packing/unpacking logic if necessary.
        //
        if (!loweredElementTypeInfo.loweredType)
        {
            loweredElementTypeInfo = getLoweredTypeInfo((IRType*)originalElementType, config);
        }

        if (loweredElementTypeInfo.loweredType == loweredElementTypeInfo.originalType)
        {
            castInst->replaceUsesWith(ptrVal);
            castInst->removeAndDeallocate();
            return;
        }

        traverseUses(
            castInst,
            [&](IRUse* use)
            {
                auto user = use->getUser();
                if (as<IRDecoration>(user))
                    return;
                switch (user->getOp())
                {
                case kIROp_Load:
                case kIROp_StructuredBufferLoad:
                case kIROp_StructuredBufferLoadStatus:
                case kIROp_RWStructuredBufferLoad:
                case kIROp_RWStructuredBufferLoadStatus:
                case kIROp_StructuredBufferConsume:
                    {
                        if (castInst != user->getOperand(0))
                            break;
                        builder.setInsertBefore(user);
                        auto addr = getBufferAddr(builder, user, ptrVal);
                        if (!addr)
                        {
                            IRCloneEnv cloneEnv = {};
                            builder.setInsertBefore(user);
                            auto newLoad = cloneInst(&cloneEnv, &builder, user);
                            newLoad->setFullType(loweredElementTypeInfo.loweredType);
                            addr = builder.emitVar(loweredElementTypeInfo.loweredType);
                            builder.emitStore(addr, newLoad);
                        }
                        if (auto alignedAttr = user->findAttr<IRAlignedAttr>())
                        {
                            builder.addAlignedAddressDecoration(addr, alignedAttr->getAlignment());
                        }
                        auto unpackedVal = loweredElementTypeInfo.convertLoweredToOriginal.apply(
                            builder,
                            loweredElementTypeInfo.originalType,
                            addr);
                        user->replaceUsesWith(unpackedVal);
                        user->removeAndDeallocate();
                        return;
                    }
                case kIROp_Store:
                case kIROp_RWStructuredBufferStore:
                case kIROp_StructuredBufferAppend:
                    {
                        // Use must be the dest operand of the store inst.
                        if (use != user->getOperands() + 0)
                            break;
                        IRCloneEnv cloneEnv = {};
                        builder.setInsertBefore(user);
                        auto originalVal = getStoreVal(user);
                        if (auto sbAppend = as<IRStructuredBufferAppend>(user))
                        {
                            builder.setInsertBefore(sbAppend);
                            IRInst* addr = nullptr;
                            if (originalVal->getOp() == kIROp_CastStorageToLogicalDeref)
                            {
                                addr = originalVal->getOperand(0);

                                // `addr` should point to the same type as the lowered structure
                                // buffer element type. There is only one case when this is not
                                // true, that is when we are lowering for SPIRV, and `addr` may
                                // point to a "logical storage type" that is created to work around
                                // SPIRV restriction that physical types cannot be used to declare
                                // local variables. However when we generate SPIRV, we should have
                                // already lowered all Append/Consume structured buffer operations
                                // to standard Load/Store operations, so we should not hit this case
                                // here. Instead they will be handled by the "else" branch of the
                                // "if (sbAppend)" statement down below.
                                SLANG_ASSERT(isTypeEqual(
                                    tryGetPointedToType(&builder, addr->getDataType()),
                                    loweredElementTypeInfo.loweredType));
                            }
                            else
                            {
                                addr = builder.emitVar(loweredElementTypeInfo.loweredType);
                                loweredElementTypeInfo.convertOriginalToLowered
                                    .applyDestinationDriven(builder, addr, originalVal);
                            }
                            auto packedVal = builder.emitLoad(addr);
                            sbAppend->setOperand(1, packedVal);
                        }
                        else
                        {
                            IRInst* addr = getBufferAddr(builder, user, ptrVal);
                            if (auto alignedAttr = user->findAttr<IRAlignedAttr>())
                            {
                                builder.addAlignedAddressDecoration(
                                    addr,
                                    alignedAttr->getAlignment());
                            }
                            if (originalVal->getOp() == kIROp_CastStorageToLogicalDeref)
                            {
                                auto valAddr = originalVal->getOperand(0);

                                // In case `originalVal->getOperand(0)` is a tmp var of logical
                                // storage type (created for SPIRV conformance), we need to use a
                                // logical copy instead of a plain store to convert it to the actual
                                // storage type.
                                copyLogical(builder, addr, valAddr);
                            }
                            else
                            {
                                loweredElementTypeInfo.convertOriginalToLowered
                                    .applyDestinationDriven(builder, addr, originalVal);
                            }
                            user->removeAndDeallocate();
                        }
                        return;
                    }
                default:
                    break;
                }
                // If the pointer is used in any other way that we don't recognize,
                // preserve it as is without translation.
                builder.setInsertBefore(user);
                builder.replaceOperand(use, ptrVal);
            });

        if (!castInst->hasUses())
            castInst->removeAndDeallocate();
    }

    void collectInstsOfType(List<IRCastStorageToLogicalBase*>& insts, IRInst* root, IROp op)
    {
        if (root->getOp() == op)
        {
            insts.add((IRCastStorageToLogicalBase*)root);
            return;
        }
        for (auto child : root->getChildren())
        {
            collectInstsOfType(insts, child, op);
        }
    }

    void materializeStorageToLogicalCasts(IRInst* root)
    {
        // We will process all CastStorageToLogical insts first, before
        // processing all CastStorageToLogicalDeref.
        // This is because when we materialize a
        // `store(CastStorageToLogical(addr), CastStorageToLogicalDeref(src))`,
        // we can just fold out CastStorageToLogicalDeref and emit
        // `store(addr, load(src))` instead.
        // If we materialized `CastStorageToLogicalDeref` first we will
        // miss this opportunity and generate more bloated code.
        //
        List<IRCastStorageToLogicalBase*> castInsts;
        collectInstsOfType(castInsts, root, kIROp_CastStorageToLogical);
        for (auto inst : castInsts)
            materializeStorageToLogicalCastsImpl(inst);

        castInsts.clear();
        collectInstsOfType(castInsts, root, kIROp_CastStorageToLogicalDeref);
        for (auto inst : castInsts)
            materializeStorageToLogicalCastsImpl(inst);
    }

    IRPtrType* getPointerTypeWithBufferLayout(
        IRBuilder& builder,
        IRType* bufferType,
        IRType* elementType)
    {
        TypeLoweringConfig loweringConfig = getTypeLoweringConfigForBuffer(target, bufferType);
        IRType* layoutType = getTypeLayoutTypeForBuffer(target, builder, bufferType);
        return builder.getPtrType(
            elementType,
            AccessQualifier::ReadWrite,
            loweringConfig.addressSpace,
            layoutType);
    }

    IRPtrType* copyBufferLayoutToPointer(
        IRBuilder& builder,
        IRType* bufferType,
        IRPtrTypeBase* pointerType)
    {
        IRType* layoutType = getTypeLayoutTypeForBuffer(target, builder, bufferType);

        AccessQualifier access = pointerType->getAccessQualifier();
        AddressSpace addressSpace = pointerType->getAddressSpace();

        return builder.getPtrType(pointerType->getValueType(), access, addressSpace, layoutType);
    }

    void fixBufferAccessPointerTypes(IRInst* root)
    {
        IRBuilder builder(root);
        OrderedHashSet<IRInst*> workList;
        workList.add(root);

        while (workList.getCount() != 0)
        {
            IRInst* inst = workList.getLast();

            workList.removeLast();

            if (IRPtrTypeBase* ptrType = as<IRPtrTypeBase>(inst->getDataType()))
            {
                if (auto sgep = as<IRRWStructuredBufferGetElementPtr>(inst))
                {
                    auto bufferType = sgep->getBase()->getDataType();
                    ptrType = copyBufferLayoutToPointer(builder, bufferType, ptrType);
                    builder.setDataType(inst, ptrType);
                }
                else if (auto fa = as<IRFieldAddress>(inst))
                {
                    auto bufferType = fa->getBase()->getDataType();
                    ptrType = copyBufferLayoutToPointer(builder, bufferType, ptrType);
                    builder.setDataType(inst, ptrType);
                }
                else if (auto gep = as<IRGetElementPtr>(inst))
                {
                    auto bufferType = gep->getBase()->getDataType();
                    ptrType = copyBufferLayoutToPointer(builder, bufferType, ptrType);
                    builder.setDataType(inst, ptrType);
                }
            }

            for (auto child = inst->getLastChild(); child; child = child->getPrevInst())
            {
                workList.add(child);
            }
        }
    }

    /// Return `value` converted to `type`, or `value` itself if it already has that type.
    static IRInst* castIfNeeded(IRBuilder& builder, IRType* type, IRInst* value)
    {
        if (value->getDataType() == type)
            return value;
        return builder.emitCast(type, value);
    }

    /// Return `vector` with its elements converted to `elementType`, element by element.
    ///
    /// Storage rows of a matrix can have a different element type than the logical rows: a
    /// `bool2x3` is stored as rows of `int` on direct SPIR-V, because bool vectors are not valid in
    /// buffers. A row loaded from storage then converts from `vector<int,3>` to `vector<bool,3>`,
    /// and a row stored to it converts the other way.
    static IRInst* castVectorToElementType(IRBuilder& builder, IRType* elementType, IRInst* vector)
    {
        auto vectorType = as<IRVectorType>(vector->getDataType());
        SLANG_ASSERT(vectorType);
        if (vectorType->getElementType() == elementType)
            return vector;
        auto elementCount = getIntVal(vectorType->getElementCount());
        List<IRInst*> elements;
        for (IRIntegerValue i = 0; i < elementCount; i++)
            elements.add(castIfNeeded(builder, elementType, builder.emitElementExtract(vector, i)));
        return builder.emitMakeVector(builder.getVectorType(elementType, elementCount), elements);
    }

    // Lower all getElementPtr insts of a lowered matrix out of existance.
    void lowerMatrixAddresses(IRModule* module, MatrixAddrWorkItem workItem)
    {
        IRBuilder builder(module);
        auto majorAddr = workItem.matrixAddrInst;
        auto majorGEP = as<IRGetElementPtr>(majorAddr);
        SLANG_ASSERT(majorGEP);
        auto baseCast = as<IRCastStorageToLogical>(majorGEP->getBase());
        SLANG_ASSERT(baseCast);
        auto storageBase = baseCast->getOperand(0);
        auto loweredMatrixType = tryGetPointedToType(&builder, storageBase->getFullType());
        auto matrixTypeInfo =
            getTypeLoweringMap(workItem.config).mapLoweredTypeToInfo.tryGetValue(loweredMatrixType);
        SLANG_ASSERT(matrixTypeInfo);
        if (matrixTypeInfo->loweredType == matrixTypeInfo->originalType)
            return;
        auto matrixType = as<IRMatrixType>(matrixTypeInfo->originalType);
        auto colCount = getIntVal(matrixType->getColumnCount());
        // On Metal, matrices in device buffers are stored as arrays of *packed*
        // vectors rather than ordinary vectors, so whole-row loads/stores need
        // a conversion between the row vector and its packed-vector storage.
        IRMetalPackedVectorType* minorPackedType = nullptr;
        // The element type of the storage rows. It differs from the matrix element type for
        // `bool`, which is stored as `int` on direct SPIR-V.
        auto logicalElementType = matrixType->getElementType();
        auto storageElementType = logicalElementType;
        if (auto innerArrayType = as<IRArrayTypeBase>(matrixTypeInfo->loweredInnerArrayType))
        {
            minorPackedType = as<IRMetalPackedVectorType>(innerArrayType->getElementType());
            if (auto storageRowType = as<IRVectorType>(innerArrayType->getElementType()))
                storageElementType = storageRowType->getElementType();
        }
        traverseUses(
            majorAddr,
            [&](IRUse* use)
            {
                auto user = use->getUser();
                builder.setInsertBefore(user);
                switch (user->getOp())
                {
                case kIROp_Load:
                    {
                        IRInst* resultInst = nullptr;
                        auto dataPtr = builder.emitFieldAddress(
                            getLoweredPtrLikeType(
                                majorAddr->getDataType(),
                                matrixTypeInfo->loweredInnerArrayType),
                            storageBase,
                            matrixTypeInfo->loweredInnerStructKey);
                        // The wrapper field address synthesized here carries the user
                        // matrix access's location, so a diagnostic raised against this
                        // chain (for example after the callee is cloned for a call site
                        // under a different config) still points at user code.
                        dataPtr->sourceLoc = majorAddr->sourceLoc;
                        if (getIntVal(matrixType->getLayout()) == SLANG_MATRIX_LAYOUT_COLUMN_MAJOR)
                        {
                            List<IRInst*> args;
                            for (IRIntegerValue i = 0; i < colCount; i++)
                            {
                                auto vector =
                                    builder.emitLoad(builder.emitElementAddress(dataPtr, i));
                                auto element =
                                    builder.emitElementExtract(vector, majorGEP->getIndex());
                                args.add(castIfNeeded(builder, logicalElementType, element));
                            }
                            resultInst = builder.emitMakeVector(
                                builder.getVectorType(
                                    matrixType->getElementType(),
                                    (IRIntegerValue)args.getCount()),
                                args);
                        }
                        else
                        {
                            auto element =
                                builder.emitElementAddress(dataPtr, majorGEP->getIndex());
                            resultInst = builder.emitLoad(element);
                            if (minorPackedType)
                            {
                                // Convert the loaded packed row to the logical
                                // row vector (MSL `float3(packed_float3)`).
                                auto vectorType = as<IRVectorType>(user->getDataType());
                                SLANG_ASSERT(vectorType);
                                resultInst = builder.emitMakeVector(vectorType, 1, &resultInst);
                            }
                            else
                            {
                                resultInst = castVectorToElementType(
                                    builder,
                                    logicalElementType,
                                    resultInst);
                            }
                        }
                        user->replaceUsesWith(resultInst);
                        user->removeAndDeallocate();
                    }
                    break;
                case kIROp_Store:
                    {
                        auto storeInst = cast<IRStore>(user);
                        if (storeInst->getOperand(0) != majorAddr)
                            break;
                        auto dataPtr = builder.emitFieldAddress(
                            getLoweredPtrLikeType(
                                majorAddr->getDataType(),
                                matrixTypeInfo->loweredInnerArrayType),
                            storageBase,
                            matrixTypeInfo->loweredInnerStructKey);
                        // The wrapper field address synthesized here carries the user
                        // matrix access's location, so a diagnostic raised against this
                        // chain (for example after the callee is cloned for a call site
                        // under a different config) still points at user code.
                        dataPtr->sourceLoc = majorAddr->sourceLoc;
                        if (getIntVal(matrixType->getLayout()) == SLANG_MATRIX_LAYOUT_COLUMN_MAJOR)
                        {
                            for (IRIntegerValue i = 0; i < colCount; i++)
                            {
                                auto vectorAddr = builder.emitElementAddress(dataPtr, i);
                                auto elementAddr =
                                    builder.emitElementAddress(vectorAddr, majorGEP->getIndex());
                                auto element = builder.emitElementExtract(storeInst->getVal(), i);
                                builder.emitStore(
                                    elementAddr,
                                    castIfNeeded(builder, storageElementType, element));
                            }
                            user->removeAndDeallocate();
                        }
                        else
                        {
                            auto rowAddr =
                                builder.emitElementAddress(dataPtr, majorGEP->getIndex());
                            IRInst* value = storeInst->getVal();
                            if (minorPackedType)
                            {
                                // Convert the logical row vector to its packed
                                // storage form (MSL `packed_float3(float3)`).
                                value = builder.emitMakeVector(minorPackedType, 1, &value);
                            }
                            else
                            {
                                value = castVectorToElementType(builder, storageElementType, value);
                            }
                            builder.emitStore(rowAddr, value);
                            user->removeAndDeallocate();
                        }
                        break;
                    }
                case kIROp_GetElementPtr:
                    {
                        auto gep2 = cast<IRGetElementPtr>(user);
                        auto rowIndex = majorGEP->getIndex();
                        auto colIndex = gep2->getIndex();
                        if (getIntVal(matrixType->getLayout()) == SLANG_MATRIX_LAYOUT_COLUMN_MAJOR)
                        {
                            Swap(rowIndex, colIndex);
                        }
                        auto dataPtr = builder.emitFieldAddress(
                            getLoweredPtrLikeType(
                                majorAddr->getDataType(),
                                matrixTypeInfo->loweredInnerArrayType),
                            storageBase,
                            matrixTypeInfo->loweredInnerStructKey);
                        // The wrapper field address synthesized here carries the user
                        // matrix access's location, so a diagnostic raised against this
                        // chain (for example after the callee is cloned for a call site
                        // under a different config) still points at user code.
                        dataPtr->sourceLoc = majorAddr->sourceLoc;
                        auto vectorAddr = builder.emitElementAddress(dataPtr, rowIndex);
                        auto elementAddr = builder.emitElementAddress(vectorAddr, colIndex);
                        if (storageElementType == logicalElementType)
                        {
                            gep2->replaceUsesWith(elementAddr);
                        }
                        else
                        {
                            // The address points to an element of the storage type, so each load
                            // or store through it converts between the storage and logical types.
                            traverseUses(
                                gep2,
                                [&](IRUse* elementUse)
                                {
                                    auto elementUser = elementUse->getUser();
                                    builder.setInsertBefore(elementUser);
                                    if (elementUser->getOp() == kIROp_Load)
                                    {
                                        auto stored = builder.emitLoad(elementAddr);
                                        elementUser->replaceUsesWith(
                                            castIfNeeded(builder, logicalElementType, stored));
                                    }
                                    else if (elementUser->getOp() == kIROp_Store)
                                    {
                                        SLANG_ASSERT(elementUser->getOperand(0) == gep2);
                                        builder.emitStore(
                                            elementAddr,
                                            castIfNeeded(
                                                builder,
                                                storageElementType,
                                                cast<IRStore>(elementUser)->getVal()));
                                    }
                                    else
                                    {
                                        SLANG_UNREACHABLE("unhandled use of the address of a "
                                                          "matrix element that needs conversion.");
                                    }
                                    elementUser->removeAndDeallocate();
                                });
                        }
                        gep2->removeAndDeallocate();
                        break;
                    }
                default:
                    SLANG_UNREACHABLE("unhandled inst of a matrix address inst that needs "
                                      "storage lowering.");
                    break;
                }
            });
        if (!majorAddr->hasUses())
            majorAddr->removeAndDeallocate();
    }
};

void lowerBufferElementTypeToStorageType(
    IRModule* module,
    TargetProgram* target,
    DiagnosticSink* sink,
    BufferElementTypeLoweringOptions options)
{
    LoweredElementTypeContext context(target, sink, options);
    context.processModule(module);
}

static IRTypeLayoutRuleName getTypeLayoutRuleNameFromOpAlways(
    IROp layoutTypeOp,
    IRTypeLayoutRuleName defaultLayout)
{
    return getTypeLayoutRuleNameFromOp(layoutTypeOp, defaultLayout).value_or(defaultLayout);
}

IRTypeLayoutRuleName getTypeLayoutRuleNameForBuffer(TargetProgram* target, IRType* bufferType)
{
    if (bufferType->getOp() == kIROp_ParameterBlockType && isMetalTarget(target->getTargetReq()))
    {
        return IRTypeLayoutRuleName::MetalParameterBlock;
    }
    auto targetReq = target->getTargetReq();
    if (targetReq->getTarget() != CodeGenTarget::WGSL)
    {
        if (!isKhronosTarget(target->getTargetReq()) && !isCPUTargetViaLLVM(targetReq))
            return IRTypeLayoutRuleName::Natural;

        // If we are just emitting GLSL, we can just use the general layout rule.
        if (!target->shouldEmitSPIRVDirectly() && !isCPUTargetViaLLVM(targetReq))
            return IRTypeLayoutRuleName::Natural;

        // An explicit (non-default) layout annotation on the buffer takes precedence
        // over global compiler options such as forceScalarLayout.
        {
            IROp layoutTypeOp = kIROp_DefaultBufferLayoutType;
            if (auto paramGroupType = as<IRUniformParameterGroupType>(bufferType))
            {
                if (paramGroupType->getDataLayout())
                    layoutTypeOp = paramGroupType->getDataLayout()->getOp();
            }
            else if (auto structBufferType = as<IRHLSLStructuredBufferTypeBase>(bufferType))
            {
                if (structBufferType->getDataLayout())
                    layoutTypeOp = structBufferType->getDataLayout()->getOp();
            }
            else if (auto storageBufferType = as<IRGLSLShaderStorageBufferType>(bufferType))
            {
                if (storageBufferType->getDataLayout())
                    layoutTypeOp = storageBufferType->getDataLayout()->getOp();
            }
            if (layoutTypeOp != kIROp_DefaultBufferLayoutType &&
                layoutTypeOp != kIROp_DefaultPushConstantBufferLayoutType)
            {
                return getTypeLayoutRuleNameFromOpAlways(
                    layoutTypeOp,
                    IRTypeLayoutRuleName::Natural);
            }
        }

        // If the user specified a C-compatible buffer layout, then do that.
        if (target->getOptionSet().shouldUseCLayout())
            return IRTypeLayoutRuleName::C;

        // If the user specified a scalar buffer layout, then just use that.
        if (target->getOptionSet().shouldUseScalarLayout())
            return IRTypeLayoutRuleName::Natural;
    }

    if (target->getOptionSet().shouldUseDXLayout())
    {
        if (as<IRUniformParameterGroupType>(bufferType))
        {
            return IRTypeLayoutRuleName::D3DConstantBuffer;
        }
        else
            return IRTypeLayoutRuleName::Natural;
    }

    // The default behavior is to use std140 for constant buffers and std430 for other buffers.
    switch (bufferType->getOp())
    {
    case kIROp_HLSLStructuredBufferType:
    case kIROp_HLSLRWStructuredBufferType:
    case kIROp_HLSLUnsizedStructuredBufferType:
    case kIROp_HLSLUnsizedRWStructuredBufferType:
    case kIROp_HLSLAppendStructuredBufferType:
    case kIROp_HLSLConsumeStructuredBufferType:
    case kIROp_HLSLRasterizerOrderedStructuredBufferType:
        {
            auto structBufferType = as<IRHLSLStructuredBufferTypeBase>(bufferType);
            auto layoutTypeOp = structBufferType->getDataLayout()
                                    ? structBufferType->getDataLayout()->getOp()
                                    : kIROp_DefaultBufferLayoutType;
            return getTypeLayoutRuleNameFromOpAlways(layoutTypeOp, IRTypeLayoutRuleName::Std430);
        }
    case kIROp_ParameterBlockType:
    case kIROp_ConstantBufferType:
        {
            auto parameterGroupType = as<IRUniformParameterGroupType>(bufferType);

            auto layoutTypeOp = parameterGroupType->getDataLayout()
                                    ? parameterGroupType->getDataLayout()->getOp()
                                    : kIROp_DefaultBufferLayoutType;

            // DefaultPushConstantBufferLayoutType defaults to Std430.
            if (layoutTypeOp == kIROp_DefaultPushConstantBufferLayoutType)
                return IRTypeLayoutRuleName::Std430;

            // The CPU targets default to the C buffer layout for compatibility
            // with C/C++.
            auto defaultTypeOp =
                isCPUTarget(targetReq) ? IRTypeLayoutRuleName::C : IRTypeLayoutRuleName::Std140;

            return getTypeLayoutRuleNameFromOpAlways(layoutTypeOp, defaultTypeOp);
        }
    case kIROp_GLSLShaderStorageBufferType:
        {
            auto storageBufferType = as<IRGLSLShaderStorageBufferType>(bufferType);
            auto layoutTypeOp = storageBufferType->getDataLayout()
                                    ? storageBufferType->getDataLayout()->getOp()
                                    : kIROp_Std430BufferLayoutType;
            return getTypeLayoutRuleNameFromOpAlways(layoutTypeOp, IRTypeLayoutRuleName::Std430);
        }
    }
    if (auto ptrType = as<IRPtrTypeBase>(bufferType))
    {
        auto layoutTypeOp = ptrType->getDataLayout() ? ptrType->getDataLayout()->getOp()
                                                     : kIROp_DefaultBufferLayoutType;

        IRTypeLayoutRuleName defaultRule = IRTypeLayoutRuleName::Natural;
        // SPIR-V storage-buffer pointers inherit the same std430 default as
        // GLSLShaderStorageBuffer when no explicit data layout is attached, so stride
        // computations match the ArrayStride decorations emitted later.
        if (target->shouldEmitSPIRVDirectly() &&
            ptrType->getAddressSpace() == AddressSpace::StorageBuffer)
            defaultRule = IRTypeLayoutRuleName::Std430;
        if (isCPUTargetViaLLVM(targetReq))
            defaultRule = IRTypeLayoutRuleName::LLVM;

        return getTypeLayoutRuleNameFromOpAlways(layoutTypeOp, defaultRule);
    }
    return IRTypeLayoutRuleName::Natural;
}

IRTypeLayoutRules* getTypeLayoutRuleForBuffer(TargetProgram* target, IRType* bufferType)
{
    auto ruleName = getTypeLayoutRuleNameForBuffer(target, bufferType);
    return IRTypeLayoutRules::get(ruleName);
}

IRType* getTypeLayoutTypeForBuffer(TargetProgram* target, IRBuilder& builder, IRType* bufferType)
{
    TypeLoweringConfig loweringConfig = getTypeLoweringConfigForBuffer(target, bufferType);
    IROp layoutOp = getOpFromTypeLayoutRuleName(loweringConfig.layoutRuleName);
    IRType* layoutType =
        as<IRType>(builder.createIntrinsicInst(nullptr, layoutOp, 0, nullptr, nullptr));
    return layoutType;
}

TypeLoweringConfig getTypeLoweringConfigForBuffer(TargetProgram* target, IRType* bufferType)
{
    AddressSpace addrSpace = AddressSpace::Generic;
    if (auto ptrType = as<IRPtrTypeBase>(bufferType))
    {
        switch (ptrType->getAddressSpace())
        {
        case AddressSpace::Input:
        case AddressSpace::Output:
            addrSpace = AddressSpace::Input;
            break;
        case AddressSpace::UserPointer:
            addrSpace = AddressSpace::UserPointer;
            break;
        }
    }
    else
    {
        // Set address space for buffer types
        switch (bufferType->getOp())
        {
        case kIROp_ParameterBlockType:
        case kIROp_ConstantBufferType:
            addrSpace = AddressSpace::Uniform;
            break;
        case kIROp_HLSLStructuredBufferType:
        case kIROp_HLSLRWStructuredBufferType:
        case kIROp_HLSLUnsizedStructuredBufferType:
        case kIROp_HLSLUnsizedRWStructuredBufferType:
        case kIROp_HLSLAppendStructuredBufferType:
        case kIROp_HLSLConsumeStructuredBufferType:
        case kIROp_HLSLRasterizerOrderedStructuredBufferType:
        case kIROp_GLSLShaderStorageBufferType:
            addrSpace = AddressSpace::StorageBuffer;
            break;
        }
    }
    auto rules = getTypeLayoutRuleNameForBuffer(target, bufferType);

    // Consider an `out bool values[3]`: the Khronos policy must lower `bool` to `int`,
    // but the resulting wrapper is a stage interface type rather than a memory buffer.
    // Keep the lowered interface wrapper logical so the SPIR-V emitter does not synthesize
    // block-style member `Offset` decorations, which Vulkan forbids on stage Input and Output.
    bool lowerToPhysicalType = addrSpace != AddressSpace::Input;
    return TypeLoweringConfig{addrSpace, rules, lowerToPhysicalType};
}

struct DefaultBufferElementTypeLoweringPolicy : BufferElementTypeLoweringPolicy
{
    TargetProgram* target;
    BufferElementTypeLoweringOptions options;
    SlangMatrixLayoutMode defaultMatrixLayout = SLANG_MATRIX_LAYOUT_ROW_MAJOR;

    DefaultBufferElementTypeLoweringPolicy(
        TargetProgram* inTarget,
        BufferElementTypeLoweringOptions inOptions)
        : target(inTarget), options(inOptions)
    {
        defaultMatrixLayout = (SlangMatrixLayoutMode)target->getOptionSet().getMatrixLayoutMode();
        if ((isCPUTarget(target->getTargetReq()) || isCUDATarget(target->getTargetReq()) ||
             isMetalTarget(target->getTargetReq())))
            defaultMatrixLayout = SLANG_MATRIX_LAYOUT_ROW_MAJOR;
        else if (defaultMatrixLayout == SLANG_MATRIX_LAYOUT_MODE_UNKNOWN)
            defaultMatrixLayout = SLANG_MATRIX_LAYOUT_ROW_MAJOR;
    }

    virtual bool shouldLowerMatrixType(IRMatrixType* matrixType, TypeLoweringConfig config)
    {
        // `legalizeMatrixTypes` runs after this pass and rewrites such a matrix into row vectors,
        // which would drop the layout. Wrapping it in a storage struct here makes the buffer
        // layout follow the matrix layout, as it does for the other element types.
        if (isMatrixTypeLegalizedToVectorArray(target, matrixType))
            return true;

        if (getIntVal(matrixType->getLayout()) == defaultMatrixLayout &&
            config.getLayoutRule()->ruleName == IRTypeLayoutRuleName::Natural)
        {
            // We only lower the matrix types if they differ from the default
            // matrix layout.
            return false;
        }
        return true;
    }

    // Return the scalar type used to store elements of type `elementType` in a lowered matrix.
    // Targets whose buffers cannot hold some element types (e.g. `bool` in SPIR-V) override this.
    virtual IRType* getMatrixStorageElementType(IRType* elementType, TypeLoweringConfig config)
    {
        SLANG_UNUSED(config);
        return elementType;
    }

    // Convert `element`, read from the storage vectors of a lowered `matrixType`, back to the
    // element type of the matrix. It is the identity unless the storage element type differs from
    // the matrix element type, e.g. an `int` that stores a `bool` in SPIR-V.
    static IRInst* castToMatrixElementType(
        IRBuilder& builder,
        IRMatrixType* matrixType,
        IRInst* element)
    {
        auto elementType = matrixType->getElementType();
        if (element->getDataType() == elementType)
            return element;
        return builder.emitCast(elementType, element);
    }

    IRFunc* createMatrixUnpackFunc(
        IRMatrixType* matrixType,
        IRStructType* structType,
        IRStructKey* dataKey)
    {
        IRBuilder builder(structType);
        builder.setInsertAfter(structType);
        auto func = builder.createFunc();
        auto refStructType = builder.getRefParamType(structType, AddressSpace::Generic);
        auto funcType = builder.getFuncType(1, (IRType**)&refStructType, matrixType);
        func->setFullType(funcType);
        builder.addNameHintDecoration(func, UnownedStringSlice("unpackStorage"));
        builder.addForceInlineDecoration(func);
        builder.setInsertInto(func);
        builder.emitBlock();
        auto rowCount = (Index)getIntVal(matrixType->getRowCount());
        auto colCount = (Index)getIntVal(matrixType->getColumnCount());
        auto packedParamRef = builder.emitParam(refStructType);
        auto packedParam = builder.emitLoad(packedParamRef);
        auto vectorArray = builder.emitFieldExtract(packedParam, dataKey);
        List<IRInst*> args;
        args.setCount(rowCount * colCount);
        if (getIntVal(matrixType->getLayout()) == SLANG_MATRIX_LAYOUT_COLUMN_MAJOR)
        {
            for (IRIntegerValue c = 0; c < colCount; c++)
            {
                auto vector = builder.emitElementExtract(vectorArray, c);
                for (IRIntegerValue r = 0; r < rowCount; r++)
                {
                    auto element = builder.emitElementExtract(vector, r);
                    args[(Index)(r * colCount + c)] =
                        castToMatrixElementType(builder, matrixType, element);
                }
            }
        }
        else
        {
            for (IRIntegerValue r = 0; r < rowCount; r++)
            {
                auto vector = builder.emitElementExtract(vectorArray, r);
                for (IRIntegerValue c = 0; c < colCount; c++)
                {
                    auto element = builder.emitElementExtract(vector, c);
                    args[(Index)(r * colCount + c)] =
                        castToMatrixElementType(builder, matrixType, element);
                }
            }
        }
        IRInst* result =
            builder.emitMakeMatrix(matrixType, (UInt)args.getCount(), args.getBuffer());
        builder.emitReturn(result);
        return func;
    }

    // Convert `element` of a matrix to the element type of the storage vectors `vectorType`. It is
    // the identity unless the storage element type differs from the matrix element type.
    static IRInst* castToStorageElementType(
        IRBuilder& builder,
        IRVectorType* vectorType,
        IRInst* element)
    {
        auto storageElementType = vectorType->getElementType();
        if (element->getDataType() == storageElementType)
            return element;
        return builder.emitCast(storageElementType, element);
    }

    IRFunc* createMatrixPackFunc(
        IRMatrixType* matrixType,
        IRStructType* structType,
        IRVectorType* vectorType,
        IRArrayType* arrayType)
    {
        IRBuilder builder(structType);
        builder.setInsertAfter(structType);
        auto func = builder.createFunc();
        auto outStructType = builder.getRefParamType(structType, AddressSpace::Generic);
        IRType* paramTypes[] = {outStructType, matrixType};
        auto funcType = builder.getFuncType(2, paramTypes, builder.getVoidType());
        func->setFullType(funcType);
        builder.addNameHintDecoration(func, UnownedStringSlice("packMatrix"));
        builder.addForceInlineDecoration(func);
        builder.setInsertInto(func);
        builder.emitBlock();
        auto rowCount = getIntVal(matrixType->getRowCount());
        auto colCount = getIntVal(matrixType->getColumnCount());
        auto outParam = builder.emitParam(outStructType);
        auto originalParam = builder.emitParam(matrixType);
        List<IRInst*> elements;
        elements.setCount((Index)(rowCount * colCount));
        for (IRIntegerValue r = 0; r < rowCount; r++)
        {
            auto vector = builder.emitElementExtract(originalParam, r);
            for (IRIntegerValue c = 0; c < colCount; c++)
            {
                auto element = builder.emitElementExtract(vector, c);
                elements[(Index)(r * colCount + c)] = element;
            }
        }
        List<IRInst*> vectors;
        if (getIntVal(matrixType->getLayout()) == SLANG_MATRIX_LAYOUT_COLUMN_MAJOR)
        {
            for (IRIntegerValue c = 0; c < colCount; c++)
            {
                List<IRInst*> vecArgs;
                for (IRIntegerValue r = 0; r < rowCount; r++)
                {
                    auto element = elements[(Index)(r * colCount + c)];
                    vecArgs.add(castToStorageElementType(builder, vectorType, element));
                }
                // Fill in default values for remaining elements in the vector.
                for (IRIntegerValue r = rowCount; r < getIntVal(vectorType->getElementCount()); r++)
                {
                    vecArgs.add(builder.emitDefaultConstruct(vectorType->getElementType()));
                }
                auto colVector = builder.emitMakeVector(
                    vectorType,
                    (UInt)vecArgs.getCount(),
                    vecArgs.getBuffer());
                vectors.add(colVector);
            }
        }
        else
        {
            for (IRIntegerValue r = 0; r < rowCount; r++)
            {
                List<IRInst*> vecArgs;
                for (IRIntegerValue c = 0; c < colCount; c++)
                {
                    auto element = elements[(Index)(r * colCount + c)];
                    vecArgs.add(castToStorageElementType(builder, vectorType, element));
                }
                // Fill in default values for remaining elements in the vector.
                for (IRIntegerValue c = colCount; c < getIntVal(vectorType->getElementCount()); c++)
                {
                    vecArgs.add(builder.emitDefaultConstruct(vectorType->getElementType()));
                }
                auto rowVector = builder.emitMakeVector(
                    vectorType,
                    (UInt)vecArgs.getCount(),
                    vecArgs.getBuffer());
                vectors.add(rowVector);
            }
        }

        auto vectorArray =
            builder.emitMakeArray(arrayType, (UInt)vectors.getCount(), vectors.getBuffer());
        auto result = builder.emitMakeStruct(structType, 1, &vectorArray);
        builder.emitStore(outParam, result);
        builder.emitReturn();
        return func;
    }

    LoweredElementTypeInfo lowerLeafLogicalType(IRType* type, TypeLoweringConfig config) override
    {
        IRBuilder builder(type);
        builder.setInsertAfter(type);

        LoweredElementTypeInfo info;
        info.originalType = type;

        bool needExplicitLayout = config.lowerToPhysicalType;

        if (auto matrixType = as<IRMatrixType>(type))
        {
            if (!shouldLowerMatrixType(matrixType, config))
            {
                info.loweredType = type;
                return info;
            }

            auto loweredType = builder.createStructType();
            maybeAddPhysicalTypeDecoration(builder, loweredType, config);

            StringBuilder nameSB;
            bool isColMajor =
                getIntVal(matrixType->getLayout()) == SLANG_MATRIX_LAYOUT_COLUMN_MAJOR;
            nameSB << "_MatrixStorage_";
            getTypeNameHint(nameSB, matrixType->getElementType());
            nameSB << getIntVal(matrixType->getRowCount()) << "x"
                   << getIntVal(matrixType->getColumnCount());
            if (isColMajor)
                nameSB << "_ColMajor";
            if (!needExplicitLayout)
                nameSB << "_logical";
            nameSB << getLayoutName(config.layoutRuleName);
            builder.addNameHintDecoration(loweredType, nameSB.produceString().getUnownedSlice());
            auto structKey = builder.createStructKey();
            builder.addNameHintDecoration(structKey, UnownedStringSlice("data"));
            auto vectorSize = isColMajor ? matrixType->getRowCount() : matrixType->getColumnCount();
            if (config.layoutRuleName == IRTypeLayoutRuleName::Std140 &&
                shouldTranslateArrayElementTo16ByteAlignedVectorForConstantBuffer())
            {
                // For constant buffer layout, we need to use 16-byte aligned vector if
                // we are required to ensure array element types has 16-byte stride.
                vectorSize = builder.getIntValue(get16ByteAlignedVectorElementCount(
                    target,
                    matrixType->getElementType(),
                    getIntVal(vectorSize)));
            }

            auto vectorType = builder.getVectorType(
                getMatrixStorageElementType(matrixType->getElementType(), config),
                vectorSize);
            IRSizeAndAlignment elementSizeAlignment;
            getSizeAndAlignment(
                target->getTargetReq(),
                config.getLayoutRule(),
                vectorType,
                &elementSizeAlignment);
            elementSizeAlignment =
                config.getLayoutRule()->alignCompositeElement(elementSizeAlignment);

            auto arrayType = builder.getArrayType(
                vectorType,
                isColMajor ? matrixType->getColumnCount() : matrixType->getRowCount(),
                needExplicitLayout
                    ? builder.getIntValue(builder.getUIntType(), elementSizeAlignment.getStride())
                    : nullptr);
            builder.createStructField(loweredType, structKey, arrayType);

            info.loweredType = loweredType;
            info.loweredInnerArrayType = arrayType;
            info.loweredInnerStructKey = structKey;
            info.convertLoweredToOriginal =
                createMatrixUnpackFunc(matrixType, loweredType, structKey);
            info.convertOriginalToLowered =
                createMatrixPackFunc(matrixType, loweredType, vectorType, arrayType);
            return info;
        }

        info.loweredType = type;
        return info;
    }
};

struct KhronosTargetBufferElementTypeLoweringPolicy : DefaultBufferElementTypeLoweringPolicy
{
    KhronosTargetBufferElementTypeLoweringPolicy(
        TargetProgram* inTarget,
        BufferElementTypeLoweringOptions inOptions)
        : DefaultBufferElementTypeLoweringPolicy(inTarget, inOptions)
    {
    }

    virtual bool canUseStorageTypeInLocalVar() override
    {
        // SPIRV (Vulkan) does not allow using an explicitly laid out type to declare a local
        // variable.
        return false;
    }

    virtual bool shouldLowerMatrixType(IRMatrixType* matrixType, TypeLoweringConfig config) override
    {
        // A matrix that `legalizeMatrixTypes` turns into row vectors is always lowered, on every
        // target. It is not an `OpTypeMatrix` candidate (the matrix types of these targets have
        // floating-point elements), so nothing else can keep its layout.
        if (isMatrixTypeLegalizedToVectorArray(target, matrixType))
            return true;

        // For spirv, we generally want to lower all matrix types, because SPIRV does not support
        // specifying matrix layout/stride if the matrix type is used in places other than
        // defining a struct field. This means that if a matrix is used to define a varying
        // parameter, we always want to wrap it in a struct.
        // Matrices within uniform and storage buffers are already members in the overall buffer
        // struct type, hence do not need to be lowered.
        if (target->shouldEmitSPIRVDirectly())
        {
            switch (config.addressSpace)
            {
            case AddressSpace::Uniform:
            case AddressSpace::StorageBuffer:
                return false;
            default:
                return true;
            }
        }

        return DefaultBufferElementTypeLoweringPolicy::shouldLowerMatrixType(matrixType, config);
    }

    virtual bool shouldAlwaysCreateLoweredStorageTypeForCompositeTypes(
        TypeLoweringConfig config) override
    {
        // For spirv backend, we always want to lower all array types, even if the element type
        // comes out the same. This is because different layout rules may have different array
        // stride requirements.
        //
        // Additionally, `buffer` blocks do not work correctly unless lowered when targeting
        // GLSL.
        return target->shouldEmitSPIRVDirectly() && config.addressSpace != AddressSpace::Input;
    }

    // Return the integer type that stores a `bool` in a buffer. Bool is an abstract type in SPIRV,
    // so it is stored as a signed integer with the size that the layout rule gives `bool`.
    IRType* getBoolStorageType(IRBuilder& builder, TypeLoweringConfig config)
    {
        IRSizeAndAlignment boolSizeAndAlignment;
        if (getSizeAndAlignment(
                target->getTargetReq(),
                config.getLayoutRule(),
                builder.getBoolType(),
                &boolSizeAndAlignment) == SLANG_OK)
        {
            IntInfo ii;
            ii.width = boolSizeAndAlignment.size * 8;
            ii.isSigned = true;
            return builder.getType(getIntTypeOpFromInfo(ii));
        }
        // Just in case that fails for some reason, just use an int.
        return builder.getIntType();
    }

    IRType* getMatrixStorageElementType(IRType* elementType, TypeLoweringConfig config) override
    {
        if (target->shouldEmitSPIRVDirectly() && as<IRBoolType>(elementType))
        {
            IRBuilder builder(elementType);
            builder.setInsertBefore(elementType);
            return getBoolStorageType(builder, config);
        }
        return DefaultBufferElementTypeLoweringPolicy::getMatrixStorageElementType(
            elementType,
            config);
    }

    LoweredElementTypeInfo lowerLeafLogicalType(IRType* type, TypeLoweringConfig config) override
    {
        if (target->shouldEmitSPIRVDirectly())
        {
            LoweredElementTypeInfo info = {};
            info.originalType = type;

            switch (target->getTargetReq()->getTarget())
            {
            case CodeGenTarget::SPIRV:
            case CodeGenTarget::SPIRVAssembly:
                {
                    auto scalarType = type;
                    auto vectorType = as<IRVectorType>(scalarType);
                    if (vectorType)
                        scalarType = vectorType->getElementType();
                    IRBuilder builder(type);
                    builder.setInsertBefore(type);

                    if (as<IRBoolType>(scalarType))
                    {
                        info.loweredType = getBoolStorageType(builder, config);

                        if (vectorType)
                            info.loweredType = builder.getVectorType(
                                info.loweredType,
                                vectorType->getElementCount());
                        info.convertLoweredToOriginal = kIROp_BuiltinCast;
                        info.convertOriginalToLowered = kIROp_BuiltinCast;
                        return info;
                    }
                }
                break;
            default:
                break;
            }
        }
        return DefaultBufferElementTypeLoweringPolicy::lowerLeafLogicalType(type, config);
    }
};

// Metal device buffers use natural (scalar-aligned, tightly packed) layout —
// the layout `getTypeLayoutRuleNameForBuffer` already declares for them. MSL
// vector types are aligned to a power-of-two multiple of their element size
// (e.g. `float3` has size and alignment 16) and so cannot express natural
// layout, so this policy lowers vectors in such buffers to packed vectors
// (MSL `packed_T<N>`, e.g. `packed_float3`: 12 bytes, 4-byte alignment) and
// matrices to structs of packed-vector arrays. Constant buffers and argument
// buffers (Uniform address space) keep the native Metal layout, which is what
// reflection reports for them.
struct MetalBufferElementTypeLoweringPolicy : DefaultBufferElementTypeLoweringPolicy
{
    MetalBufferElementTypeLoweringPolicy(
        TargetProgram* inTarget,
        BufferElementTypeLoweringOptions inOptions)
        : DefaultBufferElementTypeLoweringPolicy(inTarget, inOptions)
    {
    }

    // Discover top-level vector buffer elements for lowering; the base class's
    // set (struct/matrix/array/bool) does not include bare vectors. The actual
    // decision is `needsPackedVectorStorage`, shared with vector fields found
    // inside lowered composites.
    bool needsElementLowering(IRType* elementType, TypeLoweringConfig config) override
    {
        if (auto vectorType = as<IRVectorType>(elementType))
        {
            return needsPackedVectorStorage(vectorType);
        }
        return DefaultBufferElementTypeLoweringPolicy::needsElementLowering(elementType, config);
    }

    // Decide whether a buffer with this config uses packed vector storage.
    // Only device-memory buffers laid out with natural rules do: constant
    // and argument buffers (Uniform address space) keep the native MSL
    // layout reflection reports, and an explicit non-natural data layout
    // (e.g. `Std140DataLayout`) opts out via the rule-name check.
    bool usesPackedVectorStorage(TypeLoweringConfig config)
    {
        if (config.layoutRuleName != IRTypeLayoutRuleName::Natural)
            return false;
        switch (config.addressSpace)
        {
        case AddressSpace::StorageBuffer:
        case AddressSpace::UserPointer:
            return true;
        default:
            return false;
        }
    }

    // The single classification deciding whether a vector uses packed storage,
    // for both top-level elements and leaves inside composites. Every
    // multi-element vector does, because natural layout guarantees only the
    // element's alignment (so a `float4` may sit at offset 4 or be bound at a
    // 4-byte-aligned base), which no native MSL vector type can express. This
    // includes `bool` vectors: MSL `bool` is a 1-byte storage type, so a
    // `bool3` is padded to 4 bytes natively but `packed_bool3` is exactly 3.
    static bool needsPackedVectorStorage(IRVectorType* vectorType)
    {
        auto countInst = as<IRIntLit>(vectorType->getElementCount());
        if (!countInst)
            return false;
        return getIntVal(countInst) > 1;
    }

    // Return a [ForceInline] function that converts a packed-vector storage
    // value (by address) back to the logical vector. MSL constructs a vector
    // directly from a packed vector, so this is a single conversion:
    // `float3 unpackVector(ref packed_float3 p) { return float3(p); }`
    IRFunc* createVectorUnpackFunc(
        IRVectorType* vectorType,
        IRMetalPackedVectorType* packedVectorType)
    {
        IRBuilder builder(packedVectorType);
        builder.setInsertAfter(packedVectorType);
        auto func = builder.createFunc();
        auto refPackedType = builder.getRefParamType(packedVectorType, AddressSpace::Generic);
        auto funcType = builder.getFuncType(1, (IRType**)&refPackedType, vectorType);
        func->setFullType(funcType);
        builder.addNameHintDecoration(func, UnownedStringSlice("__unpackVector"));
        builder.addForceInlineDecoration(func);
        builder.setInsertInto(func);
        builder.emitBlock();

        auto packedParamRef = builder.emitParam(refPackedType);
        auto packedParam = builder.emitLoad(packedParamRef);
        auto result = builder.emitMakeVector(vectorType, 1, &packedParam);
        builder.emitReturn(result);
        return func;
    }

    // Return a [ForceInline] function that converts a logical vector to its
    // packed-vector storage form (written through the out parameter). MSL
    // constructs a packed vector directly from a vector, so this is a single
    // conversion:
    // `void packVector(out packed_float3 p, float3 v) { p = packed_float3(v); }`
    IRFunc* createVectorPackFunc(
        IRVectorType* vectorType,
        IRMetalPackedVectorType* packedVectorType)
    {
        IRBuilder builder(packedVectorType);
        builder.setInsertAfter(packedVectorType);
        auto func = builder.createFunc();
        auto outPackedType = builder.getRefParamType(packedVectorType, AddressSpace::Generic);
        IRType* paramTypes[] = {outPackedType, vectorType};
        auto funcType = builder.getFuncType(2, paramTypes, builder.getVoidType());
        func->setFullType(funcType);
        builder.addNameHintDecoration(func, UnownedStringSlice("__packVector"));
        builder.addForceInlineDecoration(func);
        builder.setInsertInto(func);
        builder.emitBlock();

        auto outParam = builder.emitParam(outPackedType);
        IRInst* originalParam = builder.emitParam(vectorType);
        auto packedVal = builder.emitMakeVector(packedVectorType, 1, &originalParam);
        builder.emitStore(outParam, packedVal);
        builder.emitReturn();
        return func;
    }

    IRFunc* createMatrixPackFuncForPackedRows(
        IRMatrixType* matrixType,
        IRStructType* structType,
        IRMetalPackedVectorType* minorPackedType,
        IRArrayType* majorArrayType)
    {
        IRBuilder builder(structType);
        builder.setInsertAfter(structType);
        auto func = builder.createFunc();
        auto outStructType = builder.getRefParamType(structType, AddressSpace::Generic);
        IRType* paramTypes[] = {outStructType, matrixType};
        auto funcType = builder.getFuncType(2, paramTypes, builder.getVoidType());
        func->setFullType(funcType);
        builder.addNameHintDecoration(func, UnownedStringSlice("__packMatrix"));
        builder.addForceInlineDecoration(func);
        builder.setInsertInto(func);
        builder.emitBlock();
        auto rowCount = getIntVal(matrixType->getRowCount());
        auto colCount = getIntVal(matrixType->getColumnCount());
        auto outParam = builder.emitParam(outStructType);
        auto originalParam = builder.emitParam(matrixType);
        List<IRInst*> elements;
        elements.setCount((Index)(rowCount * colCount));
        for (IRIntegerValue r = 0; r < rowCount; r++)
        {
            auto vector = builder.emitElementExtract(originalParam, r);
            for (IRIntegerValue c = 0; c < colCount; c++)
                elements[(Index)(r * colCount + c)] = builder.emitElementExtract(vector, c);
        }
        bool isColMajor = getIntVal(matrixType->getLayout()) == SLANG_MATRIX_LAYOUT_COLUMN_MAJOR;
        auto majorCount = isColMajor ? colCount : rowCount;
        auto minorCount = isColMajor ? rowCount : colCount;
        List<IRInst*> minorVectors;
        for (IRIntegerValue i = 0; i < majorCount; i++)
        {
            List<IRInst*> minorArgs;
            for (IRIntegerValue j = 0; j < minorCount; j++)
            {
                auto element = isColMajor ? elements[(Index)(j * colCount + i)]
                                          : elements[(Index)(i * colCount + j)];
                minorArgs.add(element);
            }
            minorVectors.add(builder.emitMakeVector(
                minorPackedType,
                (UInt)minorArgs.getCount(),
                minorArgs.getBuffer()));
        }
        auto majorArray = builder.emitMakeArray(
            majorArrayType,
            (UInt)minorVectors.getCount(),
            minorVectors.getBuffer());
        auto result = builder.emitMakeStruct(structType, 1, &majorArray);
        builder.emitStore(outParam, result);
        builder.emitReturn();
        return func;
    }

    LoweredElementTypeInfo lowerLeafLogicalType(IRType* type, TypeLoweringConfig config) override
    {
        if (usesPackedVectorStorage(config))
        {
            bool needExplicitLayout = config.lowerToPhysicalType;
            if (auto vectorType = as<IRVectorType>(type))
            {
                if (needsPackedVectorStorage(vectorType))
                {
                    IRBuilder builder(type);
                    builder.setInsertAfter(type);
                    LoweredElementTypeInfo info = {};
                    info.originalType = type;

                    // A packed vector (MSL `packed_float3` etc.) has exactly
                    // the natural layout: element alignment, no padding. No
                    // explicit stride is needed — the type implies its layout.
                    auto packedType = builder.getMetalPackedVectorType(
                        vectorType->getElementType(),
                        vectorType->getElementCount());
                    maybeAddPhysicalTypeDecoration(builder, packedType, config);

                    info.loweredType = packedType;
                    info.convertLoweredToOriginal = createVectorUnpackFunc(vectorType, packedType);
                    info.convertOriginalToLowered = createVectorPackFunc(vectorType, packedType);
                    return info;
                }
            }
            else if (auto matrixType = as<IRMatrixType>(type))
            {
                bool isColMajor =
                    getIntVal(matrixType->getLayout()) == SLANG_MATRIX_LAYOUT_COLUMN_MAJOR;
                auto minorCount = isColMajor ? getIntVal(matrixType->getRowCount())
                                             : getIntVal(matrixType->getColumnCount());
                auto majorCount = isColMajor ? getIntVal(matrixType->getColumnCount())
                                             : getIntVal(matrixType->getRowCount());
                if (minorCount > 1)
                {
                    IRBuilder builder(type);
                    builder.setInsertAfter(type);
                    LoweredElementTypeInfo info = {};
                    info.originalType = type;

                    auto loweredType = builder.createStructType();
                    maybeAddPhysicalTypeDecoration(builder, loweredType, config);

                    StringBuilder nameSB;
                    nameSB << "_MatrixStorage_";
                    getTypeNameHint(nameSB, matrixType->getElementType());
                    nameSB << getIntVal(matrixType->getRowCount()) << "x"
                           << getIntVal(matrixType->getColumnCount());
                    if (isColMajor)
                        nameSB << "_ColMajor";
                    if (!needExplicitLayout)
                        nameSB << "_logical";
                    nameSB << getLayoutName(config.layoutRuleName);
                    builder.addNameHintDecoration(
                        loweredType,
                        nameSB.produceString().getUnownedSlice());
                    auto structKey = builder.createStructKey();
                    builder.addNameHintDecoration(structKey, UnownedStringSlice("data"));

                    // Rows (or columns, for column-major layout) are stored as
                    // packed vectors, whose stride is the natural one.
                    auto minorPackedType = builder.getMetalPackedVectorType(
                        matrixType->getElementType(),
                        builder.getIntValue(builder.getIntType(), minorCount));
                    IRSizeAndAlignment minorSizeAlignment;
                    getSizeAndAlignment(
                        target->getTargetReq(),
                        config.getLayoutRule(),
                        minorPackedType,
                        &minorSizeAlignment);
                    auto majorArrayType = builder.getArrayType(
                        minorPackedType,
                        builder.getIntValue(builder.getIntType(), majorCount),
                        needExplicitLayout ? builder.getIntValue(
                                                 builder.getIntType(),
                                                 minorSizeAlignment.getStride())
                                           : nullptr);
                    builder.createStructField(loweredType, structKey, majorArrayType);

                    info.loweredType = loweredType;
                    info.loweredInnerArrayType = majorArrayType;
                    info.loweredInnerStructKey = structKey;
                    info.convertLoweredToOriginal =
                        createMatrixUnpackFunc(matrixType, loweredType, structKey);
                    info.convertOriginalToLowered = createMatrixPackFuncForPackedRows(
                        matrixType,
                        loweredType,
                        minorPackedType,
                        majorArrayType);
                    return info;
                }
            }
        }

        return DefaultBufferElementTypeLoweringPolicy::lowerLeafLogicalType(type, config);
    }
};

struct MetalParameterBlockElementTypeLoweringPolicy : DefaultBufferElementTypeLoweringPolicy
{
    MetalParameterBlockElementTypeLoweringPolicy(
        TargetProgram* inTarget,
        BufferElementTypeLoweringOptions inOptions)
        : DefaultBufferElementTypeLoweringPolicy(inTarget, inOptions)
    {
    }

    // This policy is for the first Metal run of `lowerBufferElementTypeToStorageType`, which
    // runs before `legalizeResourceTypes`. That run does not forward a `ParameterBlock` address
    // to a callee, because it gives some values their storage types only at its end. Consider
    // this example:
    //
    //     struct MaterialSystem
    //     {
    //         RWStructuredBuffer<uint4> data;
    //         uint4 readData() { return data[0]; }
    //     }
    //     struct Scene
    //     {
    //         ParameterBlock<MaterialSystem> material;
    //         uint4 readMaterialData() { return material.readData(); }
    //     }
    //     ParameterBlock<Scene> scene;
    //
    // The run rebuilds `material` from a `DescriptorHandle`, and the result keeps the logical
    // type `ParameterBlock<MaterialSystem>` until the run ends. If the call passed `material`
    // by address, `readData` would borrow the logical `MaterialSystem`. `legalizeResourceTypes`
    // then splits `data` out of that parameter but not out of the argument buffer, and the call
    // has too few arguments. So the run passes a local copy instead.
    // `eliminateRedundantTemporaryCopyInFunc` removes the copy later, and the output still
    // passes the `ParameterBlock` address.
    bool canForwardBorrowableAddressToCallee() override { return false; }

    virtual bool shouldLowerMatrixType(IRMatrixType* matrixType, TypeLoweringConfig config) override
    {
        SLANG_UNUSED(matrixType);
        SLANG_UNUSED(config);
        return false;
    }

    LoweredElementTypeInfo lowerLeafLogicalType(IRType* type, TypeLoweringConfig config) override
    {
        if (config.layoutRuleName == IRTypeLayoutRuleName::MetalParameterBlock &&
            isResourceType(type))
        {
            IRBuilder builder(type);
            builder.setInsertBefore(type);
            LoweredElementTypeInfo info = {};
            info.originalType = type;
            info.loweredType = builder.getType(kIROp_DescriptorHandleType, type);
            info.convertLoweredToOriginal = kIROp_CastDescriptorHandleToResource;
            info.convertOriginalToLowered = kIROp_CastResourceToDescriptorHandle;
            return info;
        }
        return DefaultBufferElementTypeLoweringPolicy::lowerLeafLogicalType(type, config);
    }
};

struct WGSLBufferElementTypeLoweringPolicy : DefaultBufferElementTypeLoweringPolicy
{
    WGSLBufferElementTypeLoweringPolicy(
        TargetProgram* inTarget,
        BufferElementTypeLoweringOptions inOptions)
        : DefaultBufferElementTypeLoweringPolicy(inTarget, inOptions)
    {
    }

    virtual bool shouldTranslateArrayElementTo16ByteAlignedVectorForConstantBuffer() override
    {
        return true;
    }
};

struct LLVMBufferElementTypeLoweringPolicy : DefaultBufferElementTypeLoweringPolicy
{
    LLVMBufferElementTypeLoweringPolicy(
        TargetProgram* inTarget,
        BufferElementTypeLoweringOptions inOptions)
        : DefaultBufferElementTypeLoweringPolicy(inTarget, inOptions)
    {
    }

    virtual bool shouldLowerMatrixType(IRMatrixType* matrixType, TypeLoweringConfig config) override
    {
        SLANG_UNUSED(matrixType);
        SLANG_UNUSED(config);
        return true;
    }
};

// Metal stores pointers that would create an unsupported level of indirection as UIntPtr
// (ulong in MSL). This pass runs after resource and value lowering, so even a physical
// struct may contain pointers that still need conversion.
struct MetalPointerBufferElementTypeLoweringPolicy : BufferElementTypeLoweringPolicy
{
    bool shouldSkipPhysicalTypes() override { return false; }

    // Use the same rule when discovering buffers and when converting individual fields.
    // Consider two bindings of the same type.
    //
    //     struct S { uint* data; }
    //     ParameterBlock<S> params;
    //     RWStructuredBuffer<S> rows;
    //
    // Both data pointers point to device memory. The enclosing binding determines how we
    // store them. Metal allows single-level pointers in a constant argument buffer.
    // The rows binding adds a level of indirection, so its pointer fields need integer
    // storage. A uint** field needs conversion in either binding.
    static bool needsPointerLowering(IRType* type, TypeLoweringConfig config)
    {
        auto pointer = as<IRPtrType>(type);
        if (!pointer)
            return false;
        return config.addressSpace == AddressSpace::StorageBuffer ||
               as<IRPtrType>(pointer->getValueType());
    }

    // Follow fields and array elements stored inside the buffer. A pointer's target is
    // separate storage, so its fields do not affect the layout of this buffer.
    bool needsElementLowering(IRType* elementType, TypeLoweringConfig config) override
    {
        if (auto array = as<IRArrayTypeBase>(elementType))
            return needsElementLowering(array->getElementType(), config);
        if (auto structType = as<IRStructType>(elementType))
        {
            for (auto field : structType->getFields())
            {
                if (needsElementLowering(field->getFieldType(), config))
                    return true;
            }
            return false;
        }
        return needsPointerLowering(elementType, config);
    }

    LoweredElementTypeInfo lowerLeafLogicalType(IRType* type, TypeLoweringConfig config) override
    {
        LoweredElementTypeInfo info;
        info.originalType = type;
        info.loweredType = type;
        if (needsPointerLowering(type, config))
        {
            IRBuilder builder(type);
            info.loweredType = builder.getType(kIROp_UIntPtrType);
            info.convertLoweredToOriginal = kIROp_CastIntToPtr;
            info.convertOriginalToLowered = kIROp_CastPtrToInt;
        }
        return info;
    }
};

BufferElementTypeLoweringPolicy* getBufferElementTypeLoweringPolicy(
    BufferElementTypeLoweringPolicyKind kind,
    TargetProgram* target,
    BufferElementTypeLoweringOptions options)
{
    switch (kind)
    {
    case BufferElementTypeLoweringPolicyKind::Default:
        return new DefaultBufferElementTypeLoweringPolicy(target, options);
    case BufferElementTypeLoweringPolicyKind::KhronosTarget:
        return new KhronosTargetBufferElementTypeLoweringPolicy(target, options);
    case BufferElementTypeLoweringPolicyKind::Metal:
        return new MetalBufferElementTypeLoweringPolicy(target, options);
    case BufferElementTypeLoweringPolicyKind::MetalParameterBlock:
        return new MetalParameterBlockElementTypeLoweringPolicy(target, options);
    case BufferElementTypeLoweringPolicyKind::MetalPointerLowering:
        return new MetalPointerBufferElementTypeLoweringPolicy();
    case BufferElementTypeLoweringPolicyKind::WGSL:
        return new WGSLBufferElementTypeLoweringPolicy(target, options);
    case BufferElementTypeLoweringPolicyKind::LLVM:
        return new LLVMBufferElementTypeLoweringPolicy(target, options);
    }
    SLANG_UNREACHABLE("unknown buffer element type lowering policy");
}

} // namespace Slang
