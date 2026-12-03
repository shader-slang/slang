#include "slang-ir-cuda-immutable-load.h"

#include "slang-ir-inst-pass-base.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-layout.h"
#include "slang/ir/slang-ir-util.h"

namespace Slang
{

enum LoadMethodKind
{
    Func,
    Opcode
};

struct LoadMethod
{
    LoadMethodKind kind = LoadMethodKind::Func;
    union
    {
        IRFunc* func;
        IROp op;
    };
    LoadMethod() { func = nullptr; }
    operator bool() { return kind == LoadMethodKind::Func ? func != nullptr : op != kIROp_Nop; }
    LoadMethod(IRFunc* f)
        : kind(LoadMethodKind::Func), func(f)
    {
    }
    LoadMethod(IROp irop)
        : kind(LoadMethodKind::Opcode), op(irop)
    {
    }
    LoadMethod& operator=(IRFunc* f)
    {
        kind = LoadMethodKind::Func;
        this->func = f;
        return *this;
    }
    LoadMethod& operator=(IROp irop)
    {
        kind = LoadMethodKind::Opcode;
        this->op = irop;
        return *this;
    }
    IRInst* apply(IRBuilder& builder, IRType* resultType, IRInst* operandAddr)
    {
        if (kind == LoadMethodKind::Func)
        {
            return builder.emitCallInst(resultType, func, 1, &operandAddr);
        }
        else
        {
            return builder.emitIntrinsicInst(resultType, op, 1, &operandAddr);
        }
    }
};

// Return true if `addr` roots at the CUDA global uniform parameter group: the
// `IRGlobalParam` that `CUDASourceEmitter::emitParameterGroupImpl` emits as
// `extern "C" __constant__ GlobalParams_0 SLANG_globalParams;`. For example:
// ```
// uniform uint gValue;
// void main() { ... = gValue; }
// ```
// The front end folds module-scope `uniform` globals like `gValue` into a synthesized
// `ConstantBuffer<GlobalParams>` global, so a load of `gValue` is
// `Load(FieldAddress(globalParam, gValue))`. `globalParam` is memory
// `isPointerToImmutableLocation` correctly calls immutable, but it is CUDA `__constant__`
// memory, not global memory: `__ldg` lowers to PTX `ld.global.nc`, which the ISA requires
// to address global memory, so `__ldg` on `gValue` is illegal codegen even though `gValue`
// never changes.
//
// A pointer *stored inside* the group (e.g. a `StructuredBuffer<T>` field) is unaffected:
// reading through it loads the pointer out of `SLANG_globalParams` first, and that `Load`
// — not `globalParam` — roots the subsequent access, so genuine buffer reads keep `__ldg`.
// Uses `peelAddressForwardingOps` (see its doc comment) rather than `getRootAddr`. Its
// cast/offset cases aren't known to be reachable for this particular group today — CUDA
// doesn't run the legalization pass that produces them for the analogous OptiX SBT case —
// but are kept for defense in depth.
static bool isAddressIntoCudaConstantParameterGroup(IRInst* addr)
{
    auto globalParam = as<IRGlobalParam>(peelAddressForwardingOps(addr));
    return globalParam && as<IRUniformParameterGroupType>(globalParam->getDataType());
}

struct ImmutableBufferLoadLoweringContext : InstPassBase
{
    Dictionary<IRType*, LoadMethod> loadFuncs;

    // An aligned wrapper is a struct `T_alignedN { T val; }` that carries an
    // `IRAlignmentDecoration`, which the CUDA emitter prints as `__align__(N)`.
    // CUDA C++ has no per-access alignment annotation; the compiler derives the
    // alignment of an access from the pointee type. We therefore express
    // `loadAligned<N>(p)` as a load through `p` reinterpreted as a pointer to the
    // wrapper, followed by an extract of `val`.
    struct AlignedWrapper
    {
        IRStructType* type = nullptr;
        IRStructKey* fieldKey = nullptr;
        explicit operator bool() const { return type != nullptr; }
    };

    struct AlignedWrapperKey
    {
        IRType* innerType;
        IRIntegerValue alignment;
        HashCode getHashCode() const
        {
            return combineHash(Slang::getHashCode(innerType), Slang::getHashCode(alignment));
        }
        bool operator==(const AlignedWrapperKey& other) const
        {
            return innerType == other.innerType && alignment == other.alignment;
        }
    };

    Dictionary<AlignedWrapperKey, AlignedWrapper> alignedWrappers;

