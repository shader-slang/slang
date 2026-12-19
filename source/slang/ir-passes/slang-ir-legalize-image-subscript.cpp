#include "slang-ir-legalize-image-subscript.h"

#include "slang-ir-legalize-varying-params.h"
#include "slang-ir-specialize-address-space.h"
#include "slang/emission/slang-intrinsic-expand.h"
#include "slang/ir/slang-ir-clone.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"
#include "slang/layout-and-binding/slang-parameter-binding.h"
#include "slang/slang-rich-diagnostics.h"

namespace Slang
{
// Return true if `swizzledStore` assigns every component of a value of type `writtenType`
// exactly once, so the store replaces the whole value rather than part of it. The swizzle must
// name each of the value's channels once: `.xyzw = v` on a four-component `writtenType` does,
// and so does `.yx = v` on a two-component one — coverage is measured against `writtenType`'s
// own channel count.
static bool doesSwizzleAssignEveryComponent(IRSwizzledStore* swizzledStore, IRType* writtenType)
{
    const UInt componentCount = UInt(getIRVectorElementSize(writtenType));
    if (swizzledStore->getElementCount() != componentCount)
        return false;
    UInt writtenComponentMask = 0;
    for (UInt i = 0; i < componentCount; i++)
    {
        auto index = cast<IRIntLit>(swizzledStore->getElementIndex(i));
        writtenComponentMask |= UInt(1) << UInt(index->getValue());
    }
    return writtenComponentMask == (UInt(1) << componentCount) - 1;
}

/// Return `loadedTexel` with the component that the runtime `index` selects replaced by
/// `storedValue`.
///
/// Consider `t[coord][channel] = v` with `channel` read from a cbuffer: the texel is rebuilt one
/// component at a time, taking the stored value on the selected component and the loaded texel
/// on every other component. Only the image element type's own `componentCount` components can be
/// selected; the remaining lanes of the texel type are padding and keep the loaded texel's
/// values, so a runtime index that falls in the padding range (or is otherwise out of range)
/// changes nothing. That graceful no-op applies to runtime indices only, because an out-of-range
/// constant index stays on the swizzle path and fails at emission. On Metal, GLSL and SPIR-V the
/// texel type is always 4-wide, so the padding lanes are the texel's lanes past the image
/// element count; on CUDA the texel type is the image's own element type, so there are no padding
/// lanes.
static IRInst* emitTexelWithComponentReplaced(
    IRBuilder& builder,
    IRType* texelType,
    IRType* componentType,
    IRInst* loadedTexel,
    IRInst* storedValue,
    IRInst* index,
    UInt componentCount)
{
    // The element type of a texture is not width-constrained when it reaches here — a
    // `RWTexture2D<vector<float, 8>>` type-checks, and the validator that rejects such widths runs
    // after this pass — so the rebuild grows past the inline capacity of a fixed `Array` and needs
    // a growable list.
    const UInt texelComponentCount = UInt(getIRVectorElementSize(texelType));
    SLANG_RELEASE_ASSERT(texelComponentCount >= componentCount);
    ShortList<IRInst*> components;
    for (UInt component = 0; component < componentCount; component++)
    {
        auto oldComponent = builder.emitElementExtract(loadedTexel, component);
        // The component constant takes the index's own integer type, so the comparison stays
        // between same-typed operands with no inserted cast.
        auto componentValue = builder.getIntValue(index->getDataType(), component);
        auto isTargetComponent = builder.emitEql(index, componentValue);
        IRInst* selectArgs[] = {isTargetComponent, storedValue, oldComponent};
        components.add(builder.emitIntrinsicInst(componentType, kIROp_Select, 3, selectArgs));
    }
    for (UInt component = componentCount; component < texelComponentCount; component++)
    {
        components.add(builder.emitElementExtract(loadedTexel, component));
    }
    return builder.emitMakeVector(
        texelType,
        components.getCount(),
        components.getArrayView().getBuffer());
}

// Report a write through a texture subscript that we cannot spell on CUDA, at the store. We
// spell CUDA surface accesses only for the shapes `getCUDASurfaceDimensionCount` accepts, and a
// `_convert` access only when `CUDASurfaceAccessInfo::isConversionAvailable` holds; a multisampled
// texture is reported by `legalizeStore`. A reported error makes `linkAndOptimizeIR` fail before
// emission, so `CUDASourceEmitter::_emitSurfaceAccess` only receives accesses it can spell and
// asserts that it does.
static void diagnoseUnavailableCUDASurfaceAccess(
    IRInst* image,
    IRTextureType* textureType,
    bool readsTexel,
    IRInst* storeInst,
    DiagnosticSink* sink)
{
    if (getCUDASurfaceDimensionCount(textureType->GetBaseShape()) == 0)
    {
        sink->diagnose(Diagnostics::CudaSurfaceShapeUnsupported{.location = storeInst->sourceLoc});
        return;
    }

    // Only the read of a read-modify-write can lack a conversion — converting writes exist
    // for every element the prelude instantiates, and writes of other elements are left to
    // fail in the CUDA toolchain, as `getCUDASurfaceAccessInfo` documents — so there
    // is no write-side check to make.
    const CUDASurfaceAccessInfo access = getCUDASurfaceAccessInfo(image, /*isWrite=*/false);
    if (readsTexel && !access.isConversionAvailable)
    {
        sink->diagnose(Diagnostics::CudaSurfaceFormatConversionUnavailable{
            .location = storeInst->sourceLoc,
        });
    }
}

void legalizeStore(
    TargetRequest* target,
    IRBuilder& builder,
    IRInst* storeInst,
    DiagnosticSink* sink)
{
    SLANG_ASSERT(storeInst);

    builder.setInsertBefore(storeInst);
    IRBuilderSourceLocRAII sourceLocationScope(&builder, storeInst->sourceLoc);
    // A texel is a scalar or a vector, so the store's address is the subscript itself or a
    // `getElementPtr` of one of its components.
    auto getElementPtr = as<IRGetElementPtr>(storeInst->getOperand(0));
    IRImageSubscript* imageSubscript = as<IRImageSubscript>(
        getElementPtr ? getElementPtr->getOperand(0) : storeInst->getOperand(0));
    SLANG_RELEASE_ASSERT(imageSubscript);
    SLANG_ASSERT(imageSubscript->getImage());
    IRTextureType* textureType = as<IRTextureType>(imageSubscript->getImage()->getFullType());
    SLANG_ASSERT(textureType);
    auto imageElementType = cast<IRPtrTypeBase>(imageSubscript->getDataType())->getValueType();
    // A CUDA `surf*read<T>`/`surf*write<T>` accesses exactly `sizeof(T)` bytes, so on CUDA the
    // texel keeps the texture's own element type.
    IRType* texelType = imageElementType;
    if (!isCUDATarget(target))
    {
        // Metal, GLSL and SPIR-V image loads and stores always operate on 4-component texels.
        texelType = builder.getVectorType(getIRVectorBaseType(imageElementType), 4);
    }
    IRType* coordType = imageSubscript->getCoord()->getDataType();
    int coordVectorSize = getIRVectorElementSize(coordType);

    bool seperateArrayCoord =
        (isMetalTarget(target) && textureType->isArray());     // seperate array param
    bool seperateSampleCoord = (textureType->isMultisample()); // seperate sample param

    // For Metal this is the primary diagnostic for a multisampled write. On CUDA the entry-point
    // capability check normally rejects it earlier, and this diagnostic is the backstop for
    // compilations that suppress capability diagnostics, so the emitter never receives a
    // multisample it cannot spell.
    if (textureType->isMultisample() &&
        (isMetalTarget(target) || isCUDATarget(target) || isCPUTarget(target)))
    {
        sink->diagnose(Diagnostics::MultiSampledTextureDoesNotAllowWrites{
            .target = target->getTarget(),
            .location = imageSubscript->getImage()->sourceLoc,
        });
    }

    // A store keeps the texel's other components, and so reads the texel first, unless it writes
    // every component of the image op's texel: a plain `store` to the subscript, or a swizzle that
    // assigns every component of `texelType`. On Metal, GLSL and SPIR-V, `t[i].yx = v` on an
    // `RWTexture2D<float2>` still reads the texel, so that the backing format's other channels
    // survive.
    auto swizzledStore = as<IRSwizzledStore>(storeInst);
    bool readsTexel = (bool)getElementPtr;
    if (swizzledStore)
    {
        readsTexel = !doesSwizzleAssignEveryComponent(swizzledStore, texelType);
    }

    if (isCUDATarget(target))
    {
        diagnoseUnavailableCUDASurfaceAccess(
            imageSubscript->getImage(),
            textureType,
            readsTexel,
            storeInst,
            sink);
    }

    IRType* indexingType = builder.getIntType();
    if (isMetalTarget(target))
        indexingType = builder.getUIntType();

    if (coordVectorSize != 1)
    {
        coordType = builder.getVectorType(
            indexingType,
            builder.getIntValue(builder.getIntType(), coordVectorSize));
    }
    else
    {
        coordType = indexingType;
    }

    auto legalizedCoord = imageSubscript->getCoord();
    if (coordType != imageSubscript->getCoord()->getDataType())
    {
        legalizedCoord = builder.emitCast(coordType, legalizedCoord);
    }

    const Index kCoordParamIndex = 1;
    const Index kValueParamIndex = 2;

    ShortList<IRInst*> loadParams;
    loadParams.reserveOverflowBuffer(4);
    loadParams.add(imageSubscript->getImage()); // image
    loadParams.add(legalizedCoord);             // coord

    ShortList<IRInst*> storeParams;
    storeParams.reserveOverflowBuffer(5);
    storeParams.add(imageSubscript->getImage()); // image
    storeParams.add(legalizedCoord);             // coord
    storeParams.add(nullptr);                    // value

    if (seperateArrayCoord)
    {

        UInt paramIndexToFetch = coordVectorSize - 1;

        auto seperatedParam =
            builder.emitSwizzle(indexingType, legalizedCoord, 1, &paramIndexToFetch);
        loadParams.add(seperatedParam);
        storeParams.add(seperatedParam);

        coordVectorSize -= 1;
        ShortList<UInt> paramToFetch;
        paramToFetch.reserveOverflowBuffer(coordVectorSize);
        for (int i = 0; i < coordVectorSize; i++)
        {
            paramToFetch.add(i);
        }
        auto newCoord = builder.emitSwizzle(
            builder.getVectorType(
                indexingType,
                builder.getIntValue(builder.getIntType(), coordVectorSize)),
            legalizedCoord,
            coordVectorSize,
            paramToFetch.getArrayView().getBuffer());
        storeParams[kCoordParamIndex] = newCoord;
        loadParams[kCoordParamIndex] = newCoord;
    }
    if (seperateSampleCoord)
    {
        loadParams.add(imageSubscript->getSampleCoord());
        storeParams.add(imageSubscript->getSampleCoord());
    }

    IRInst* newTexel = nullptr;
    if (readsTexel)
    {
        auto originalTexel = builder.emitImageLoad(texelType, loadParams);
        if (swizzledStore)
        {
            SLANG_ASSERT(imageElementType->getOp() == kIROp_VectorType);
            Array<IRInst*, 4> indices;
            for (UInt i = 0; i < swizzledStore->getElementCount(); i++)
            {
                indices.add(swizzledStore->getElementIndex(i));
            }
            newTexel = builder.emitSwizzleSet(
                texelType,
                originalTexel,
                swizzledStore->getSource(),
                swizzledStore->getElementCount(),
                indices.getBuffer());
        }
        else
        {
            auto index = getElementPtr->getIndex();
            auto storedValue = storeInst->getOperand(1);
            // The swizzle below requires a compile-time-constant component index; a runtime
            // index instead rebuilds the texel with per-component selects.
            if (as<IRIntLit>(index))
            {
                newTexel = builder.emitSwizzleSet(texelType, originalTexel, storedValue, 1, &index);
            }
            else
            {
                SLANG_RELEASE_ASSERT(imageElementType->getOp() == kIROp_VectorType);
                newTexel = emitTexelWithComponentReplaced(
                    builder,
                    texelType,
                    getIRVectorBaseType(imageElementType),
                    originalTexel,
                    storedValue,
                    index,
                    UInt(getIRVectorElementSize(imageElementType)));
            }
        }
    }
    else
    {
        if (swizzledStore)
        {
            // The swizzle names every component of the texel, so the store writes the swizzled
            // source directly. The value it writes is the source with each component `c` taken
            // from the position the swizzle assigns to `c`: for `t[i].yzwx = v`, that is
            // `v.wxyz`.
            const UInt componentCount = swizzledStore->getElementCount();
            SLANG_ASSERT(componentCount <= 4);
            UInt sourceIndexOfComponent[4] = {};
            bool isIdentity = true;
            for (UInt i = 0; i < componentCount; i++)
            {
                auto component =
                    UInt(cast<IRIntLit>(swizzledStore->getElementIndex(i))->getValue());
                SLANG_ASSERT(component < componentCount);
                sourceIndexOfComponent[component] = i;
                isIdentity = isIdentity && component == i;
            }
            if (isIdentity)
            {
                newTexel = swizzledStore->getSource();
            }
            else
            {
                newTexel = builder.emitSwizzle(
                    texelType,
                    swizzledStore->getSource(),
                    componentCount,
                    sourceIndexOfComponent);
            }
        }
        else
        {
            newTexel = storeInst->getOperand(1);
        }
        if (getIRVectorElementSize(imageElementType) != getIRVectorElementSize(texelType))
        {
            newTexel = builder.emitVectorReshape(texelType, newTexel);
        }
    }

    storeParams[kValueParamIndex] = newTexel;
    auto imageStore = builder.emitImageStore(builder.getVoidType(), storeParams);
    storeInst->replaceUsesWith(imageStore);
    storeInst->removeAndDeallocate();
    if (!imageSubscript->hasUses())
    {
        imageSubscript->removeAndDeallocate();
    }
}

void legalizeImageSubscript(IRModule* module, TargetRequest* target, DiagnosticSink* sink)
{
    IRBuilder builder(module);
    for (auto globalInst : module->getModuleInst()->getChildren())
    {
        auto func = as<IRFunc>(globalInst);
        if (!func)
            continue;
        for (auto block : func->getBlocks())
        {
            auto inst = block->getFirstInst();
            IRInst* next;
            for (; inst; inst = next)
            {
                next = inst->getNextInst();
                switch (inst->getOp())
                {
                case kIROp_Store:
                case kIROp_SwizzledStore:
                    if (as<IRImageSubscript>(getRootAddr(inst->getOperand(0))))
                        legalizeStore(target, builder, inst, sink);
                    continue;
                }
            }
        }
    }
}
} // namespace Slang
