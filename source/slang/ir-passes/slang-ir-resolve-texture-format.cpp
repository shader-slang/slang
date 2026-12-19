// Give each global texture (or array of textures) the storage format it needs in its IR type.
// The format comes from the variable's `[format]` decoration when it has one; otherwise, when
// inference is on and the type's format is still unknown, it is inferred from the element type.
// The texture type is then rebuilt with that format, and the new type is propagated to the
// instructions whose types were derived from it.
#include "slang-ir-resolve-texture-format.h"

#include "slang/ir/slang-ir-clone.h"
#include "slang/ir/slang-ir-insts.h"

namespace Slang
{
static IRType* replaceImageElementType(IRInst* originalType, IRInst* newElementType)
{
    switch (originalType->getOp())
    {
    case kIROp_ArrayType:
    case kIROp_UnsizedArrayType:
    case kIROp_PtrType:
    case kIROp_OutParamType:
    case kIROp_RefParamType:
    case kIROp_BorrowInParamType:
    case kIROp_BorrowInOutParamType:
        {
            auto newInnerType =
                replaceImageElementType(originalType->getOperand(0), newElementType);
            if (newInnerType != originalType->getOperand(0))
            {
                IRBuilder builder(originalType);
                builder.setInsertBefore(originalType);
                IRCloneEnv cloneEnv;
                cloneEnv.mapOldValToNew.add(originalType->getOperand(0), newInnerType);
                return (IRType*)cloneInst(&cloneEnv, &builder, originalType);
            }
            return (IRType*)originalType;
        }

    default:
        if (as<IRResourceTypeBase>(originalType))
            return (IRType*)newElementType;
        return (IRType*)originalType;
    }
}

// Infer a storage format from a texture's element type, the same way
// `inferImageFormatFromTextureType` does for a declaration whose element type is concrete.
// A texture whose element type was a generic parameter at check time gets no `[format]`, so
// this runs once specialization has made the element type concrete.
static ImageFormat inferImageFormatFromElementType(IRType* elementType)
{
    IRIntegerValue vectorWidth = 1;
    if (auto vectorType = as<IRVectorType>(elementType))
    {
        auto elementCount = as<IRIntLit>(vectorType->getElementCount());
        if (!elementCount)
            return ImageFormat::unknown;
        vectorWidth = elementCount->getValue();
        elementType = vectorType->getElementType();
    }
    auto basicType = as<IRBasicType>(elementType);
    if (!basicType)
        return ImageFormat::unknown;

    // Formats for vector widths 1, 2 and 4; a width of 3 has no format.
    auto pick = [&](ImageFormat r, ImageFormat rg, ImageFormat rgba)
    {
        switch (vectorWidth)
        {
        case 1:
            return r;
        case 2:
            return rg;
        case 4:
            return rgba;
        default:
            return ImageFormat::unknown;
        }
    };
    switch (basicType->getBaseType())
    {
    case BaseType::UInt:
        return pick(ImageFormat::r32ui, ImageFormat::rg32ui, ImageFormat::rgba32ui);
    case BaseType::Int:
        return pick(ImageFormat::r32i, ImageFormat::rg32i, ImageFormat::rgba32i);
    case BaseType::UInt16:
        return pick(ImageFormat::r16ui, ImageFormat::rg16ui, ImageFormat::rgba16ui);
    case BaseType::Int16:
        return pick(ImageFormat::r16i, ImageFormat::rg16i, ImageFormat::rgba16i);
    case BaseType::UInt8:
        return pick(ImageFormat::r8ui, ImageFormat::rg8ui, ImageFormat::rgba8ui);
    case BaseType::Int8:
        return pick(ImageFormat::r8i, ImageFormat::rg8i, ImageFormat::rgba8i);
    case BaseType::Int64:
        return pick(ImageFormat::r64i, ImageFormat::unknown, ImageFormat::unknown);
    case BaseType::UInt64:
        return pick(ImageFormat::r64ui, ImageFormat::unknown, ImageFormat::unknown);
    case BaseType::Half:
        return pick(ImageFormat::r16f, ImageFormat::rg16f, ImageFormat::rgba16f);
    default:
        return ImageFormat::unknown;
    }
}

// Rebuild `textureInst`'s texture type with its resolved format and update the types of the
// instructions that use it. A `[format]` decoration wins. Without one, `inferFormat` lets an
// unknown format be inferred from the element type; otherwise nothing changes.
static void resolveTextureFormatForParameter(
    IRInst* textureInst,
    IRTextureTypeBase* textureType,
    bool inferFormat)
{
    ImageFormat format = (ImageFormat)(textureType->getFormat());
    auto decor = textureInst->findDecoration<IRFormatDecoration>();
    if (decor)
    {
        if (decor->getFormat() == (ImageFormat)textureType->getFormat())
            return;
        format = decor->getFormat();
    }
    else if (inferFormat && format == ImageFormat::unknown)
    {
        format = inferImageFormatFromElementType(textureType->getElementType());
    }
    else
    {
        return;
    }

    if (format != ImageFormat::unknown)
    {
        IRBuilder builder(textureInst->getModule());
        builder.setInsertBefore(textureInst);
        // The IR type token here is load-bearing: `IRTextureType`'s `format`
        // operand is declared `int` in `hlsl.meta.slang`, and the hoistable
        // texture-type cache keys on each operand's full type. A `uint`
        // constant would key distinctly from an `int` constant of the same
        // value and prevent dedup against the schema-built texture type.
        auto formatArg = builder.getIntValue(builder.getIntType(), IRIntegerValue(format));

        auto newType = builder.getTextureType(
            textureType->getElementType(),
            textureType->getShapeInst(),
            textureType->getIsArrayInst(),
            textureType->getIsMultisampleInst(),
            textureType->getSampleCountInst(),
            textureType->getAccessInst(),
            textureType->getIsShadowInst(),
            textureType->getIsCombinedInst(),
            formatArg);

        List<IRUse*> typeReplacementWorkList;
        HashSet<IRUse*> typeReplacementWorkListSet;

        auto newInstType = (IRType*)replaceImageElementType(textureInst->getFullType(), newType);
        textureInst->setFullType(newInstType);

        for (auto use = textureInst->firstUse; use; use = use->nextUse)
        {
            if (typeReplacementWorkListSet.add(use))
                typeReplacementWorkList.add(use);
        }

        // Update the types on dependent insts.
        for (Index i = 0; i < typeReplacementWorkList.getCount(); i++)
        {
            auto use = typeReplacementWorkList[i];
            auto user = use->getUser();
            switch (user->getOp())
            {
            case kIROp_GetElementPtr:
            case kIROp_GetElement:
            case kIROp_Load:
            case kIROp_Var:
                {
                    auto newUserType =
                        (IRType*)replaceImageElementType(user->getFullType(), newType);
                    if (newUserType != user->getFullType())
                    {
                        user->setFullType(newUserType);
                        for (auto u = user->firstUse; u; u = u->nextUse)
                        {
                            if (typeReplacementWorkListSet.add(u))
                                typeReplacementWorkList.add(u);
                        }
                    }
                    break;
                }
            case kIROp_Store:
                {
                    auto store = as<IRStore>(user);
                    if (use == store->getValUse())
                    {
                        auto ptr = store->getPtr();
                        auto newPtrType =
                            (IRType*)replaceImageElementType(ptr->getFullType(), newType);
                        if (newPtrType != ptr->getFullType())
                        {
                            ptr->setFullType(newPtrType);
                            for (auto u = ptr->firstUse; u; u = u->nextUse)
                            {
                                if (typeReplacementWorkListSet.add(u))
                                    typeReplacementWorkList.add(u);
                            }
                        }
                    }
                    break;
                }
            }
        }
    }
}

void resolveTextureFormat(IRModule* module, bool inferFormat)
{
    for (auto globalInst : module->getGlobalInsts())
    {
        if (as<IRTextureTypeBase>(globalInst->getDataType()))
        {
            resolveTextureFormatForParameter(
                globalInst,
                (IRTextureTypeBase*)globalInst->getDataType(),
                inferFormat);
        }
        else if (auto arrayType = as<IRArrayTypeBase>(globalInst->getDataType()))
        {
            if (as<IRTextureTypeBase>(arrayType->getElementType()))
            {
                resolveTextureFormatForParameter(
                    globalInst,
                    (IRTextureTypeBase*)arrayType->getElementType(),
                    inferFormat);
            }
        }
    }
}
} // namespace Slang