    /// Return the wrapper struct `T_alignedN { T val; }` for `innerType` and `alignment`,
    /// creating it on first use so that all accesses with the same type and alignment
    /// share one struct declaration in the emitted code.
    AlignedWrapper getOrCreateAlignedWrapper(IRType* innerType, IRIntegerValue alignment)
    {
        auto key = AlignedWrapperKey{innerType, alignment};
        if (auto existingWrapper = alignedWrappers.tryGetValue(key))
            return *existingWrapper;

        IRBuilder builder(innerType);
        builder.setInsertAfter(innerType);

        AlignedWrapper wrapper;
        wrapper.type = builder.createStructType();
        StringBuilder nameSb;
        getTypeNameHint(nameSb, innerType);
        nameSb << "_aligned" << alignment;
        builder.addNameHintDecoration(wrapper.type, nameSb.getUnownedSlice());
        builder.addAlignmentDecoration(wrapper.type, alignment);

        wrapper.fieldKey = builder.createStructKey();
        builder.addNameHintDecoration(wrapper.fieldKey, toSlice("val"));
        builder.createStructField(wrapper.type, wrapper.fieldKey, innerType);

        alignedWrappers[key] = wrapper;
        return wrapper;
    }

    /// Return the aligned wrapper through which a load or store of `valueType` at `ptr`
    /// is rewritten, or an empty wrapper if the access stays as it is. `alignedAttr` is
    /// the `IRAlignedAttr` of the access, or null for an ordinary load or store.
    ///
    /// We rewrite only accesses through user pointers (`Ptr<T, _, AddressSpace.Device>`).
    /// Those point into device memory whose alignment the CUDA compiler cannot see,
    /// whereas the address of a local or `groupshared` variable has the alignment of a
    /// declaration the compiler already knows.
    ///
    /// We also require the wrapper to have exactly the size of `valueType`. `__align__(N)`
    /// rounds `sizeof` up to a multiple of `N`, so for `loadAligned<16>(p)` with
    /// `p : float*` the wrapper would be 16 bytes wide, and an access through it would
    /// touch the 12 bytes that follow the `float`. Such an access is left as an ordinary
    /// load or store, which is always correct because the alignment is only a hint.
    ///
    /// The size and alignment of `valueType` come from the CUDA layout rules, because
    /// they describe the type as the CUDA compiler lays it out. In particular, CUDA
    /// vector types such as `float4` are 16-byte aligned already, so a struct of
    /// `float4`s needs no wrapper for `loadAligned<16>`.
    AlignedWrapper tryGetAlignedWrapper(IRInst* ptr, IRType* valueType, IRAlignedAttr* alignedAttr)
    {
        if (!alignedAttr)
            return AlignedWrapper();

        auto ptrType = as<IRPtrType>(ptr->getDataType());
        if (!ptrType || ptrType->getAddressSpace() != AddressSpace::UserPointer)
            return AlignedWrapper();

        IRSizeAndAlignment layout;
        if (SLANG_FAILED(getSizeAndAlignment(
                targetProgram->getTargetReq(),
                IRTypeLayoutRules::getCUDA(),
                valueType,
                &layout)))
            return AlignedWrapper();

        // A type that is already aligned to `alignment` gains nothing from a wrapper.
        auto alignment = getIntVal(alignedAttr->getAlignment());
        if (layout.alignment >= alignment)
            return AlignedWrapper();

        if (layout.size == IRSizeAndAlignment::kIndeterminateSize || layout.size % alignment != 0)
            return AlignedWrapper();

        return getOrCreateAlignedWrapper(valueType, alignment);
    }

    /// Return `ptr` reinterpreted as a pointer to `wrapper.type`. The result keeps the
    /// access qualifier, address space and data layout of `ptr`, so that the wrapped
    /// access is classified (for example as immutable) exactly like the original one.
    IRInst* emitCastToAlignedWrapperPtr(
        IRBuilder& builder,
        IRInst* ptr,
        const AlignedWrapper& wrapper)
    {
        auto ptrType = cast<IRPtrType>(ptr->getDataType());
        return builder.emitBitCast(builder.getPtrType(wrapper.type, ptrType), ptr);
    }

    TargetProgram* targetProgram;

    IRFunc* createLoadFunc(IRBuilder& builder, IRType* valueType, IRParam*& outParam)
    {
        auto func = builder.createFunc();
        builder.addNameHintDecoration(func, toSlice("slang_ldg"));
        builder.setInsertInto(func);
        auto block = builder.emitBlock();
        auto ptrType = builder.getPtrType(valueType);
        builder.setInsertInto(block);
        outParam = builder.emitParam(ptrType);
        builder.addNameHintDecoration(outParam, toSlice("ptr"));
        func->setFullType(builder.getFuncType(ptrType, valueType));
        return func;
    }

    LoadMethod createLoadFuncForType(IRType* type)
    {
        IRBuilder builder(type);
        builder.setInsertAfter(type);
        switch (type->getOp())
        {
        case kIROp_FloatType:
        case kIROp_HalfType:
        case kIROp_DoubleType:
        case kIROp_Int8Type:
        case kIROp_Int16Type:
        case kIROp_IntType:
        case kIROp_Int64Type:
        case kIROp_IntPtrType:
        case kIROp_UInt8Type:
        case kIROp_UInt16Type:
        case kIROp_UIntType:
        case kIROp_UInt64Type:
        case kIROp_UIntPtrType:
        case kIROp_BoolType:
        case kIROp_CharType:
            return kIROp_CUDALDG;
        case kIROp_PtrType:
            {
                // `__ldg` has no pointer overload. A pointer is 64 bits on CUDA, so load its bits
                // through the 64-bit integer overload and cast them back to the pointer type.
                IRParam* ptrParam = nullptr;
                auto func = createLoadFunc(builder, type, ptrParam);
                auto bitsType = builder.getUInt64Type();
                auto bitsPtr = builder.emitBitCast(builder.getPtrType(bitsType), ptrParam);
                auto bits = builder.emitIntrinsicInst(bitsType, kIROp_CUDALDG, 1, &bitsPtr);
                builder.emitReturn(builder.emitBitCast(type, bits));
                return func;
            }
        case kIROp_VectorType:
            {
                // For vector types that has a direct mapping to CUDA __ldg,
                // use the instruction directly.
                auto vectorType = as<IRVectorType>(type);
                auto elementType = vectorType->getElementType();
                auto elementCount = getIntVal(vectorType->getElementCount());
                IRSizeAndAlignment elementSize;
                getNaturalSizeAndAlignment(
                    targetProgram->getTargetReq(),
                    elementType,
                    &elementSize);
                if (elementCount <= 2)
                    return kIROp_CUDALDG;
                else if (elementCount == 4)
                {
                    switch (elementType->getOp())
                    {
                    case kIROp_FloatType:
                    case kIROp_UIntType:
                    case kIROp_IntType:
                    case kIROp_Int8Type:
                    case kIROp_UInt8Type:
                    case kIROp_Int16Type:
                    case kIROp_UInt16Type:
                        return kIROp_CUDALDG;
                    }
                }
                // For other vector types, we need to generate a function to load its content.
                IRParam* ptrParam = nullptr;
                auto func = createLoadFunc(builder, type, ptrParam);
                List<IRInst*> args;
                for (UInt i = 0; i < (UInt)elementCount; i++)
                {
                    auto elementPtr = builder.emitElementAddress(
                        builder.getPtrType(elementType),
                        ptrParam,
                        builder.getIntValue(builder.getIntType(), i));
                    auto loadedElement =
                        builder.emitIntrinsicInst(elementType, kIROp_CUDALDG, 1, &elementPtr);
                    args.add(loadedElement);
                }
                auto result = builder.emitMakeVector(type, args);
                builder.emitReturn(result);
                return func;
            }
            break;
        case kIROp_MatrixType:
            {
                // For matrix types, we should generate a function to load its content by row or
                // column, depending on the layout.
                auto matrixType = as<IRMatrixType>(type);
                auto elementType = matrixType->getElementType();
                auto rowCount = getIntVal(matrixType->getRowCount());
                auto colCount = getIntVal(matrixType->getColumnCount());
                auto layout = (MatrixLayoutMode)getIntVal(matrixType->getLayout());
                IRParam* ptrParam = nullptr;
                auto func = createLoadFunc(builder, type, ptrParam);
                if (layout == kMatrixLayoutMode_ColumnMajor)
                {
                    // For column major matrix, we can load it by column (vector) directly.
                    auto vectorType = builder.getVectorType(elementType, rowCount);
                    auto vectorPtrType = builder.getPtrType(vectorType);
                    auto elementBasePtr = builder.emitBitCast(vectorPtrType, ptrParam);
                    List<IRInst*> args;
                    for (UInt i = 0; i < (UInt)colCount; i++)
                    {
                        auto colPtr = builder.emitGetOffsetPtr(
                            elementBasePtr,
                            builder.getIntValue(builder.getIntType(), i));
                        auto loadedCol = emitImmutableLoad(builder, colPtr);
                        args.add(loadedCol);
                    }
                    // Rearrange loaded vectors in row-major order.
                    List<IRInst*> elements;
                    for (UInt i = 0; i < (UInt)rowCount; i++)
                    {
                        for (UInt j = 0; j < (UInt)colCount; j++)
                        {
                            elements.add(builder.emitElementExtract(
                                elementType,
                                args[j],
                                builder.getIntValue(builder.getIntType(), i)));
                        }
                    }
                    auto result = builder.emitMakeMatrix(
                        type,
                        (UInt)elements.getCount(),
                        elements.getArrayView().getBuffer());
                    builder.emitReturn(result);
                    return func;
                }
                else
                {
                    // For row major matrix, we can load it by row (vector) directly.
                    auto vectorType = builder.getVectorType(elementType, colCount);
                    auto vectorPtrType = builder.getPtrType(vectorType);
                    auto elementBasePtr = builder.emitBitCast(vectorPtrType, ptrParam);
                    List<IRInst*> args;
                    for (UInt i = 0; i < (UInt)rowCount; i++)
                    {
                        auto rowPtr = builder.emitGetOffsetPtr(
                            elementBasePtr,
                            builder.getIntValue(builder.getIntType(), i));
                        auto loadedRow = emitImmutableLoad(builder, rowPtr);
                        args.add(loadedRow);
                    }
                    auto result =
                        builder.emitMakeMatrix(type, (UInt)args.getCount(), args.getBuffer());
                    builder.emitReturn(result);
                    return func;
                }
            }
            break;
        case kIROp_ArrayType:
            {
                // For array types, we need to generate a function to load its content by element.
                auto arrayType = as<IRArrayType>(type);
                auto elementType = arrayType->getElementType();
                auto elementCount = getIntVal(arrayType->getElementCount());
                IRParam* ptrParam = nullptr;
                auto func = createLoadFunc(builder, type, ptrParam);
                List<IRInst*> args;
                for (UInt i = 0; i < (UInt)elementCount; i++)
                {
                    auto elementPtr = builder.emitElementAddress(
                        builder.getPtrType(elementType),
                        ptrParam,
                        builder.getIntValue(builder.getIntType(), i));
                    auto loadedElement = emitImmutableLoad(builder, elementPtr);
                    if (!loadedElement)
                    {
                        func->removeAndDeallocate();
                        return LoadMethod();
                    }
                    args.add(loadedElement);
                }
                auto result = builder.emitMakeArray(type, (UInt)args.getCount(), args.getBuffer());
                builder.emitReturn(result);
                return func;
            }
        case kIROp_StructType:
            {
                // For struct types, we need to generate a function to load its content by field.
                auto structType = as<IRStructType>(type);
                IRParam* ptrParam = nullptr;
                auto func = createLoadFunc(builder, type, ptrParam);
                List<IRInst*> args;
                for (auto field : structType->getFields())
                {
                    auto fieldType = field->getFieldType();
                    auto fieldPtr = builder.emitFieldAddress(
                        builder.getPtrType(fieldType),
                        ptrParam,
                        field->getKey());
                    auto loadedField = emitImmutableLoad(builder, fieldPtr);
                    if (!loadedField)
                    {
                        func->removeAndDeallocate();
                        return LoadMethod();
                    }
                    args.add(loadedField);
                }
                auto result = builder.emitMakeStruct(type, args);
                builder.emitReturn(result);
                return func;
            }
        }
        return LoadMethod();
    }

    LoadMethod getOrCreateLoadFuncForType(IRType* type)
    {
        if (auto func = loadFuncs.tryGetValue(type))
            return *func;
        auto result = createLoadFuncForType(type);
        loadFuncs[type] = result;
        return result;
    }

    IRInst* emitImmutableLoad(IRBuilder& builder, IRInst* ptr)
    {
        IRType* valueType = tryGetPointedToType(&builder, ptr->getDataType());
        if (!valueType)
            return nullptr;
        auto loadFunc = getOrCreateLoadFuncForType(valueType);
        if (!loadFunc)
            return nullptr;
        return loadFunc.apply(builder, valueType, ptr);
    }

    void processInst(IRInst* inst)
    {
        // For every load instruction we see in the module, if the it is loading from
        // an immutable location, try to lower it into a series of __ldg calls.
        // We need to handle both ordinary loads and structured buffer loads.
        //
        // Loads and stores that carry an `IRAlignedAttr` are additionally rewritten to
        // access the memory through an aligned wrapper struct; see `AlignedWrapper`.
        // The rewritten access does not carry the `IRAlignedAttr` any more, because
        // from here on the alignment is a property of the wrapper type.
        //
        switch (inst->getOp())
        {
        case kIROp_Load:
            {
                auto load = as<IRLoad>(inst);
                auto ptr = load->getPtr();
                auto rootAddr = getRootAddr(ptr);
                // isAddressIntoCudaConstantParameterGroup must see the unpeeled `ptr`, not
                // `rootAddr`: `getRootAddr` doesn't peel BitCast/Reinterpret/PtrCast/
                // GetOffsetPtr, so passing `rootAddr` here could stop short of `globalParam`
                // and miss the exclusion.
                bool isImmutableLoad = !isAddressIntoCudaConstantParameterGroup(ptr) &&
                                       isPointerToImmutableLocation(rootAddr);
                auto wrapper =
                    tryGetAlignedWrapper(ptr, load->getDataType(), load->findAttr<IRAlignedAttr>());
                if (!isImmutableLoad && !wrapper)
                    break;

                IRBuilder builder(load);
                builder.setInsertBefore(load);

                // An aligned load from an immutable location composes both rewrites:
                // the `__ldg` lowering below sees the wrapper pointer and loads the
                // wrapper struct field by field.
                auto srcPtr = wrapper ? emitCastToAlignedWrapperPtr(builder, ptr, wrapper) : ptr;
                IRInst* newValue = isImmutableLoad ? emitImmutableLoad(builder, srcPtr) : nullptr;
                if (!newValue && wrapper)
                    newValue = builder.emitLoad(srcPtr);
                if (!newValue)
                    break;

                if (wrapper)
                    newValue = builder.emitFieldExtract(newValue, wrapper.fieldKey);
                load->replaceUsesWith(newValue);
                load->removeAndDeallocate();
            }
            break;
        case kIROp_Store:
            {
                auto store = as<IRStore>(inst);
                auto ptr = store->getPtr();
                auto val = store->getVal();
                auto wrapper =
                    tryGetAlignedWrapper(ptr, val->getDataType(), store->findAttr<IRAlignedAttr>());
                if (!wrapper)
                    break;

                IRBuilder builder(store);
                builder.setInsertBefore(store);

                auto dstPtr = emitCastToAlignedWrapperPtr(builder, ptr, wrapper);
                auto wrappedVal = builder.emitMakeStruct(wrapper.type, 1, &val);
                builder.emitStore(dstPtr, wrappedVal);
                store->removeAndDeallocate();
            }
            break;
        case kIROp_StructuredBufferLoad:
            {
                IRBuilder builder(inst);
                builder.setInsertBefore(inst);
                auto ptr = builder.emitRWStructuredBufferGetElementPtr(
                    inst->getOperand(0),
                    inst->getOperand(1));
                if (auto newLoad = emitImmutableLoad(builder, ptr))
                {
                    inst->replaceUsesWith(newLoad);
                    inst->removeAndDeallocate();
                }
                else
                {
                    // For some reason this load cannot be lowered, remove the ptr we just created.
                    ptr->removeAndDeallocate();
                }
            }
            break;
        case kIROp_CUDALDG:
            {
                // Does the load needs lowering? If so insert lowered loads.
                IRBuilder builder(inst);
                builder.setInsertBefore(inst);
                auto ptr = inst->getOperand(0);
                auto valueType = tryGetPointedToType(&builder, ptr->getDataType());
                if (!valueType)
                    break;
                auto loadFunc = getOrCreateLoadFuncForType(valueType);
                if (!loadFunc)
                    break;
                // If the type doesn't need further lowering, we don't need to do anything.
                if (loadFunc.kind == LoadMethodKind::Opcode && loadFunc.op == kIROp_CUDALDG)
                    break;
                auto newLoad = loadFunc.apply(builder, valueType, ptr);
                inst->replaceUsesWith(newLoad);
                inst->removeAndDeallocate();
            }
            break;
        }
    }

    void processModule()
    {
        processAllInsts([&](IRInst* inst) { processInst(inst); });
    }

    ImmutableBufferLoadLoweringContext(IRModule* inModule)
        : InstPassBase(inModule)
    {
    }
};

void lowerImmutableOrAlignedBufferLoadForCUDA(IRModule* module, TargetProgram* targetProgram)
{
    ImmutableBufferLoadLoweringContext context(module);
    context.targetProgram = targetProgram;
    context.processModule();
}

} // namespace Slang
