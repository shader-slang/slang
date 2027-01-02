#include "slang/emission/slang-emit-llvm.h"

#include "compiler-core/slang-artifact-associated-impl.h"
#include "compiler-core/slang-artifact-desc-util.h"
#include "compiler-core/slang-slice-allocator.h"
#include "core/slang-char-util.h"
#include "core/slang-func-ptr.h"
#include "core/slang-io.h"
#include "core/slang-type-text-util.h"
#include "slang-llvm/slang-llvm-builder.h"
#include "slang-rt/slang-rt-c-library.h"
#include "slang/ir-passes/slang-ir-lower-buffer-element-type.h"
#include "slang/ir-passes/slang-ir-lower-native-calling-convention.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-layout.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/slang-rich-diagnostics.h"

using namespace slang;

// This file converts a Slang IR module into LLVM IR, optionally optimizing it
// and generating object code. LLVM's IRBuilder is used through our own COM
// interface ILLVMBuilder; see `slang-llvm-builder.h` for more context on what
// that is and why.
//
// One overarching design choice is that all memory-related LLVM instructions
// (e.g. getelementptr and alloca) are emitted with byte arrays (with proper
// alignment annotations) instead of their actual types. There are two reasons
// for this:
//
// 1. LLVM is undergoing a transition to a more type-agnostic form:
//    https://www.npopov.com/2025/01/05/This-year-in-LLVM-2024.html#ptradd
//    In short, there is no longer any reason to specify the real type to
//    getelementptr; LLVM already canonicalizes it to use `i8` and byte offsets
//    anyway, and the type-based getelementptr itself may be removed in a
//    future version.
//
// 2. This allows us to entirely ignore LLVM's ideas of how structs are laid
//    out in memory. We can fully control the memory layout of our own structs
//    with no limitations from LLVM, which is great, because we already have
//    IRTypeLayoutRules.
//
// Furthermore, struct and array types are only passed around as pointers to
// memory in stack. That's because using aggregate types in values is
// "officially" discouraged:
// https://llvm.org/docs/Frontend/PerformanceTips.html#avoid-creating-values-of-aggregate-type
//
// With these design choices, only global struct/array constants need to be
// given an actual aggregate type in LLVM. So they build the type on-demand in
// `maybeEmitConstant`.
//
// So, Slang types are translated to LLVM in three ways:
//
// * Value types: types as they appear in SSA values. Value types are not
//   observable through memory (LLVMTypeTranslator::getValueType())
//
// * Storage types: types for values observable through memory. The only context
//   where these exist are global constants.
//
// * Debug types: types for debug metadata. They allow debuggers to show
//   human-readable type names and contents of variables.
//   (LLVMTypeTranslator::getDebugType())
//
// Outside of global constants, aggregates like structs and arrays in Slang IR
// never actually become concrete types in LLVM IR.

namespace Slang
{

// This function attempts to find names associated with a variable or function.
// `linkageName` is the name actually used as a symbol in object code and LLVM
// IR, while `prettyName` is shown to the user in a debugger.
static bool maybeGetName(CharSlice* linkageNameOut, CharSlice* prettyNameOut, IRInst* irInst)
{
    *linkageNameOut = CharSlice();
    *prettyNameOut = CharSlice();

    UnownedStringSlice linkageName;
    UnownedStringSlice prettyName;
    if (auto externCppDecoration = irInst->findDecoration<IRExternCppDecoration>())
    {
        linkageName = externCppDecoration->getName();
    }
    else if (auto linkageDecoration = irInst->findDecoration<IRLinkageDecoration>())
    {
        linkageName = linkageDecoration->getMangledName();
    }

    if (auto nameDecor = irInst->findDecoration<IRNameHintDecoration>())
    {
        prettyName = nameDecor->getName();
    }

    // If we don't have a pretty name or a linkage name, use the other one for
    // both.
    if (prettyName.getLength() == 0)
        prettyName = linkageName;
    else if (linkageName.getLength() == 0)
        linkageName = prettyName;

    if (prettyName.getLength() == 0 || linkageName.getLength() == 0)
        return false;

    *linkageNameOut = CharSlice(linkageName.begin(), linkageName.getLength());
    *prettyNameOut = CharSlice(prettyName.begin(), prettyName.getLength());
    return true;
}

bool doesTargetRequireLinkingWithCRT(CodeGenTarget target)
{
    switch (target)
    {
    case CodeGenTarget::HostExecutable:
    case CodeGenTarget::HostSharedLibrary:
        // The compiler links these images itself. Where `slang-rt` provides the functions of
        // the C library, it links a freestanding image, whose object code defines the entry
        // point. On the other platforms, the C library of the system starts the image.
        return !SLANG_RT_HAS_C_LIBRARY;
    default:
        // The compiler does not link the code of any other target: object code goes into a
        // link of the user, and the JIT loads its code into the running process. That code
        // refers to the functions of the C library by name, and it registers its global
        // constructors for the startup code of a CRT or for the JIT to run.
        return true;
    }
}

UnownedStringSlice getLLVMFreestandingImageEntryPointName()
{
    return toSlice("__slang_image_entry");
}

static bool isPtrVolatile(IRInst* value)
{
    if (auto memoryQualifier = value->findDecoration<IRMemoryQualifierSetDecoration>())
    {
        if (memoryQualifier->getMemoryQualifierBit() & MemoryQualifierSetModifier::Flags::kVolatile)
        {
            return true;
        }
    }
    return false;
}

static bool isSigned(IRInst* value)
{
    IRType* elementType = getVectorOrCoopMatrixElementType(value->getDataType());
    return isSignedType(elementType);
}

// Tries to determine a debug location for a given inst. E.g. if given a struct,
// it'll first try to check if it has explicit debug location information, and
// if not, it'll give the module's beginning at least.
static void findDebugLocation(
    const Dictionary<IRInst*, LLVMDebugNode*>& instToDebugLLVM,
    IRInst* inst,
    LLVMDebugNode*& file,
    int& line)
{
    if (!inst || inst->getOp() == kIROp_ModuleInst)
    {
        file = nullptr;
        line = 0;
    }
    else if (auto debugLocation = inst->findDecoration<IRDebugLocationDecoration>())
    {
        file = instToDebugLLVM.getValue(debugLocation->getSource());
        line = int(getIntVal(debugLocation->getLine()));
    }
    else
        findDebugLocation(instToDebugLLVM, inst->getParent(), file, line);
}

static CharSlice getStringLitAsSlice(IRInst* inst)
{
    auto source = as<IRStringLit>(inst)->getStringSlice();
    return CharSlice(source.begin(), source.getLength());
}

// This class helps with converting types from Slang IR to LLVM IR. It can
// create types for two different contexts:
//
// * getValueType(): creates types which appear in SSA values and are not
//   observable through memory.
//
// * getDebugType(): "pretty" types with correct offset annotations so that
//   debuggers can show the contents of variables.
//
class LLVMTypeTranslator
{
private:
    ILLVMBuilder* builder;
    TargetRequest* targetReq;
    const Dictionary<IRInst*, LLVMDebugNode*>* instToDebugLLVM;

    Dictionary<IRType*, LLVMType*> valueTypeMap;
    Dictionary<IRTypeLayoutRules*, Dictionary<IRType*, LLVMDebugNode*>> debugTypeMap;

public:
    Dictionary<LLVMDebugNode*, LLVMDebugNode*> forwardDeclaredDebugTypes;

    LLVMTypeTranslator(
        ILLVMBuilder* builder,
        TargetRequest* targetReq,
        const Dictionary<IRInst*, LLVMDebugNode*>& instToDebugLLVM)
        : builder(builder), targetReq(targetReq), instToDebugLLVM(&instToDebugLLVM)
    {
    }

    int getTypeBits(IRType* type)
    {
        type = (IRType*)unwrapAttributedType(type);
        switch (type->getOp())
        {
        case kIROp_BoolType:
            return 1;
        case kIROp_Int8Type:
        case kIROp_UInt8Type:
            return 8;
        case kIROp_Int16Type:
        case kIROp_UInt16Type:
        case kIROp_HalfType:
            return 16;
        case kIROp_IntType:
        case kIROp_UIntType:
        case kIROp_FloatType:
            return 32;
        case kIROp_Int64Type:
        case kIROp_UInt64Type:
        case kIROp_DoubleType:
            return 64;

        case kIROp_IntPtrType:
        case kIROp_UIntPtrType:
        case kIROp_PtrType:
            return builder->getPointerSizeInBits();

        default:
            SLANG_UNIMPLEMENTED_X("Unexpected type in getTypeBits!");
        }
    }

    // Returns the type that a value of `type` has in the signature of a function that follows
    // the C calling convention. Such a function takes and returns a struct or an array as a
    // value of an LLVM aggregate type, which LLVM places in registers, where a Slang function
    // passes a pointer to it.
    LLVMType* getNativeValueType(IRType* type)
    {
        type = (IRType*)unwrapAttributedType(type);
        switch (type->getOp())
        {
        case kIROp_ArrayType:
            {
                auto arrayType = static_cast<IRArrayType*>(type);
                return builder->getArrayType(
                    getNativeValueType(arrayType->getElementType()),
                    getIntVal(arrayType->getElementCount()));
            }
        case kIROp_StructType:
            {
                List<LLVMType*> fieldTypes;
                for (auto field : static_cast<IRStructType*>(type)->getFields())
                    fieldTypes.add(getNativeValueType(field->getFieldType()));
                return builder->getStructType(Slice(fieldTypes.begin(), fieldTypes.getCount()));
            }
        default:
            return getValueType(type);
        }
    }

    LLVMType* getFuncType(IRFuncType* funcType)
    {
        if (funcType->findAttr<IRNativeCallingConventionAttr>())
        {
            // `lowerNativeCallingConvention` has rewritten the signature to what the C
            // calling convention passes, so each type stands for itself.
            List<LLVMType*> nativeParamTypes;
            for (UInt i = 0; i < funcType->getParamCount(); ++i)
                nativeParamTypes.add(getNativeValueType(funcType->getParamType(i)));
            return builder->getFunctionType(
                getNativeValueType(funcType->getResultType()),
                Slice(nativeParamTypes.begin(), nativeParamTypes.getCount()));
        }

        List<LLVMType*> paramTypes;
        for (UInt i = 0; i < funcType->getParamCount(); ++i)
        {
            IRType* paramType = funcType->getParamType(i);
            paramTypes.add(getValueType(paramType));
        }

        auto resultType = funcType->getResultType();
        auto llvmReturnType = getValueType(resultType);

        // If attempting to return an aggregate, turn it into an extra
        // output parameter that is passed with a pointer.
        if (isAggregateType(resultType))
        {
            paramTypes.add(builder->getPointerType());
            llvmReturnType = builder->getVoidType();
        }

        return builder->getFunctionType(
            llvmReturnType,
            Slice(paramTypes.begin(), paramTypes.getCount()));
    }

    // Returns the type you must use for passing around SSA values in LLVM IR.
    LLVMType* getValueType(IRType* type)
    {
        if (valueTypeMap.containsKey(type))
            return valueTypeMap.getValue(type);

        LLVMType* llvmType = nullptr;

        switch (type->getOp())
        {
        case kIROp_VoidType:
            llvmType = builder->getVoidType();
            break;

        case kIROp_HalfType:
        case kIROp_FloatType:
        case kIROp_DoubleType:
            llvmType = builder->getFloatType(getTypeBits(type));
            break;

        case kIROp_BoolType:
        case kIROp_Int8Type:
        case kIROp_UInt8Type:
        case kIROp_Int16Type:
        case kIROp_UInt16Type:
        case kIROp_IntType:
        case kIROp_UIntType:
        case kIROp_Int64Type:
        case kIROp_UInt64Type:
        case kIROp_IntPtrType:
        case kIROp_UIntPtrType:
            llvmType = builder->getIntType(getTypeBits(type));
            break;

        case kIROp_RateQualifiedType:
            llvmType = getValueType(as<IRRateQualifiedType>(type)->getValueType());
            break;

        case kIROp_AttributedType:
            // An attribute records a semantic property of the type (`unorm`,
            // `snorm`, `no_diff`) and never a change to its representation, so
            // the value is emitted as its base type. A `unorm float` loaded
            // from a texture or read out of a structured buffer reaches here
            // with the attribute still attached; every other backend unwraps it
            // the same way (see the `kIROp_AttributedType` cases in
            // slang-emit-spirv.cpp, slang-emit-c-like.cpp and
            // slang-emit-wgsl.cpp).
            llvmType = getValueType(as<IRAttributedType>(type)->getBaseType());
            break;

        case kIROp_PtrType:
        case kIROp_NativePtrType:
        case kIROp_StringType:
        case kIROp_NativeStringType:
        case kIROp_RawPointerType:
        case kIROp_OutParamType:
        case kIROp_RefParamType:
        case kIROp_BorrowInOutParamType:
        case kIROp_BorrowInParamType:
        case kIROp_ArrayType: // Arrays are passed as pointers in SSA values
        case kIROp_UnsizedArrayType:
        case kIROp_StructType: // Structs are passed as pointers in SSA values
        case kIROp_FuncType:
            // LLVM only has opaque pointers now, so everything that lowers as
            // a pointer is just that same opaque pointer.
            llvmType = builder->getPointerType();
            break;

        case kIROp_VectorType:
            {
                auto vecType = static_cast<IRVectorType*>(type);
                LLVMType* elemType = getValueType(vecType->getElementType());
                auto elemCount = int(getIntVal(vecType->getElementCount()));
                llvmType = builder->getVectorType(elemCount, elemType);
            }
            break;
        // TODO: atomics
        default:
            // Matrices and CoopVectors & CoopMatrices are already lowered into
            // something else before this LLVM emitter runs, and won't be
            // present.
            SLANG_UNEXPECTED("Unsupported type for LLVM target!");
            break;
        }

        valueTypeMap[type] = llvmType;
        return llvmType;
    }

    LLVMDebugNode* getDebugFuncType(IRFuncType* funcType, IRTypeLayoutRules* rules)
    {
        List<LLVMDebugNode*> params;
        for (UInt i = 0; i < funcType->getParamCount(); ++i)
        {
            IRType* paramType = funcType->getParamType(i);
            params.add(getDebugType(paramType, rules));
        }

        return builder->getDebugFunctionType(
            getDebugType(funcType->getResultType(), rules),
            Slice(params.begin(), params.getCount()));
    }

    LLVMDebugNode* getDebugType(IRType* type, IRTypeLayoutRules* rules)
    {
        {
            auto& types = debugTypeMap[rules];
            if (types.containsKey(type))
                return types.getValue(type);
        }

        LLVMDebugNode* llvmType = nullptr;
        switch (type->getOp())
        {
        case kIROp_VoidType:
            llvmType = builder->getDebugVoidType();
            break;
        case kIROp_HalfType:
            llvmType = builder->getDebugFloatType("half", 16);
            break;
        case kIROp_FloatType:
            llvmType = builder->getDebugFloatType("float", 32);
            break;
        case kIROp_DoubleType:
            llvmType = builder->getDebugFloatType("double", 64);
            break;
        case kIROp_BoolType:
            llvmType = builder->getDebugIntType("bool", false, 1);
            break;
        case kIROp_Int8Type:
            llvmType = builder->getDebugIntType("int8_t", true, 8);
            break;
        case kIROp_UInt8Type:
            llvmType = builder->getDebugIntType("uint8_t", false, 8);
            break;
        case kIROp_Int16Type:
            llvmType = builder->getDebugIntType("int16_t", true, 16);
            break;
        case kIROp_UInt16Type:
            llvmType = builder->getDebugIntType("uint16_t", false, 16);
            break;
        case kIROp_IntType:
            llvmType = builder->getDebugIntType("int", true, 32);
            break;
        case kIROp_UIntType:
            llvmType = builder->getDebugIntType("uint", false, 32);
            break;
        case kIROp_Int64Type:
            llvmType = builder->getDebugIntType("int64_t", true, 64);
            break;
        case kIROp_UInt64Type:
            llvmType = builder->getDebugIntType("uint64_t", false, 64);
            break;
        case kIROp_IntPtrType:
            llvmType = builder->getDebugIntType("intptr_t", true, builder->getPointerSizeInBits());
            break;
        case kIROp_UIntPtrType:
            llvmType =
                builder->getDebugIntType("uintptr_t", false, builder->getPointerSizeInBits());
            break;

        case kIROp_PtrType:
            {
                auto ptr = as<IRPtrType>(type);
                llvmType = builder->getDebugPointerType(getDebugType(ptr->getValueType(), rules));
            }
            break;

        case kIROp_NativePtrType:
        case kIROp_RawPointerType:
        case kIROp_FuncType:
            llvmType = builder->getDebugPointerType(nullptr);
            break;

        case kIROp_StringType:
        case kIROp_NativeStringType:
            llvmType = builder->getDebugStringType();
            break;

        case kIROp_OutParamType:
        case kIROp_RefParamType:
        case kIROp_BorrowInOutParamType:
        case kIROp_BorrowInParamType:
            {
                auto ptr = as<IRPtrTypeBase>(type);
                llvmType = builder->getDebugReferenceType(getDebugType(ptr->getValueType(), rules));
            }
            break;

        case kIROp_VectorType:
            {
                auto vecType = static_cast<IRVectorType*>(type);
                auto elemCount = getIntVal(vecType->getElementCount());
                LLVMDebugNode* elemType = getDebugType(vecType->getElementType(), rules);
                IRSizeAndAlignment sizeAndAlignment = getSizeAndAlignment(vecType, rules);
                llvmType = builder->getDebugVectorType(
                    sizeAndAlignment.size,
                    sizeAndAlignment.alignment,
                    elemCount,
                    elemType);
            }
            break;

        case kIROp_UnsizedArrayType:
        case kIROp_ArrayType:
            {
                auto arrayType = static_cast<IRArrayTypeBase*>(type);
                LLVMDebugNode* elemType = getDebugType(arrayType->getElementType(), rules);
                auto irElemCount = arrayType->getElementCount();
                auto elemCount = irElemCount ? getIntVal(irElemCount) : 0;

                IRSizeAndAlignment sizeAndAlignment = getSizeAndAlignment(arrayType, rules);
                sizeAndAlignment.size = align(sizeAndAlignment.size, sizeAndAlignment.alignment);

                llvmType = builder->getDebugArrayType(
                    sizeAndAlignment.size,
                    sizeAndAlignment.alignment,
                    elemCount,
                    elemType);
            }
            break;

        case kIROp_StructType:
            {
                auto structType = static_cast<IRStructType*>(type);

                IRSizeAndAlignment sizeAndAlignment = getSizeAndAlignment(structType, rules);

                LLVMDebugNode* file;
                int line;
                findDebugLocation(*instToDebugLLVM, structType, file, line);

                CharSlice linkageName, prettyName;
                maybeGetName(&linkageName, &prettyName, type);

                LLVMDebugNode* forwardDeclaredType = nullptr;
                {
                    // We forward-declare the type itself initially, so that
                    // self-referential structs get some useful debug data as
                    // well. These get replaced later with the final type.
                    auto& types = debugTypeMap[rules];
                    forwardDeclaredType =
                        builder->getDebugForwardDeclareType(prettyName, file, line);
                    types[type] = forwardDeclaredType;
                }

                List<LLVMDebugNode*> types;
                for (auto field : structType->getFields())
                {
                    auto fieldType = field->getFieldType();
                    if (as<IRVoidType>(fieldType))
                        continue;
                    LLVMDebugNode* debugType = getDebugType(fieldType, rules);

                    IRSizeAndAlignment fieldSizeAndAlignment =
                        getSizeAndAlignment(field->getFieldType(), rules);
                    IRIntegerValue offset = getOffset(field, rules);

                    IRStructKey* key = field->getKey();
                    CharSlice fieldLinkageName, fieldPrettyName;
                    maybeGetName(&fieldLinkageName, &fieldPrettyName, key);

                    types.add(builder->getDebugStructField(
                        debugType,
                        fieldPrettyName,
                        offset,
                        fieldSizeAndAlignment.size,
                        fieldSizeAndAlignment.alignment,
                        file,
                        line));
                }
                sizeAndAlignment.size = align(sizeAndAlignment.size, sizeAndAlignment.alignment);

                llvmType = builder->getDebugStructType(
                    Slice(types.begin(), types.getCount()),
                    prettyName,
                    sizeAndAlignment.size,
                    sizeAndAlignment.alignment,
                    file,
                    line);
                forwardDeclaredDebugTypes[forwardDeclaredType] = llvmType;
            }
            break;

        case kIROp_RateQualifiedType:
            llvmType = getDebugType(as<IRRateQualifiedType>(type)->getValueType(), rules);
            break;

        default:
            {
                CharSlice linkageName, prettyName;
                maybeGetName(&linkageName, &prettyName, type);
                llvmType = builder->getDebugFallbackType(prettyName);
            }
            break;
        }

        {
            auto& types = debugTypeMap[rules];
            types[type] = llvmType;
        }
        return llvmType;
    }

    // Use this instead of the regular Slang::getOffset(), it handles
    // legalized resource types correctly.
    IRIntegerValue getOffset(IRStructField* field, IRTypeLayoutRules* rules)
    {
        IRIntegerValue offset = 0;
        Slang::getOffset(targetReq, rules, field, &offset);
        return offset;
    }

    // Use this instead of the regular Slang::getSizeAndAlignment(), it handles
    // legalized resource types correctly.
    IRSizeAndAlignment getSizeAndAlignment(IRType* type, IRTypeLayoutRules* rules)
    {
        IRSizeAndAlignment sizeAlignment;
        Slang::getSizeAndAlignment(targetReq, rules, type, &sizeAlignment);
        return sizeAlignment;
    }

    // Returns true for any type that translates into an aggregate type in LLVM.
    bool isAggregateType(IRType* type)
    {
        // An attributed type classifies as whatever it wraps -- the attribute is a semantic
        // marker, so `unorm S` is as much an aggregate as `S`. Unwrapped here rather than at
        // the six call sites, because one that forgot would put an aggregate on the scalar
        // load/store/return path and miscompile silently.
        type = (IRType*)unwrapAttributedType(type);
        switch (type->getOp())
        {
        case kIROp_ArrayType:
        case kIROp_UnsizedArrayType:
        case kIROp_StructType:
            return true;
        default:
            return false;
        }
    }

    UInt getVectorAlignedCount(IRVectorType* vecType, IRTypeLayoutRules* rules)
    {
        auto elemCount = getIntVal(vecType->getElementCount());
        IRSizeAndAlignment elementAlignment;
        Slang::getSizeAndAlignment(targetReq, rules, vecType->getElementType(), &elementAlignment);
        IRSizeAndAlignment vectorAlignment =
            rules->getVectorSizeAndAlignment(elementAlignment, elemCount);

        return align(vectorAlignment.size, vectorAlignment.alignment) / elementAlignment.size;
    }

    // Checks if an array type would be incorrectly padded if translated to LLVM
    // naively.
    //
    // The problematic situation occurs when there is a Slang array type T[...]
    // where T is a type that gets laid out so that its size is less than its
    // stride in the given layout rules.
    //
    // LLVM is heavily influenced by C/C++, which enforce that the size of a
    // type is always rounded up to its alignment, so that the size and stride
    // are always identical, and an LLVM array type bakes in this behavior.
    //
    // The transformation we use to work around this is to translate problematic
    // Slang array types into:
    //
    // struct
    // {
    //     paddedElemType init[count-1];
    //     unpaddedElemType last;
    // };
    //
    // This change to the LLVM representation of the type doesn't create
    // problems for logic that indexes into an array, because we use untyped
    // pointers and explicit offsets rather than relying on type-based
    // getElementPtr operations. The only place where we need to consider this
    // layout detail (other than lowering the type itself) is when emitting
    // constants in `maybeEmitConstants`, as that's the only place where
    // aggregate types (like arrays) actually need to be present in the emitted
    // IR.
    bool needsArrayTypePaddingWorkaround(IRArrayTypeBase* arrayType, IRTypeLayoutRules* rules)
    {
        auto irElemCount = arrayType->getElementCount();
        auto elemCount = int(getIntVal(irElemCount));
        IRSizeAndAlignment sizeAndAlignment =
            getSizeAndAlignment(arrayType->getElementType(), rules);

        bool elementIsPaddedToAlignment =
            sizeAndAlignment.size == align(sizeAndAlignment.size, sizeAndAlignment.alignment);
        return elemCount != 0 && !elementIsPaddedToAlignment;
    }
};

struct LLVMEmitter
{
    CodeGenContext* codeGenContext;

    // If true, we should emit LLVM debug info. If false, all debug-related
    // members are uninitialized and unused.
    bool debug = false;

    ComPtr<ILLVMBuilder> builder;
    std::unique_ptr<LLVMTypeTranslator> types;

    // Changes the behaviour when encountering a global instruction. If false,
    // they're emitted as global variables. Otherwise, we'll try to inline them.
    bool inlineGlobalInstructions = false;

    // These layout rules are used for pointers using the DefaultDataLayout as
    // well as stack variables.
    IRTypeLayoutRules* defaultPointerRules = nullptr;

    // The LLVM value class is closest to Slang's IRInst, as it can represent
    // constants, instructions and functions, whereas llvm::Instruction only
    // handles instructions.
    Dictionary<IRInst*, LLVMInst*> mapInstToLLVM;

    // Global instructions that have been promoted into global variables. That
    // happens when they get referenced. Later on, constructors for these must
    // be generated.
    Dictionary<IRInst*, LLVMInst*> deferredGlobalInsts;

    // The results of the calls at module scope that can have an effect and that
    // the global constructor has emitted. Such a call runs once, so every user
    // inside the constructor takes its result from here.
    Dictionary<IRInst*, LLVMInst*> globalConstructorCallResults;

    // Map of debug instructions to LLVM debug nodes.
    Dictionary<IRInst*, LLVMDebugNode*> instToDebugLLVM;

    // Used to skip some instructions whose value is derived from DebugVar.
    HashSet<IRInst*> debugInsts;

    bool debugInlinedScope = false;
    UInt uniqueIDCounter = 0;

    // Cached, because it's used so often.
    LLVMType* int32Type = nullptr;
    LLVMType* int64Type = nullptr;

    // Whether the `slang-llvm` library that we loaded has `createLLVMBuilder_V4`. Its builder then
    // exports functions and implements the methods that `ILLVMBuilder` has gained since version 3.
    bool builderHasVersion4 = false;

    // List of global variables whose initializers could not be emitted as
    // constants. They need to be initialized during runtime.
    List<IRGlobalVar*> deferredGlobalVars;

    // The function that runs the initializers of `deferredGlobalInsts` and
    // `deferredGlobalVars`. `emitGlobalInstructionCtor` sets it, and it stays null when the
    // module has no such initializer. The entry point of a freestanding image calls the
    // function, so `processModule` emits that entry point after the constructor.
    LLVMInst* globalConstructor = nullptr;

    // Stack allocations are done in the function header block. They must be
    // done in the first block, because LLVM is bad at hoisting allocas from
    // loops, leading into stack overflows if a long-running loop has local
    // variables.
    LLVMInst* stackHeaderBlock = nullptr;

    // This is stored so that we can get back to inserting into the current
    // block after inserting allocas into the header block.
    LLVMInst* currentBlock = nullptr;

    struct ConstantInfo
    {
        // Includes trailing padding
        LLVMInst* padded = nullptr;

        // Excludes trailing padding
        LLVMInst* unpadded = nullptr;

        LLVMInst* get(bool withTrailingPadding) { return withTrailingPadding ? padded : unpadded; }

        ConstantInfo& operator=(LLVMInst* constant)
        {
            padded = unpadded = constant;
            return *this;
        }
    };
    Dictionary<IRInst*, ConstantInfo> constantMap;

    // Used to add code in in front of return in a function. If it returns
    // nullptr, the LLVM return instruction is generated "normally". Otherwise,
    // it's expected that you generated it in this function.
    using FuncEpilogueCallback = Slang::Func<LLVMInst*, IRReturn*>;

    SlangResult init(CodeGenContext* context, bool useJIT = false)
    {
        codeGenContext = context;

        ISlangSharedLibrary* library = codeGenContext->getSession()->getOrLoadSlangLLVM();
        if (!library)
        {
            codeGenContext->getSink()->diagnose(Diagnostics::UnableToGenerateCodeForTarget{
                .target = TypeTextUtil::getCompileTargetName(
                    SlangCompileTarget(codeGenContext->getTargetFormat()))});
            return SLANG_FAIL;
        }

        using BuilderFunc = SlangResult (*)(
            const SlangUUID& intfGuid,
            Slang::ILLVMBuilder** out,
            Slang::LLVMBuilderOptions options,
            Slang::IArtifact** outErrorArtifact);

        // A shared library needs its exported functions marked as exports, and a freestanding
        // image needs symbol aliases that map the C library functions that its object code refers
        // to, such as `memcpy`, to the implementations that `slang-rt` exports. Only a
        // `slang-llvm` library that has `createLLVMBuilder_V4` supports the two, so these two
        // kinds of image require that function. Every other target can do with version 3, so a
        // developer build can keep using the prebuilt `slang-llvm` of an older release.
        const CodeGenTarget target = codeGenContext->getTargetFormat();
        const bool needsVersion4 =
            target == CodeGenTarget::HostSharedLibrary || !doesTargetRequireLinkingWithCRT(target);
        const char* builderFuncName =
            needsVersion4 ? "createLLVMBuilder_V4" : "createLLVMBuilder_V3";

        // Every version creates the same builder, so we take version 4 wherever the library has
        // it. A library without it still serves the code that needs none of the methods of that
        // version; `checkBuilderVersion` reports the code that needs one before we emit it.
        auto builderFunc = (BuilderFunc)library->findFuncByName("createLLVMBuilder_V4");
        builderHasVersion4 = builderFunc != nullptr;
        if (!builderFunc && !needsVersion4)
            builderFunc = (BuilderFunc)library->findFuncByName(builderFuncName);
        if (!builderFunc)
        {
            // The library is of another version than this compiler, and the diagnostic says so.
            StringBuilder neededBy;
            neededBy << "target '"
                     << TypeTextUtil::getCompileTargetName(
                            SlangCompileTarget(codeGenContext->getTargetFormat()))
                     << "'";
            codeGenContext->getSink()->diagnose(Diagnostics::SlangLlvmLibraryLacksBuilder{
                .functionName = builderFuncName,
                .neededBy = neededBy.produceString()});
            return SLANG_FAIL;
        }

        auto targetTripleOption =
            getOptions().getStringOption(CompilerOptionName::LLVMTargetTriple).getUnownedSlice();
        auto cpuOption =
            getOptions().getStringOption(CompilerOptionName::LLVMCPU).getUnownedSlice();
        if (cpuOption.getLength() == 0)
            cpuOption = UnownedStringSlice("generic");
        auto featOption =
            getOptions().getStringOption(CompilerOptionName::LLVMFeatures).getUnownedSlice();

        StringBuilder sb;
        getOptions().writeCommandLineArgs(codeGenContext->getSession(), sb);
        auto params = sb.toString();

        // The builder labels the artifact that it generates with the target. For an executable
        // or a shared library, it generates the object code that the linker makes the image from.
        CodeGenTarget builderTarget = codeGenContext->getTargetFormat();
        if (builderTarget == CodeGenTarget::HostExecutable ||
            builderTarget == CodeGenTarget::HostSharedLibrary)
            builderTarget = CodeGenTarget::HostObjectCode;

        LLVMBuilderOptions builderOpt;
        builderOpt.target = asExternal(builderTarget);
        builderOpt.targetTriple = CharSlice();
        // For JIT, we must always use the host target triple
        if (!useJIT)
            builderOpt.targetTriple =
                CharSlice(targetTripleOption.begin(), targetTripleOption.getLength());
        builderOpt.cpu = CharSlice(cpuOption.begin(), cpuOption.getLength());
        builderOpt.features = CharSlice(featOption.begin(), featOption.getLength());
        builderOpt.debugCommandLineArgs = CharSlice(params.begin(), params.getLength());
        builderOpt.debugLevel = (SlangDebugInfoLevel)getOptions().getDebugInfoLevel();
        builderOpt.optLevel = (SlangOptimizationLevel)getOptions().getOptimizationLevel();
        builderOpt.fp32DenormalMode = (SlangFpDenormalMode)getOptions().getDenormalModeFp32();
        builderOpt.fp64DenormalMode = (SlangFpDenormalMode)getOptions().getDenormalModeFp64();
        builderOpt.fpMode = (SlangFloatingPointMode)getOptions().getFloatingPointMode();

        List<TerminatedCharSlice> llvmArguments;
        List<String> downstreamArgs = getOptions().getDownstreamArgs("llvm");
        for (const auto& arg : downstreamArgs)
            llvmArguments.add(TerminatedCharSlice(arg.getBuffer()));
        builderOpt.llvmArguments = Slice(llvmArguments.begin(), llvmArguments.getCount());
        builderOpt.verifyModule =
            getOptions().getBoolOption(CompilerOptionName::ValidateWithDownstreamCompiler);

        ComPtr<IArtifact> errorArtifact;
        SLANG_RETURN_ON_FAIL(builderFunc(
            ILLVMBuilder::getTypeGuid(),
            builder.writeRef(),
            builderOpt,
            errorArtifact.writeRef()));

        if (errorArtifact)
        {
            diagnoseBuilderError(errorArtifact);
            return SLANG_FAIL;
        }

        debug = getOptions().getDebugInfoLevel() != DebugInfoLevel::None;

        types.reset(
            new LLVMTypeTranslator(builder, codeGenContext->getTargetReq(), instToDebugLLVM));

        int32Type = builder->getIntType(32);
        int64Type = builder->getIntType(64);
        return SLANG_OK;
    }

    DiagnosticSink* getSink() { return codeGenContext->getSink(); }

    // Reports the diagnostics of an error artifact that the LLVM builder returned.
    void diagnoseBuilderError(IArtifact* errorArtifact)
    {
        auto diagnostics = findAssociatedRepresentation<IArtifactDiagnostics>(errorArtifact);
        if (!diagnostics)
            return;
        for (Int i = 0; i < diagnostics->getCount(); ++i)
        {
            auto diag = diagnostics->getAt(i);
            getSink()->diagnoseRaw(Severity(diag->severity), diag->text);
        }
    }

    // Reports the error that the LLVM builder returned when it generated the output. A failed
    // builder call, for example one that the LLVM verifier makes fail with
    // `-validate-with-downstream-compiler`, returns an artifact that has the diagnostics instead
    // of the output.
    SlangResult checkBuilderResult(SlangResult result, IArtifact* artifact)
    {
        if (SLANG_SUCCEEDED(result))
            return result;
        if (artifact)
            diagnoseBuilderError(artifact);
        return result;
    }

    CompilerOptionSet& getOptions() { return codeGenContext->getTargetProgram()->getOptionSet(); }

    // Emits zero padding as much as needed to make curSize == targetSize.
    UInt emitPaddingConstant(List<LLVMInst*>& fields, UInt& curSize, UInt targetSize)
    {
        SLANG_ASSERT(curSize <= targetSize);

        if (curSize < targetSize)
        {
            UInt bytes = targetSize - curSize;
            curSize = targetSize;

            auto zero = builder->getConstantInt(builder->getIntType(8), 0);
            auto zeros = List<LLVMInst*>::makeRepeated(zero, bytes);
            fields.add(builder->getConstantArray(Slice(zeros.begin(), zeros.getCount())));

            return bytes;
        }
        return 0;
    }

    // Tries to emit the given value as a constant, but may return nullptr if
    // that is not possible.
    LLVMInst* maybeEmitConstant(
        IRInst* inst,
        bool inAggregate = false,
        bool withTrailingPadding = true)
    {
        if (constantMap.containsKey(inst) && !inAggregate)
            return constantMap.getValue(inst).get(withTrailingPadding);

        ConstantInfo llvmConstant;
        switch (inst->getOp())
        {
        case kIROp_IntLit:
        case kIROp_BoolLit:
            {
                auto litInst = static_cast<IRConstant*>(inst);
                IRBasicType* type = as<IRBasicType>(inst->getDataType());
                if (type)
                    llvmConstant =
                        builder->getConstantInt(types->getValueType(type), litInst->value.intVal);
                break;
            }

        case kIROp_FloatLit:
            {
                auto litInst = static_cast<IRConstant*>(inst);
                IRBasicType* type = as<IRBasicType>(inst->getDataType());
                if (type)
                    llvmConstant = builder->getConstantFloat(
                        types->getValueType(type),
                        litInst->value.floatVal);
            }
            break;

        case kIROp_StringLit:
            llvmConstant = builder->getConstantString(getStringLitAsSlice(inst));
            break;

        case kIROp_PtrLit:
            {
                auto ptrLit = static_cast<IRPtrLit*>(inst);
                llvmConstant = builder->getConstantPtr((uintptr_t)ptrLit->getValue());
            }
            break;
        case kIROp_Func:
            // The address of a function is a constant, which the virtual table of a COM
            // interface holds.
            llvmConstant = ensureFuncDecl(as<IRFunc>(inst));
            break;
        case kIROp_MakeVector:
            {
                List<LLVMInst*> values;
                for (UInt aa = 0; aa < inst->getOperandCount(); ++aa)
                {
                    auto partInst = inst->getOperand(aa);
                    auto constVal = maybeEmitConstant(partInst, inAggregate);
                    if (!constVal)
                        return nullptr;
                    if (auto subvectorType = as<IRVectorType>(partInst->getDataType()))
                    {
                        auto elemCount = getIntVal(subvectorType->getElementCount());
                        for (IRIntegerValue j = 0; j < elemCount; ++j)
                            values.add(builder->getConstantExtractElement(constVal, int(j)));
                    }
                    else
                        values.add(constVal);
                }

                auto vectorType = as<IRVectorType>(inst->getDataType());

                // So apparently, at least autodiff can generate MakeVectors
                // which actually just make a float. Interesting.
                if (!vectorType)
                {
                    llvmConstant = values[0];
                    break;
                }

                if (inAggregate)
                {
                    // To remove padding and alignment requirements from the
                    // vector, lower it as an array.
                    auto elemType = types->getValueType(vectorType->getElementType());
                    llvmConstant =
                        builder->getConstantArray(Slice(values.begin(), values.getCount()));

                    Int alignedCount =
                        Int(types->getVectorAlignedCount(vectorType, defaultPointerRules));
                    if (alignedCount != values.getCount())
                    {
                        // Fill padding with poison, nobody should use it in
                        // computations.
                        while (values.getCount() < alignedCount)
                            values.add(builder->getPoison(elemType));
                        llvmConstant.padded =
                            builder->getConstantArray(Slice(values.begin(), values.getCount()));
                    }
                }
                else
                {
                    llvmConstant =
                        builder->getConstantVector(Slice(values.begin(), values.getCount()));
                }
            }
            break;
        case kIROp_MakeVectorFromScalar:
            {
                auto vectorType = cast<IRVectorType>(inst->getDataType());
                int elemCount = int(getIntVal(vectorType->getElementCount()));
                LLVMInst* value = maybeEmitConstant(inst->getOperand(0), inAggregate);
                if (!value)
                    return nullptr;

                if (inAggregate)
                {
                    auto elemType = types->getValueType(vectorType->getElementType());
                    auto values = List<LLVMInst*>::makeRepeated(value, elemCount);
                    llvmConstant =
                        builder->getConstantArray(Slice(values.begin(), values.getCount()));

                    Int alignedCount =
                        Int(types->getVectorAlignedCount(vectorType, defaultPointerRules));
                    if (alignedCount != values.getCount())
                    {
                        while (values.getCount() < alignedCount)
                            values.add(builder->getPoison(elemType));

                        llvmConstant.padded =
                            builder->getConstantArray(Slice(values.begin(), values.getCount()));
                    }
                }
                else
                {
                    llvmConstant = builder->getConstantVector(value, elemCount);
                }
            }
            break;
        case kIROp_MakeArray:
            {
                auto arrayType = cast<IRArrayTypeBase>(inst->getDataType());
                List<LLVMInst*> values;

                for (UInt aa = 0; aa < inst->getOperandCount(); ++aa)
                {
                    auto constVal = maybeEmitConstant(inst->getOperand(aa), true, true);
                    if (!constVal)
                        return nullptr;
                    values.add(constVal);
                }

                llvmConstant = builder->getConstantArray(Slice(values.begin(), values.getCount()));

                if (types->needsArrayTypePaddingWorkaround(arrayType, defaultPointerRules))
                {
                    auto lastPart = maybeEmitConstant(
                        inst->getOperand(inst->getOperandCount() - 1),
                        true,
                        false);

                    auto initPart =
                        builder->getConstantArray(Slice(values.begin(), values.getCount() - 1));

                    // This should be a struct for the workaround.
                    LLVMInst* fields[2] = {initPart, lastPart};
                    llvmConstant.unpadded = builder->getConstantStruct(Slice(fields, 2));
                }
            }
            break;
        case kIROp_MakeStruct:
            {
                auto structType = cast<IRStructType>(inst->getDataType());

                UInt llvmSize = 0;
                IRSizeAndAlignment sizeAndAlignment =
                    types->getSizeAndAlignment(structType, defaultPointerRules);

                List<LLVMInst*> values;
                auto field = structType->getFields().begin();
                for (UInt aa = 0; aa < inst->getOperandCount(); ++aa, ++field)
                {
                    auto constVal = maybeEmitConstant(inst->getOperand(aa), true, false);
                    if (!constVal)
                        return nullptr;

                    IRIntegerValue offset = types->getOffset(*field, defaultPointerRules);
                    // Insert padding until we're at the requested offset.
                    emitPaddingConstant(values, llvmSize, offset);

                    values.add(constVal);
                    llvmSize += builder->getStoreSizeOf(constVal);
                }

                llvmConstant.unpadded =
                    builder->getConstantStruct(Slice<LLVMInst*>(values.begin(), values.getCount()));

                emitPaddingConstant(values, llvmSize, sizeAndAlignment.getStride());

                llvmConstant.padded =
                    builder->getConstantStruct(Slice<LLVMInst*>(values.begin(), values.getCount()));
            }
            break;
        default:
            break;
        }

        if ((llvmConstant.padded || llvmConstant.unpadded) && !inAggregate)
            constantMap[inst] = llvmConstant;
        return llvmConstant.get(withTrailingPadding);
    }


    // Finds the value of an instruction that has already been emitted, OR
    // creates the value if it's a constant. Also, if inlineGlobalInstructions
    // is set, this will inline such instructions as needed.
    LLVMInst* findValue(IRInst* inst)
    {
        if (mapInstToLLVM.containsKey(inst))
            return mapInstToLLVM.getValue(inst);

        bool globalInstruction = inst->getParent()->getOp() == kIROp_ModuleInst;

        auto op = inst->getOp();

        // Check first if the instruction is a constant expression. If so, we
        // need not consider any other means of finding its value.
        LLVMInst* constVal = nullptr;
        if (op != kIROp_MakeArray && op != kIROp_MakeStruct)
        {
            // kIROp_MakeArray & kIROp_MakeStruct are intentionally omitted
            // here; they must not be emitted as values in any other context
            // than global vars. `emitGlobalVarDecl` and
            // `emitGlobalInstructionCtor` handle that part.
            constVal = maybeEmitConstant(inst);
        }

        LLVMInst* llvmValue = nullptr;
        if (constVal)
        {
            llvmValue = constVal;
        }
        else if (op == kIROp_VoidLit)
        {
            return nullptr;
        }
        else if (op == kIROp_Specialize)
        {
            auto s = as<IRSpecialize>(inst);
            auto g = s->getBase();
            auto e = "Specialize instruction remains in IR for LLVM emit, is something "
                     "undefined?\n" +
                     dumpIRToString(g);
            SLANG_UNEXPECTED(e.getBuffer());
        }
        else if (globalInstruction)
        {
            // A call at module scope is the initializer of a constant. If the call can have an
            // effect, it runs once, and the global constructor computes its result. A call
            // without an effect is handled like the other instructions at module scope: unless
            // its type is an aggregate, it is computed where the constant is used. It then
            // reads the global variables as they are at that use, and not as they are at the
            // start of the global constructor, where the initializer of no global variable has
            // run. The C-like emitters split the calls by effect in the same way
            // (`CLikeSourceEmitter::getFoldPolicy`).
            const bool runsOnce = op == kIROp_Call && inst->mightHaveSideEffects();
            if (inlineGlobalInstructions)
            {
                if (!runsOnce)
                    return emitLLVMInstruction(inst);

                // Inside the global constructor, every user of the call takes the one result.
                LLVMInst* callResult = nullptr;
                if (!globalConstructorCallResults.tryGetValue(inst, callResult))
                {
                    callResult = emitLLVMInstruction(inst);
                    globalConstructorCallResults[inst] = callResult;
                }
                return callResult;
            }

            // We also inline everything else that is not an aggregate, as they're
            // generally unproblematic to inline.
            auto type = inst->getDataType();
            if (!runsOnce && !types->isAggregateType(type))
                return emitLLVMInstruction(inst);

            // This is a non-constant global instruction getting referenced. So,
            // we generate a global variable for it (if we don't have one yet)
            // and report this incident.
            IRSizeAndAlignment sizeAndAlignment =
                types->getSizeAndAlignment(type, defaultPointerRules);
            if (deferredGlobalInsts.containsKey(inst))
            {
                llvmValue = deferredGlobalInsts.getValue(inst);
            }
            else
            {
                llvmValue = builder->declareGlobalVariable(
                    sizeAndAlignment.size,
                    sizeAndAlignment.alignment,
                    false);
                deferredGlobalInsts[inst] = llvmValue;
            }

            // Global variables are pointers to the actual data. If the type
            // is not an aggregate, we need to load to get the value.
            // Aggregates are passed around as pointers so they don't need
            // to be loaded. `emitLoad` also converts the value from its form in memory: a
            // `bool` is a byte there, and an `i1` as a value.
            if (!types->isAggregateType(type))
                llvmValue = emitLoad(llvmValue, type, defaultPointerRules);

            // Don't cache result if the emitted instruction was
            // deferred, we'll need to be able to generate the inlined
            // version later!
            return llvmValue;
        }
        else
        {
            SLANG_UNEXPECTED("Unsupported value type for LLVM target, or referring to an "
                             "instruction that hasn't been emitted yet!");
        }

        SLANG_ASSERT(llvmValue);

        if (llvmValue)
            mapInstToLLVM[inst] = llvmValue;
        return llvmValue;
    }

    // Allocates stack memory for given type, aligned to at least `minAlignment`
    // bytes. Returns a pointer to the start of that memory.
    LLVMInst* emitStackVariable(IRType* type, IRIntegerValue minAlignment = 1)
    {
        IRSizeAndAlignment sizeAlignment = types->getSizeAndAlignment(type, defaultPointerRules);

        // All allocas should occur in the first block:
        // https://llvm.org/docs/Frontend/PerformanceTips.html#use-of-allocas
        builder->insertIntoBlock(stackHeaderBlock);

        LLVMInst* alloca = builder->emitAlloca(
            sizeAlignment.getStride(),
            Math::Max(IRIntegerValue(sizeAlignment.alignment), minAlignment));

        builder->insertIntoBlock(currentBlock);
        return alloca;
    }

    // Computes an offset with `indexInst` based on `llvmPtr`. `indexInst` need
    // not be constant.
    LLVMInst* emitArrayGetElementPtr(
        LLVMInst* llvmPtr,
        LLVMInst* indexInst,
        IRType* elemType,
        IRTypeLayoutRules* rules)
    {
        IRSizeAndAlignment sizeAndAlignment = types->getSizeAndAlignment(elemType, rules);
        return builder->emitGetElementPtr(llvmPtr, sizeAndAlignment.getStride(), indexInst);
    }

    // Computes a pointer to a struct field.
    LLVMInst* emitStructGetElementPtr(
        LLVMInst* llvmPtr,
        IRStructField* field,
        IRTypeLayoutRules* rules)
    {
        IRIntegerValue offset = types->getOffset(field, rules);
        return builder->emitGetElementPtr(
            llvmPtr,
            1,
            builder->getConstantInt(builder->getIntType(32), offset));
    }

    // Copies data from a pointer to another, taking layout differences into
    // account.
    LLVMInst* crossLayoutMemCpy(
        LLVMInst* dstPtr,
        LLVMInst* srcPtr,
        IRType* type,
        IRTypeLayoutRules* dstLayout,
        IRTypeLayoutRules* srcLayout,
        bool isVolatile)
    {
        IRSizeAndAlignment dstSizeAlignment = types->getSizeAndAlignment(type, dstLayout);
        IRSizeAndAlignment srcSizeAlignment = types->getSizeAndAlignment(type, srcLayout);

        auto minSize = std::min(dstSizeAlignment.size, srcSizeAlignment.size);

        type = (IRType*)unwrapAttributedType(type);
        switch (type->getOp())
        {
        case kIROp_ArrayType:
            {
                auto arrayType = as<IRArrayTypeBase>(type);
                auto elemType = arrayType->getElementType();
                auto irElemCount = arrayType->getElementCount();
                auto elemCount = getIntVal(irElemCount);

                LLVMInst* last = nullptr;
                for (int elem = 0; elem < elemCount; ++elem)
                {
                    auto dstElemPtr = emitArrayGetElementPtr(
                        dstPtr,
                        builder->getConstantInt(builder->getIntType(32), elem),
                        elemType,
                        dstLayout);
                    auto srcElemPtr = emitArrayGetElementPtr(
                        srcPtr,
                        builder->getConstantInt(builder->getIntType(32), elem),
                        elemType,
                        srcLayout);
                    last = crossLayoutMemCpy(
                        dstElemPtr,
                        srcElemPtr,
                        elemType,
                        dstLayout,
                        srcLayout,
                        isVolatile);
                }
                return last;
            }
        case kIROp_StructType:
            {
                auto structType = as<IRStructType>(type);

                LLVMInst* last = nullptr;
                for (auto field : structType->getFields())
                {
                    auto fieldType = field->getFieldType();
                    if (as<IRVoidType>(fieldType))
                        continue;

                    auto dstElemPtr = emitStructGetElementPtr(dstPtr, field, dstLayout);
                    auto srcElemPtr = emitStructGetElementPtr(srcPtr, field, srcLayout);

                    last = crossLayoutMemCpy(
                        dstElemPtr,
                        srcElemPtr,
                        fieldType,
                        dstLayout,
                        srcLayout,
                        isVolatile);
                }
                return last;
            }
        default:
            // Assume that there are no substantial layout differences (aside
            // from trailing padding, which is skipped via minSize), so copying
            // is safe.
            return builder->emitCopy(
                dstPtr,
                dstSizeAlignment.alignment,
                srcPtr,
                srcSizeAlignment.alignment,
                minSize,
                isVolatile);
        }
    }

    // llvmVal must be using `getValueType(valType)`. It will be stored in
    // llvmPtr. Returns the store instruction.
    LLVMInst* emitStore(
        LLVMInst* llvmPtr,
        LLVMInst* llvmVal,
        IRType* valType,
        IRTypeLayoutRules* rules,
        bool isVolatile = false)
    {
        IRSizeAndAlignment sizeAlignment = types->getSizeAndAlignment(valType, rules);
        valType = (IRType*)unwrapAttributedType(valType);
        switch (valType->getOp())
        {
        case kIROp_BoolType:
            {
                // Booleans are i1 in values, but something larger in memory.
                auto storageType = builder->getIntType(int(sizeAlignment.size * 8));
                auto expanded = builder->emitIntResize(llvmVal, storageType);
                return builder->emitStore(expanded, llvmPtr, sizeAlignment.alignment, isVolatile);
            }
            break;
        case kIROp_ArrayType:
        case kIROp_StructType:
            // Arrays and struct values are always represented with an alloca
            // pointer.
            if (rules == defaultPointerRules)
            {
                // Equal memory layout, so we can just memcpy.
                return builder->emitCopy(
                    llvmPtr,
                    sizeAlignment.alignment,
                    llvmVal,
                    sizeAlignment.alignment,
                    sizeAlignment.size,
                    isVolatile);
            }
            else
            {
                return crossLayoutMemCpy(
                    llvmPtr,
                    llvmVal,
                    valType,
                    rules,
                    defaultPointerRules,
                    isVolatile);
            }
        default:
            return builder->emitStore(llvmVal, llvmPtr, sizeAlignment.alignment, isVolatile);
        }
    }

    // Returns the loaded data using `getValueType(valType)` from llvmPtr.
    // Returns the load instruction (= loaded value)
    LLVMInst* emitLoad(
        LLVMInst* llvmPtr,
        IRType* valType,
        IRTypeLayoutRules* rules,
        bool isVolatile = false)
    {
        IRSizeAndAlignment sizeAlignment = types->getSizeAndAlignment(valType, rules);

        valType = (IRType*)unwrapAttributedType(valType);
        switch (valType->getOp())
        {
        case kIROp_BoolType:
            {
                // Booleans are i1 in values, but something larger in memory.
                auto llvmType = types->getValueType(valType);
                auto storageType = builder->getIntType(int(sizeAlignment.size * 8));
                auto storageBool =
                    builder->emitLoad(storageType, llvmPtr, sizeAlignment.alignment, isVolatile);
                return builder->emitIntResize(storageBool, llvmType);
            }
            break;
        case kIROp_ArrayType:
        case kIROp_StructType:
            if (rules == defaultPointerRules)
            {
                // Equal memory layout, so we can just memcpy.
                LLVMInst* llvmVar = emitStackVariable(valType);

                // Pointer-to-pointer copy, so generate inline memcpy.
                builder->emitCopy(
                    llvmVar,
                    sizeAlignment.alignment,
                    llvmPtr,
                    sizeAlignment.alignment,
                    sizeAlignment.size,
                    isVolatile);
                return llvmVar;
            }
            else
            {
                LLVMInst* llvmVar = emitStackVariable(valType);
                crossLayoutMemCpy(
                    llvmVar,
                    llvmPtr,
                    valType,
                    defaultPointerRules,
                    rules,
                    isVolatile);
                return llvmVar;
            }
        default:
            {
                auto llvmType = types->getValueType(valType);
                return builder->emitLoad(llvmType, llvmPtr, sizeAlignment.alignment, isVolatile);
            }
        }
    }

    static LLVMAtomicOrdering getAtomicOrdering(IRInst* memoryOrder)
    {
        switch ((IRMemoryOrder)getIntVal(memoryOrder))
        {
        case kIRMemoryOrder_Relaxed:
            return LLVMAtomicOrdering::Relaxed;
        case kIRMemoryOrder_Acquire:
            return LLVMAtomicOrdering::Acquire;
        case kIRMemoryOrder_Release:
            return LLVMAtomicOrdering::Release;
        case kIRMemoryOrder_AcquireRelease:
            return LLVMAtomicOrdering::AcquireRelease;
        case kIRMemoryOrder_SeqCst:
            return LLVMAtomicOrdering::SequentiallyConsistent;
        }
        SLANG_UNEXPECTED("Unsupported memory order");
    }

    // Returns the operation of the builder for `op`, an atomic operation that takes the address,
    // an operand and the memory order, and gives the value from before the operation.
    static LLVMAtomicReadModifyWriteOp getAtomicReadModifyWriteOp(IROp op)
    {
        switch (op)
        {
        case kIROp_AtomicExchange:
            return LLVMAtomicReadModifyWriteOp::Exchange;
        case kIROp_AtomicAdd:
        case kIROp_AtomicInc:
            return LLVMAtomicReadModifyWriteOp::Add;
        case kIROp_AtomicSub:
        case kIROp_AtomicDec:
            return LLVMAtomicReadModifyWriteOp::Sub;
        case kIROp_AtomicAnd:
            return LLVMAtomicReadModifyWriteOp::And;
        case kIROp_AtomicOr:
            return LLVMAtomicReadModifyWriteOp::Or;
        case kIROp_AtomicXor:
            return LLVMAtomicReadModifyWriteOp::Xor;
        case kIROp_AtomicMin:
            return LLVMAtomicReadModifyWriteOp::Min;
        case kIROp_AtomicMax:
            return LLVMAtomicReadModifyWriteOp::Max;
        default:
            SLANG_UNEXPECTED("Unsupported atomic operation");
        }
    }

    // Emits an atomic operation on a value in memory. Every operation but the store gives a
    // value: the load gives the value in memory, and the others the value from before.
    LLVMInst* emitAtomicOperation(IRAtomicOperation* inst)
    {
        // The first operand is the address, and the memory order comes last. Between them are
        // the values that the operation takes: none for the load, the increment and the
        // decrement, two for the compare and exchange, which also has a second memory order,
        // and one for every other operation.
        const IROp op = inst->getOp();
        auto ptr = inst->getPtr();
        auto valType =
            op == kIROp_AtomicStore ? inst->getOperand(1)->getDataType() : inst->getDataType();

        // The builder of an older library does not have the methods that we call below, and
        // `checkBuilderVersion` has rejected a module with an atomic operation for it.
        SLANG_RELEASE_ASSERT(builderHasVersion4);

        auto alignment =
            types->getSizeAndAlignment(valType, getBufferLayoutRules(ptr->getDataType())).alignment;
        auto llvmPtr = findValue(ptr);
        switch (op)
        {
        case kIROp_AtomicLoad:
            return builder->emitAtomicLoad(
                types->getValueType(valType),
                llvmPtr,
                alignment,
                getAtomicOrdering(inst->getOperand(1)));
        case kIROp_AtomicStore:
            return builder->emitAtomicStore(
                findValue(inst->getOperand(1)),
                llvmPtr,
                alignment,
                getAtomicOrdering(inst->getOperand(2)));
        case kIROp_AtomicCompareExchange:
            return builder->emitAtomicCompareExchange(
                llvmPtr,
                findValue(inst->getOperand(1)),
                findValue(inst->getOperand(2)),
                alignment,
                getAtomicOrdering(inst->getOperand(3)),
                getAtomicOrdering(inst->getOperand(4)));
        case kIROp_AtomicInc:
        case kIROp_AtomicDec:
            // The two operations add and subtract one, and only an integer has them.
            SLANG_RELEASE_ASSERT(isIntegralType(valType));
            return builder->emitAtomicReadModifyWrite(
                getAtomicReadModifyWriteOp(op),
                llvmPtr,
                builder->getConstantInt(types->getValueType(valType), 1),
                alignment,
                getAtomicOrdering(inst->getOperand(1)));
        default:
            return builder->emitAtomicReadModifyWrite(
                getAtomicReadModifyWriteOp(op),
                llvmPtr,
                findValue(inst->getOperand(1)),
                alignment,
                getAtomicOrdering(inst->getOperand(2)),
                isSignedType(valType));
        }
    }

    LLVMInst* emitCompare(IRInst* inst)
    {
        SLANG_ASSERT(inst->getOperandCount() == 2);

        bool aSigned = isSigned(inst->getOperand(0));
        bool bSigned = isSigned(inst->getOperand(1));

        auto a = findValue(inst->getOperand(0));
        auto b = findValue(inst->getOperand(1));

        LLVMCompareOp op;
        switch (inst->getOp())
        {
        case kIROp_Less:
            op = LLVMCompareOp::Less;
            break;
        case kIROp_Leq:
            op = LLVMCompareOp::LessEqual;
            break;
        case kIROp_Eql:
            op = LLVMCompareOp::Equal;
            break;
        case kIROp_Neq:
            op = LLVMCompareOp::NotEqual;
            break;
        case kIROp_Greater:
            op = LLVMCompareOp::Greater;
            break;
        case kIROp_Geq:
            op = LLVMCompareOp::GreaterEqual;
            break;
        default:
            SLANG_UNEXPECTED("Unsupported compare op");
            break;
        }

        return builder->emitCompareOp(op, a, aSigned, b, bSigned);
    }

    LLVMInst* emitArithmetic(IRInst* inst)
    {
        auto resultType = types->getValueType(inst->getDataType());

        if (inst->getOperandCount() == 1)
        {
            auto llvmValue = findValue(inst->getOperand(0));
            LLVMUnaryOp op;
            switch (inst->getOp())
            {
            case kIROp_Neg:
                op = LLVMUnaryOp::Negate;
                break;
            case kIROp_Not:
            case kIROp_BitNot:
                op = LLVMUnaryOp::Not;
                break;
            default:
                SLANG_UNEXPECTED("Unsupported unary arithmetic op");
                break;
            }
            return builder->emitUnaryOp(op, llvmValue);
        }
        else if (inst->getOperandCount() == 2)
        {
            LLVMBinaryOp op;
            switch (inst->getOp())
            {
            case kIROp_Add:
                op = LLVMBinaryOp::Add;
                break;
            case kIROp_Sub:
                op = LLVMBinaryOp::Sub;
                break;
            case kIROp_Mul:
                op = LLVMBinaryOp::Mul;
                break;
            case kIROp_Div:
                op = LLVMBinaryOp::Div;
                break;
            case kIROp_IRem:
            case kIROp_FRem:
                op = LLVMBinaryOp::Rem;
                break;
            case kIROp_And:
            case kIROp_BitAnd:
                op = LLVMBinaryOp::And;
                break;
            case kIROp_Or:
            case kIROp_BitOr:
                op = LLVMBinaryOp::Or;
                break;
            case kIROp_BitXor:
                op = LLVMBinaryOp::Xor;
                break;
            case kIROp_Rsh:
                op = LLVMBinaryOp::RightShift;
                break;
            case kIROp_Lsh:
                op = LLVMBinaryOp::LeftShift;
                break;
            default:
                SLANG_UNEXPECTED("Unsupported binary arithmetic op");
                break;
            }

            return builder->emitBinaryOp(
                op,
                findValue(inst->getOperand(0)),
                findValue(inst->getOperand(1)),
                resultType,
                isSigned(inst));
        }
        else
        {
            SLANG_UNEXPECTED("Unexpected number of operands for arithmetic op");
        }
    }

    IRTypeLayoutRules* getBufferLayoutRules(IRType* bufferType)
    {
        return getTypeLayoutRuleForBuffer(codeGenContext->getTargetProgram(), bufferType);
    }

    static LLVMInst* _defaultOnReturnHandler(IRReturn*)
    {
        SLANG_UNIMPLEMENTED_X("Unexpected terminator in global scope!");
    }

    void emitDecomposedStructValues(
        LLVMInst* inst,
        IRType* type,
        List<LLVMInst*>& args,
        List<bool>& argIsSigned)
    {
        if (auto structType = as<IRStructType>(type))
        {
            for (IRStructField* f : structType->getFields())
            {
                LLVMInst* ptr = emitStructGetElementPtr(inst, f, defaultPointerRules);
                LLVMInst* op = emitLoad(ptr, f->getFieldType(), defaultPointerRules);
                emitDecomposedStructValues(op, f->getFieldType(), args, argIsSigned);
            }
        }
        else if (as<IRVoidType>(type))
            return;
        else
        {
            args.add(inst);
            argIsSigned.add(isSignedType(type));
        }
    }

    void emitDecomposedStructValues(IRInst* inst, List<LLVMInst*>& args, List<bool>& argIsSigned)
    {
        auto type = inst->getDataType();
        if (auto makeStruct = as<IRMakeStruct>(inst))
        {
            // Easy & common case, we can just pick the entries from the
            // MakeStruct.
            for (UInt bb = 0; bb < makeStruct->getOperandCount(); ++bb)
            {
                auto op = makeStruct->getOperand(bb);
                emitDecomposedStructValues(op, args, argIsSigned);
            }
        }
        else
        {
            // Unfortunate & rare situation where some compiler optimization
            // hid the MakeStruct behind some load/store/whatever operation.
            LLVMInst* llvmStruct = findValue(inst);
            emitDecomposedStructValues(llvmStruct, type, args, argIsSigned);
        }
    }

    // Caution! This is only for emitting things which are considered
    // instructions in LLVM! It won't work for IRBlocks, IRFuncs & such.
    LLVMInst* emitLLVMInstruction(
        IRInst* inst,
        FuncEpilogueCallback onReturn = _defaultOnReturnHandler)
    {
        LLVMInst* llvmInst = nullptr;
        switch (inst->getOp())
        {
        case kIROp_IntLit:
        case kIROp_BoolLit:
        case kIROp_FloatLit:
        case kIROp_StringLit:
        case kIROp_PtrLit:
            llvmInst = maybeEmitConstant(inst);
            break;

        case kIROp_Less:
        case kIROp_Leq:
        case kIROp_Eql:
        case kIROp_Neq:
        case kIROp_Greater:
        case kIROp_Geq:
            llvmInst = emitCompare(inst);
            break;

        case kIROp_Specialize:
        case kIROp_StaticAssert:
        case kIROp_Unmodified:
            return nullptr;

        case kIROp_Add:
        case kIROp_Sub:
        case kIROp_Mul:
        case kIROp_Div:
        case kIROp_IRem:
        case kIROp_FRem:
        case kIROp_Neg:
        case kIROp_Not:
        case kIROp_And:
        case kIROp_Or:
        case kIROp_BitNot:
        case kIROp_BitAnd:
        case kIROp_BitOr:
        case kIROp_BitXor:
        case kIROp_Rsh:
        case kIROp_Lsh:
            llvmInst = emitArithmetic(inst);
            break;

        case kIROp_Return:
            {
                IRReturn* retInst = static_cast<IRReturn*>(inst);
                llvmInst = onReturn(retInst);

                // If onReturnCallback didn't generate the return instruction
                // for us, we have to do it here.
                if (!llvmInst)
                    llvmInst = builder->emitReturn(findValue(retInst->getVal()));
            }
            break;

        case kIROp_Var:
            {
                auto var = static_cast<IRVar*>(inst);
                auto ptrType = var->getDataType();

                // A decoration can require more alignment of the address of the variable
                // than its type has, as the C calling convention of some targets does of
                // the copy of an argument.
                IRIntegerValue minAlignment = 1;
                if (auto alignedDecoration = var->findDecoration<IRAlignedAddressDecoration>())
                    minAlignment = getIntVal(alignedDecoration->getAlignment());

                LLVMInst* llvmVar = emitStackVariable(ptrType->getValueType(), minAlignment);

                CharSlice linkageName, prettyName;
                if (maybeGetName(&linkageName, &prettyName, inst))
                {
                    builder->setName(llvmVar, linkageName);

                    // TODO: This is a bit of a hack. DebugVar fails to get
                    // linked to the actual Var sometimes, which is why we
                    // automatically create a debug var for each Slang IR var if
                    // it has a name.:/
                    if (debug)
                    {
                        auto varType =
                            types->getDebugType(ptrType->getValueType(), defaultPointerRules);
                        auto debugVar = builder->emitDebugVar(prettyName, varType);
                        builder->emitDebugValue(debugVar, llvmVar);
                    }
                }

                llvmInst = llvmVar;
            }
            break;

        case kIROp_Loop:
        case kIROp_UnconditionalBranch:
            {
                auto branch = as<IRUnconditionalBranch>(inst);
                llvmInst = builder->emitBranch(findValue(branch->getTargetBlock()));
            }
            break;

        case kIROp_IfElse:
            {
                auto ifelseInst = static_cast<IRIfElse*>(inst);
                auto cond = findValue(ifelseInst->getCondition());
                auto trueBlock = findValue(ifelseInst->getTrueBlock());
                auto falseBlock = findValue(ifelseInst->getFalseBlock());
                llvmInst = builder->emitCondBranch(cond, trueBlock, falseBlock);
            }
            break;

        case kIROp_Switch:
            {
                auto switchInst = static_cast<IRSwitch*>(inst);
                auto defaultBlock = findValue(switchInst->getBreakLabel());
                auto llvmCondition = findValue(switchInst->getCondition());

                auto defaultLabel = switchInst->getDefaultLabel();
                if (defaultLabel)
                    defaultBlock = findValue(defaultLabel);

                List<LLVMInst*> values;
                List<LLVMInst*> blocks;
                for (UInt c = 0; c < switchInst->getCaseCount(); c++)
                {
                    auto value = switchInst->getCaseValue(c);
                    // A case label is an integer constant, or -- for a `bool` selector, e.g. a
                    // `switch` on an `enum : bool` after `lowerEnumType` canonicalizes its
                    // labels -- a `bool` constant. `maybeEmitConstant` lowers either to an LLVM
                    // integer constant matching the (i1) selector.
                    SLANG_ASSERT(as<IRIntLit>(value) || as<IRBoolLit>(value));

                    values.add(maybeEmitConstant(value));
                    blocks.add(findValue(switchInst->getCaseLabel(c)));
                }
                llvmInst = builder->emitSwitch(
                    llvmCondition,
                    Slice(values.begin(), values.getCount()),
                    Slice(blocks.begin(), blocks.getCount()),
                    defaultBlock);
            }
            break;

        case kIROp_Select:
            {
                auto selectInst = static_cast<IRSelect*>(inst);
                llvmInst = builder->emitSelect(
                    findValue(selectInst->getCondition()),
                    findValue(selectInst->getTrueResult()),
                    findValue(selectInst->getFalseResult()));
            }
            break;

        case kIROp_Store:
            {
                auto storeInst = static_cast<IRStore*>(inst);
                auto ptr = storeInst->getPtr();
                auto val = storeInst->getVal();

                llvmInst = emitStore(
                    findValue(ptr),
                    findValue(val),
                    val->getDataType(),
                    getBufferLayoutRules(ptr->getDataType()),
                    isPtrVolatile(ptr));
            }
            break;

        case kIROp_Load:
            {
                auto loadInst = static_cast<IRLoad*>(inst);
                auto ptr = loadInst->getPtr();

                llvmInst = emitLoad(
                    findValue(ptr),
                    loadInst->getDataType(),
                    getBufferLayoutRules(ptr->getDataType()),
                    isPtrVolatile(ptr));
            }
            break;

        case kIROp_AtomicLoad:
        case kIROp_AtomicExchange:
        case kIROp_AtomicCompareExchange:
        case kIROp_AtomicAdd:
        case kIROp_AtomicSub:
        case kIROp_AtomicAnd:
        case kIROp_AtomicOr:
        case kIROp_AtomicXor:
        case kIROp_AtomicMin:
        case kIROp_AtomicMax:
        case kIROp_AtomicInc:
        case kIROp_AtomicDec:
            llvmInst = emitAtomicOperation(cast<IRAtomicOperation>(inst));
            break;

        case kIROp_AtomicStore:
            // An atomic store gives no value.
            return emitAtomicOperation(cast<IRAtomicOperation>(inst));

        case kIROp_LoadFromUninitializedMemory:
        case kIROp_Poison:
            {
                auto type = inst->getDataType();
                if (types->isAggregateType(type))
                {
                    // Aggregates are always stack-allocated; we need to give a
                    // valid pointer even if the value is undefined.
                    llvmInst = emitStackVariable(type);
                }
                else
                {
                    llvmInst = builder->getPoison(types->getValueType(type));
                }
            }
            break;

        case kIROp_MakeUInt64:
            {
                auto lowbits = findValue(inst->getOperand(0));
                auto highbits = findValue(inst->getOperand(1));

                lowbits = builder->emitCast(lowbits, int64Type, false, false);
                highbits = builder->emitCast(highbits, int64Type, false, false);

                highbits = builder->emitBinaryOp(
                    LLVMBinaryOp::LeftShift,
                    highbits,
                    builder->getConstantInt(int64Type, 32));
                llvmInst = builder->emitBinaryOp(LLVMBinaryOp::Or, lowbits, highbits);
            }
            break;

        case kIROp_MakeArray:
            llvmInst = emitStackVariable(inst->getDataType());
            for (UInt aa = 0; aa < inst->getOperandCount(); ++aa)
            {
                auto op = inst->getOperand(aa);
                LLVMInst* ptr = emitArrayGetElementPtr(
                    llvmInst,
                    builder->getConstantInt(int32Type, aa),
                    op->getDataType(),
                    defaultPointerRules);
                emitStore(ptr, findValue(op), op->getDataType(), defaultPointerRules);
            }
            break;

        case kIROp_MakeStruct:
            {
                IRStructType* type = as<IRStructType>(inst->getDataType());
                llvmInst = emitStackVariable(type);
                auto field = type->getFields().begin();
                for (UInt aa = 0; aa < inst->getOperandCount(); ++aa, ++field)
                {
                    LLVMInst* ptr = emitStructGetElementPtr(llvmInst, *field, defaultPointerRules);
                    auto op = inst->getOperand(aa);
                    emitStore(ptr, findValue(op), op->getDataType(), defaultPointerRules);
                }
            }
            break;

        case kIROp_MakeArrayFromElement:
            {
                auto arrayType = cast<IRArrayType>(inst->getDataType());
                auto elementCount = getIntVal(arrayType->getElementCount());
                llvmInst = emitStackVariable(inst->getDataType());
                auto element = inst->getOperand(0);
                auto llvmElement = findValue(element);
                for (IRIntegerValue i = 0; i < elementCount; ++i)
                {
                    LLVMInst* ptr = emitArrayGetElementPtr(
                        llvmInst,
                        builder->getConstantInt(int32Type, i),
                        element->getDataType(),
                        defaultPointerRules);
                    emitStore(ptr, llvmElement, element->getDataType(), defaultPointerRules);
                }
            }
            break;

        case kIROp_MakeVector:
            llvmInst = maybeEmitConstant(inst);
            if (!llvmInst)
            {
                auto llvmType = types->getValueType(inst->getDataType());

                // MakeVector of a scalar is a scalar.
                if (!as<IRVectorType>(inst->getDataType()))
                {
                    llvmInst = findValue(inst->getOperand(0));
                    break;
                }

                llvmInst = builder->getPoison(llvmType);
                UInt elemIndex = 0;
                for (UInt aa = 0; aa < inst->getOperandCount(); ++aa)
                {
                    auto op = inst->getOperand(aa);
                    auto val = findValue(op);

                    if (auto vector = as<IRVectorType>(op->getDataType()))
                    {
                        auto elemCount = getIntVal(vector->getElementCount());
                        for (IRIntegerValue j = 0; j < elemCount; ++j)
                        {
                            auto entry = builder->emitExtractElement(
                                val,
                                builder->getConstantInt(int32Type, j));
                            llvmInst = builder->emitInsertElement(
                                llvmInst,
                                entry,
                                builder->getConstantInt(int32Type, elemIndex));
                            elemIndex++;
                        }
                    }
                    else
                    {
                        llvmInst = builder->emitInsertElement(
                            llvmInst,
                            val,
                            builder->getConstantInt(int32Type, elemIndex));
                        elemIndex++;
                    }
                }
            }
            break;

        case kIROp_MakeVectorFromScalar:
            llvmInst = maybeEmitConstant(inst);
            if (!llvmInst)
            {
                auto val = findValue(inst->getOperand(0));

                auto vector = cast<IRVectorType>(inst->getDataType());
                auto elemCount = getIntVal(vector->getElementCount());
                llvmInst = builder->emitVectorSplat(val, elemCount);
            }
            break;

        case kIROp_Swizzle:
            {
                auto swizzleInst = static_cast<IRSwizzle*>(inst);
                auto baseInst = swizzleInst->getBase();
                if (swizzleInst->getElementCount() == 1)
                {
                    llvmInst = builder->emitExtractElement(
                        findValue(baseInst),
                        findValue(swizzleInst->getElementIndex(0)));
                }
                else
                {
                    List<int> mask;
                    mask.reserve(swizzleInst->getElementCount());
                    for (UInt i = 0; i < swizzleInst->getElementCount(); ++i)
                    {
                        int val = int(as<IRIntLit>(swizzleInst->getElementIndex(i))->getValue());
                        mask.add(val);
                    }
                    llvmInst = builder->emitVectorShuffle(
                        findValue(baseInst),
                        Slice(mask.begin(), mask.getCount()));
                }
            }
            break;

        case kIROp_SwizzleSet:
            {
                auto swizzledInst = static_cast<IRSwizzleSet*>(inst);

                llvmInst = findValue(swizzledInst->getBase());
                auto llvmSrc = findValue(swizzledInst->getSource());

                for (UInt i = 0; i < swizzledInst->getElementCount(); ++i)
                {
                    IRInst* irElementIndex = swizzledInst->getElementIndex(i);
                    auto index = maybeEmitConstant(irElementIndex);
                    auto llvmSrcElement =
                        builder->emitExtractElement(llvmSrc, builder->getConstantInt(int32Type, i));
                    llvmInst = builder->emitInsertElement(llvmInst, llvmSrcElement, index);
                }
            }
            break;

        case kIROp_SwizzledStore:
            {
                auto swizzledInst = static_cast<IRSwizzledStore*>(inst);

                auto dst = swizzledInst->getDest();
                auto src = swizzledInst->getSource();
                auto llvmDst = findValue(dst);
                auto llvmSrc = findValue(src);

                auto dstType = as<IRPtrTypeBase>(dst->getDataType())->getValueType();

                IRTypeLayoutRules* rules = getBufferLayoutRules(dst->getDataType());

                IRType* elementType = as<IRVectorType>(dstType)->getElementType();

                for (UInt i = 0; i < swizzledInst->getElementCount(); ++i)
                {
                    IRInst* irElementIndex = swizzledInst->getElementIndex(i);

                    auto llvmDstElement = emitArrayGetElementPtr(
                        llvmDst,
                        maybeEmitConstant(irElementIndex),
                        elementType,
                        rules);
                    auto llvmSrcElement =
                        builder->emitExtractElement(llvmSrc, builder->getConstantInt(int32Type, i));
                    llvmInst = emitStore(llvmDstElement, llvmSrcElement, elementType, rules);
                }
            }
            break;

        case kIROp_IntCast:
        case kIROp_FloatCast:
        case kIROp_CastIntToFloat:
        case kIROp_CastFloatToInt:
        case kIROp_CastPtrToInt:
        case kIROp_CastPtrToBool:
        case kIROp_CastIntToPtr:
            llvmInst = builder->emitCast(
                findValue(inst->getOperand(0)),
                types->getValueType(inst->getDataType()),
                isSigned(inst->getOperand(0)),
                isSignedType(inst->getDataType()));
            break;

        case kIROp_PtrCast:
            // ptr-to-ptr casts are always no-ops due to opaque pointers.
            llvmInst = findValue(inst->getOperand(0));
            break;

        case kIROp_BitCast:
            llvmInst = builder->emitBitCast(
                findValue(inst->getOperand(0)),
                types->getValueType(inst->getDataType()));
            break;

        case kIROp_FieldAddress:
            {
                auto fieldAddressInst = static_cast<IRFieldAddress*>(inst);
                auto base = fieldAddressInst->getBase();

                if (debugInsts.contains(base))
                {
                    debugInsts.add(inst);
                    // This is emitted to annotate member accesses of structs,
                    // but we don't need that because our structs are
                    // stack-allocated (in LLVM IR's mind) and already declared
                    // as variables.
                    return nullptr;
                }

                auto key = as<IRStructKey>(fieldAddressInst->getField());

                IRStructType* baseStructType = nullptr;
                if (auto ptrLikeType = as<IRPointerLikeType>(base->getDataType()))
                {
                    baseStructType = as<IRStructType>(ptrLikeType->getElementType());
                }
                else if (auto ptrType = as<IRPtrTypeBase>(base->getDataType()))
                {
                    baseStructType = as<IRStructType>(ptrType->getValueType());
                }

                auto rules = getBufferLayoutRules(base->getDataType());
                auto field = findStructField(baseStructType, key);
                auto llvmBase = findValue(base);

                llvmInst = emitStructGetElementPtr(llvmBase, field, rules);
            }
            break;

        case kIROp_FieldExtract:
            {
                auto fieldExtractInst = static_cast<IRFieldExtract*>(inst);
                auto base = fieldExtractInst->getBase();
                auto structType = as<IRStructType>(base->getDataType());

                if (debugInsts.contains(base))
                {
                    debugInsts.add(inst);
                    return nullptr;
                }

                auto llvmBase = findValue(base);
                auto key = as<IRStructKey>(fieldExtractInst->getField());
                auto field = findStructField(structType, key);

                LLVMInst* ptr = emitStructGetElementPtr(llvmBase, field, defaultPointerRules);
                llvmInst = emitLoad(ptr, field->getFieldType(), defaultPointerRules);
            }
            break;

        case kIROp_GetOffsetPtr:
            {
                auto baseInst = inst->getOperand(0);
                auto indexInst = inst->getOperand(1);

                if (debugInsts.contains(baseInst))
                {
                    debugInsts.add(inst);
                    return nullptr;
                }

                IRType* baseType = nullptr;
                if (auto ptrType = as<IRPtrTypeBase>(baseInst->getDataType()))
                {
                    baseType = ptrType->getValueType();
                }
                else
                    SLANG_ASSERT_FAILURE("Unknown pointer type for GetOffsetPtr!");

                llvmInst = emitArrayGetElementPtr(
                    findValue(baseInst),
                    findValue(indexInst),
                    baseType,
                    getBufferLayoutRules(baseInst->getDataType()));
            }
            break;

        case kIROp_GetElementPtr:
            {
                auto baseInst = inst->getOperand(0);
                auto indexInst = inst->getOperand(1);

                if (debugInsts.contains(baseInst))
                {
                    debugInsts.add(inst);
                    return nullptr;
                }

                IRType* baseType = nullptr;
                if (auto ptrType = as<IRPtrTypeBase>(baseInst->getDataType()))
                {
                    baseType = ptrType->getValueType();
                }
                else if (auto ptrLikeType = as<IRPointerLikeType>(baseInst->getDataType()))
                {
                    baseType = as<IRType>(ptrLikeType->getOperand(0));
                }
                else
                    SLANG_ASSERT_FAILURE("Unknown pointer type for GetElementPtr!");

                // I _REALLY_ dislike that this helper function needs an
                // IRBuilder :/
                IRBuilder irBuilder(inst->getModule());
                IRType* elemType = getElementType(irBuilder, baseType);

                llvmInst = emitArrayGetElementPtr(
                    findValue(baseInst),
                    findValue(indexInst),
                    elemType,
                    getBufferLayoutRules(baseInst->getDataType()));
            }
            break;

        case kIROp_GetElement:
            {
                auto geInst = static_cast<IRGetElement*>(inst);
                auto baseInst = geInst->getBase();
                auto indexInst = geInst->getIndex();

                if (debugInsts.contains(baseInst))
                {
                    debugInsts.add(inst);
                    return nullptr;
                }

                auto llvmVal = findValue(baseInst);

                auto baseTy = baseInst->getDataType();
                if (as<IRVectorType>(baseTy))
                {
                    // For vectors, we can use extractelement
                    llvmInst = builder->emitExtractElement(llvmVal, findValue(indexInst));
                }
                else if (auto arrayType = as<IRArrayTypeBase>(baseTy))
                {
                    // emitGEP + emitLoad.
                    auto elemType = arrayType->getElementType();
                    LLVMInst* ptr = emitArrayGetElementPtr(
                        llvmVal,
                        findValue(indexInst),
                        elemType,
                        defaultPointerRules);
                    llvmInst = emitLoad(ptr, elemType, defaultPointerRules);
                }
                else
                    SLANG_ASSERT_FAILURE("Unknown data type for GetElement!");
            }
            break;

        case kIROp_BitfieldExtract:
            llvmInst = builder->emitBitfieldExtract(
                findValue(inst->getOperand(0)),
                findValue(inst->getOperand(1)),
                findValue(inst->getOperand(2)),
                types->getValueType(inst->getDataType()),
                isSigned(inst->getOperand(0)));
            break;

        case kIROp_BitfieldInsert:
            llvmInst = builder->emitBitfieldInsert(
                findValue(inst->getOperand(0)),
                findValue(inst->getOperand(1)),
                findValue(inst->getOperand(2)),
                findValue(inst->getOperand(3)),
                types->getValueType(inst->getDataType()));
            break;

        case kIROp_Call:
            {
                auto callInst = static_cast<IRCall*>(inst);
                auto funcValue = callInst->getCallee();

                if (!mapInstToLLVM.containsKey(funcValue))
                {
                    // Function is missing - likely reason for this is that it's
                    // a __target_intrinsic that hasn't been emitted yet.
                    if (auto targetIntrinsic = Slang::findBestTargetIntrinsicDecoration(
                            funcValue,
                            codeGenContext->getTargetCaps()))
                    {
                        // 'irFunc' may have a template type, so we need to deduce
                        // the actual type here :/
                        auto func = createTargetIntrinsicFunc(callInst);
                        auto llvmFunc = ensureFuncDecl(func);
                        emitTargetIntrinsicFunction(
                            func,
                            llvmFunc,
                            targetIntrinsic,
                            targetIntrinsic->getDefinition());
                        mapInstToLLVM[funcValue] = llvmFunc;
                    }
                }

                // A callee that follows the C calling convention takes and returns an
                // aggregate as a value, where a Slang function passes its address.
                auto calleeType = as<IRFuncType>(funcValue->getDataType());
                const bool followsCConvention =
                    calleeType && calleeType->findAttr<IRNativeCallingConventionAttr>();

                List<LLVMInst*> args;

                for (IRInst* arg : callInst->getArgsList())
                {
                    auto llvmArg = findValue(arg);
                    if (followsCConvention && types->isAggregateType(arg->getDataType()))
                        llvmArg = emitNativeAggregateLoad(llvmArg, arg->getDataType());
                    args.add(llvmArg);
                }

                LLVMInst* allocValue = nullptr;
                // If attempting to return an aggregate, turn it into an extra
                // output parameter that is passed with a pointer.
                if (types->isAggregateType(inst->getDataType()))
                {
                    allocValue = emitStackVariable(inst->getDataType());
                    if (!followsCConvention)
                        args.add(allocValue);
                }
                auto llvmArgs = Slice(args.begin(), args.getCount());
                // The callee is a function, or a value that holds the address of a function,
                // such as the address that a `[DllImport]` function loads.
                auto returnVal = isCallThroughAddress(callInst)
                                     ? emitCallThroughAddress(callInst, llvmArgs)
                                     : builder->emitCall(findValue(funcValue), llvmArgs);
                if (followsCConvention)
                {
                    // The call says how each argument is passed as the callee does. The
                    // optimizations of LLVM read `byval` from the call alone when they decide
                    // whether the callee reads the stack variables of the caller, and without
                    // it they remove the stores that fill an aggregate passed by value.
                    applyNativeCallingConvention(returnVal, calleeType);
                    if (allocValue)
                        emitNativeAggregateStore(allocValue, returnVal, inst->getDataType());
                }
                llvmInst = allocValue ? allocValue : returnVal;
            }
            break;

        case kIROp_Printf:
            {
                List<LLVMInst*> args;
                List<bool> argIsSigned;
                for (UInt i = 1; i < inst->getOperandCount(); i++)
                    emitDecomposedStructValues(inst->getOperand(i), args, argIsSigned);

                llvmInst = builder->emitPrintf(
                    findValue(inst->getOperand(0)),
                    Slice(args.begin(), args.getCount()),
                    Slice(argIsSigned.begin(), argIsSigned.getCount()));
            }
            break;

        case kIROp_MissingReturn:
        case kIROp_Unreachable:
            return builder->emitUnreachable();

        case kIROp_GlobalValueRef:
            llvmInst = findValue(inst->getOperand(0));
            break;

        case kIROp_GetStringHash:
            {
                auto getStringHashInst = cast<IRGetStringHash>(inst);
                // Checked, unlike `getStringLit()`. CPU-like targets skip
                // `checkGetStringHashInsts` altogether, so this test is the only thing between a
                // non-literal operand and reading another instruction's storage as string data.
                auto stringLit = as<IRStringLit>(getStringHashInst->getOperand(0));

                if (stringLit)
                {
                    auto slice = stringLit->getStringSlice();
                    auto hash = getStableHashCode32(slice.begin(), slice.getLength()).hash;
                    llvmInst = builder->getConstantInt(int32Type, hash);
                }
                else
                {
                    // TODO: Probably best implemented in an improved prelude,
                    // slang-rt or in core module. Ideally, if built-in hashing
                    // support in the core module becomes a thing, that can be
                    // used for this too.
                    getSink()->diagnose(Diagnostics::Unimplemented{
                        .feature = "unexpected string hash for non-literal string",
                        .location = inst->sourceLoc});
                }
            }
            break;

        case kIROp_GetNativeStr:
        case kIROp_MakeString:
            // For now, String == NativeString on the LLVM target.
            llvmInst = findValue(inst->getOperand(0));
            break;

        case kIROp_DebugVar:
            debugInsts.add(inst);
            if (debug)
            {
                auto debugVarInst = static_cast<IRDebugVar*>(inst);

                auto ptrType = as<IRPtrType>(debugVarInst->getDataType());
                auto varType = types->getDebugType(ptrType->getValueType(), defaultPointerRules);

                auto file = instToDebugLLVM.getValue(debugVarInst->getSource());
                int line = int(getIntVal(debugVarInst->getLine()));
                IRInst* argIndex = debugVarInst->getArgIndex();

                CharSlice linkageName, prettyName;
                maybeGetName(&linkageName, &prettyName, inst);

                int arg = argIndex && !debugInlinedScope ? int(getIntVal(argIndex)) : -1;
                instToDebugLLVM[inst] = builder->emitDebugVar(prettyName, varType, file, line, arg);
            }
            return nullptr;

        case kIROp_DebugValue:
            debugInsts.add(inst);
            if (debug)
            {
                auto debugValueInst = static_cast<IRDebugValue*>(inst);
                auto debugVar = debugValueInst->getDebugVar();
                if (!instToDebugLLVM.containsKey(debugVar))
                    return nullptr;
                auto value = findValue(debugValueInst->getValue());
                builder->emitDebugValue(instToDebugLLVM.getValue(debugVar), value);
            }
            return nullptr;

        case kIROp_DebugDeclare:
            debugInsts.add(inst);
            if (debug)
            {
                auto debugDeclare = static_cast<IRDebugDeclare*>(inst);

                // We can declare a variable only at a stack variable, which is an `IRVar` in
                // the IR and an alloca in LLVM. The builder call below would record any other
                // address, such as a pointer parameter, as a value of the variable and not as
                // its storage. For such an address we emit nothing, and the variable's
                // `DebugValue`s describe it instead.
                auto address = debugDeclare->getAddress();
                if (!as<IRVar>(address))
                    return nullptr;

                // The `DebugVar` is an operand of the declaration, so it dominates the
                // declaration. We emit blocks in reverse post-order, so the `kIROp_DebugVar`
                // case above has already recorded the LLVM debug variable, and `getValue`
                // fails loudly if that ever stops being true.
                auto llvmDebugVar = instToDebugLLVM.getValue(debugDeclare->getDebugVar());

                // We declare the variable through `ILLVMBuilder::emitDebugValue`, whose name
                // does not match what it does here: when the first value bound to a variable
                // is an alloca, the builder emits `#dbg_declare` for it and ignores the values
                // bound to that variable afterwards. `ILLVMBuilder` is a binary interface
                // shared with the prebuilt slang-llvm library, so we cannot add a separate
                // entry point that declares a variable.
                auto llvmAddress = findValue(address);
                builder->emitDebugValue(llvmDebugVar, llvmAddress);
            }
            return nullptr;

        case kIROp_DebugLine:
            debugInsts.add(inst);
            if (debug)
            {
                auto debugLineInst = static_cast<IRDebugLine*>(inst);

                // auto file = instToDebugLLVM.getValue(debugLineInst->getSource());
                auto line = int(getIntVal(debugLineInst->getLineStart()));
                auto col = int(getIntVal(debugLineInst->getColStart()));

                builder->setDebugLocation(line, col);
            }
            return nullptr;

        case kIROp_DebugScope:
            debugInsts.add(inst);
            if (debug)
            {
                // TODO: Couldn't figure out how to track scope of inlined
                // functions properly in LLVM, but we can simply avoid cases
                // where it would matter.
                //
                // LLVM loves to say:
                //     !dbg attachment points at wrong subprogram for function
                // if your scope points to something other than the surrounding
                // function, seemingly making it useless for inlined functions.

                debugInlinedScope = as<IRDebugScope>(inst)->getInlinedAt() != nullptr;
            }
            return nullptr;

        case kIROp_DebugNoScope:
            debugInsts.add(inst);
            if (debug)
            {
                debugInlinedScope = false;
            }
            return nullptr;

        case kIROp_DebugLexicalBlock:
        case kIROp_DebugInlinedAt:
        case kIROp_DebugInlinedVariable:
            debugInsts.add(inst);
            return nullptr;

        default:
            SLANG_UNEXPECTED("Unsupported instruction for LLVM target!");
            break;
        }

        SLANG_ASSERT(llvmInst);

        return llvmInst;
    }

    bool isDeclExternallyVisible(IRInst* inst)
    {
        return inst->findDecoration<IREntryPointDecoration>() || isVisibleToNativeCode(inst);
    }

    // Returns whether `func` has no body and takes its definition from a target intrinsic, as
    // in `__target_intrinsic(llvm, "%result = add $0, 1") int addOne(int value);`.
    bool isIntrinsicWithoutBody(IRFunc* func)
    {
        return !isDefinition(func) &&
               Slang::findBestTargetIntrinsicDecoration(func, codeGenContext->getTargetCaps());
    }

    // Marks parameter `paramIndex` of `funcOrCall`, a function that follows the C calling
    // convention or a call of one, as a parameter of `paramType` that is passed as `passing`.
    void applyNativeParamPassing(
        LLVMInst* funcOrCall,
        UInt paramIndex,
        IRType* paramType,
        NativeParamPassing passing)
    {
        switch (passing)
        {
        case NativeParamPassing::Direct:
            return;
        case NativeParamPassing::SignExtend:
            builder->setArgExtension(funcOrCall, int(paramIndex), true);
            return;
        case NativeParamPassing::ZeroExtend:
            builder->setArgExtension(funcOrCall, int(paramIndex), false);
            return;
        case NativeParamPassing::ByValue:
        case NativeParamPassing::StructReturn:
            {
                // The pointee has the layout that the pointer type names, which is the C
                // layout, and its size is what the caller copies or the callee writes.
                auto ptrType = cast<IRPtrTypeBase>(paramType);
                auto sizeAlignment = types->getSizeAndAlignment(
                    ptrType->getValueType(),
                    getBufferLayoutRules(ptrType));
                if (passing == NativeParamPassing::ByValue)
                {
                    // The copy occupies whole stack slots, which are aligned to the size of a
                    // pointer.
                    auto slotAlignment = IRIntegerValue(builder->getPointerSizeInBits() / 8);
                    builder->setArgByValue(
                        funcOrCall,
                        int(paramIndex),
                        sizeAlignment.size,
                        Math::Max(IRIntegerValue(sizeAlignment.alignment), slotAlignment));
                }
                else
                    builder->setArgStructReturn(
                        funcOrCall,
                        int(paramIndex),
                        sizeAlignment.size,
                        sizeAlignment.alignment);
                return;
            }
        default:
            SLANG_UNEXPECTED("unknown passing mode of a native parameter");
        }
    }

    // Marks `funcOrCall`, a function of `funcType` or a call of one, with how the C calling
    // convention passes each parameter and the result, when `funcType` follows that convention.
    void applyNativeCallingConvention(LLVMInst* funcOrCall, IRFuncType* funcType)
    {
        auto nativeAttr = funcType->findAttr<IRNativeCallingConventionAttr>();
        if (!nativeAttr)
            return;
        // `lowerNativeCallingConvention` attaches the attribute only for a convention that the
        // `slang-llvm` library has named. The library got the function that names a convention
        // after `createLLVMBuilder_V4`, so a library that names one has version 4.
        SLANG_RELEASE_ASSERT(builderHasVersion4);

        for (UInt i = 0; i < funcType->getParamCount(); ++i)
        {
            applyNativeParamPassing(
                funcOrCall,
                i,
                funcType->getParamType(i),
                nativeAttr->getParamPassing(i));
        }

        switch (nativeAttr->getResultPassing())
        {
        case NativeParamPassing::SignExtend:
            builder->setResultExtension(funcOrCall, true);
            break;
        case NativeParamPassing::ZeroExtend:
            builder->setResultExtension(funcOrCall, false);
            break;
        default:
            break;
        }
    }

    // Returns whether the callee of `callInst` is a value that holds the address of a function,
    // such as the address that a `[DllImport]` function loads, and not a function of the module.
    static bool isCallThroughAddress(IRCall* callInst)
    {
        return !as<IRFunc>(callInst->getCallee());
    }

    // Emits the call `callInst`, whose callee is a value that holds the address of a function,
    // with the LLVM values `args`.
    LLVMInst* emitCallThroughAddress(IRCall* callInst, Slice<LLVMInst*> args)
    {
        // The builder of an older library does not have the method that we call below, and
        // `checkBuilderVersion` has rejected a module with a call through an address for it.
        SLANG_RELEASE_ASSERT(builderHasVersion4);

        // The type of the address is the type of the function, which gives the call its
        // signature.
        auto callee = callInst->getCallee();
        auto calleeType = as<IRFuncType>(callee->getDataType());
        SLANG_RELEASE_ASSERT(calleeType);
        return builder->emitIndirectCall(types->getFuncType(calleeType), findValue(callee), args);
    }

    // Loads the aggregate of `type` at `llvmPtr` as the LLVM value that a function following
    // the C calling convention takes or returns.
    LLVMInst* emitNativeAggregateLoad(LLVMInst* llvmPtr, IRType* type)
    {
        SLANG_RELEASE_ASSERT(builderHasVersion4);
        auto alignment = types->getSizeAndAlignment(type, defaultPointerRules).alignment;
        return builder->emitLoad(types->getNativeValueType(type), llvmPtr, alignment);
    }

    // Stores `llvmVal`, an aggregate of `type` as a function following the C calling
    // convention takes or returns it, to the memory at `llvmPtr`.
    LLVMInst* emitNativeAggregateStore(LLVMInst* llvmPtr, LLVMInst* llvmVal, IRType* type)
    {
        auto alignment = types->getSizeAndAlignment(type, defaultPointerRules).alignment;
        return builder->emitStore(llvmVal, llvmPtr, alignment);
    }

    LLVMDebugNode* ensureDebugFunc(IRGlobalValueWithCode* func, IRDebugFunction* debugFunc)
    {
        if (instToDebugLLVM.containsKey(func))
            return instToDebugLLVM[func];

        IRFuncType* funcType = as<IRFuncType>(func->getDataType());
        LLVMDebugNode* file = nullptr;
        int line = 0;
        if (debugFunc)
        {
            auto debugType = as<IRType>(debugFunc->getDebugType());

            // TODO: Debug function types are in a bit of a poor state. Let's
            // only use them if they at least have the right type.
            if (auto debugFuncType = as<IRFuncType>(debugType))
                funcType = debugFuncType;

            file = instToDebugLLVM.getValue(debugFunc->getFile());
            line = int(getIntVal(debugFunc->getLine()));
        }

        CharSlice linkageName, prettyName;
        maybeGetName(&linkageName, &prettyName, func);

        LLVMDebugNode* llvmFuncType = types->getDebugFuncType(funcType, defaultPointerRules);
        LLVMDebugNode* sp =
            builder->getDebugFunction(llvmFuncType, prettyName, linkageName, file, line);
        instToDebugLLVM[func] = sp;
        return sp;
    }

    // Returns whether `func` is a `[DllExport]` function that the module defines, which the
    // image exports whatever kind of image it is.
    static bool isDllExportDefinition(IRFunc* func)
    {
        return isDefinition(func) && func->findDecoration<IRDllExportDecoration>();
    }

    LLVMInst* ensureFuncDecl(IRFunc* func)
    {
        if (mapInstToLLVM.containsKey(func))
            return mapInstToLLVM.getValue(func);

        auto funcType = static_cast<IRFuncType*>(func->getDataType());

        LLVMType* llvmFuncType = types->getFuncType(funcType);

        String tmp;
        CharSlice linkageName, prettyName;
        if (!maybeGetName(&linkageName, &prettyName, func))
        {
            // If the name is missing for whatever reason, just generate one that
            // shouldn't clash with anything else.
            tmp = "__slang_anonymous_func_";
            tmp.append(uniqueIDCounter++);
            linkageName = CharSlice(tmp.begin(), tmp.getLength());
        }

        // The link resolves a function that the module does not define, such as an `extern`
        // function of another module, so its declaration is visible outside the module as
        // well. LLVM rejects a declaration with any other linkage.
        uint32_t funcAttributes = 0;
        if (isDeclExternallyVisible(func) || !isDefinition(func))
        {
            funcAttributes |= SLANG_LLVM_FUNC_ATTR_EXTERNALLYVISIBLE;

            // An image exports only its `[DllExport]` functions, and it does so whatever kind of
            // image it is: a library that an executable loads finds the function in the
            // executable. `export` and `__extern_cpp` decide the linkage and the name of a
            // function, not whether the code that loads the image can see it, and an entry
            // point is no export either.
            if (isDllExportDefinition(func))
            {
                // The builder of a library without `createLLVMBuilder_V4` ignores the attribute,
                // and `checkBuilderVersion` has rejected a module with a `[DllExport]` function
                // for such a library.
                SLANG_RELEASE_ASSERT(builderHasVersion4);
                funcAttributes |= SLANG_LLVM_FUNC_ATTR_EXPORTED;
            }
        }

        // Attach attributes based on decorations!
        if (func->findDecoration<IRReadNoneDecoration>())
            funcAttributes |= SLANG_LLVM_FUNC_ATTR_READNONE;
        if (func->findDecoration<IRForceInlineDecoration>())
            funcAttributes |= SLANG_LLVM_FUNC_ATTR_ALWAYSINLINE;
        if (func->findDecoration<IRNoInlineDecoration>())
            funcAttributes |= SLANG_LLVM_FUNC_ATTR_NOINLINE;

        LLVMInst* llvmFunc = builder->declareFunction(llvmFuncType, linkageName, funcAttributes);

        auto pp = func->getFirstParam();
        for (UInt i = 0; i < funcType->getParamCount(); ++i)
        {
            auto llvmArg = builder->getFunctionArg(llvmFunc, int(i));
            auto paramType = funcType->getParamType(i);

            uint32_t attributes = 0;
            CharSlice argLinkageName, argPrettyName;
            if (pp)
            {
                // Aliasing out and reference parameters are UB in Slang, and
                // telling this to LLVM should help with optimization.
                if (as<IROutParamType>(paramType))
                {
                    attributes = SLANG_LLVM_ATTR_WRITEONLY | SLANG_LLVM_ATTR_NOALIAS;
                }
                else if (as<IRBorrowInParamType>(paramType))
                {
                    attributes = SLANG_LLVM_ATTR_READONLY | SLANG_LLVM_ATTR_NOALIAS;
                }
                else if (as<IRBorrowInOutParamType>(paramType))
                {
                    attributes = SLANG_LLVM_ATTR_NOALIAS;
                }

                maybeGetName(&argLinkageName, &argPrettyName, pp);
                mapInstToLLVM[pp] = llvmArg;
                pp = pp->getNextParam();
            }

            builder->setArgInfo(llvmArg, argLinkageName, attributes);
        }

        // The type of a function says how the C calling convention passes each parameter,
        // also for a declaration, which has no parameter instructions.
        applyNativeCallingConvention(llvmFunc, funcType);

        mapInstToLLVM[func] = llvmFunc;
        return llvmFunc;
    }

    // The code of a function refers to an aggregate by its address, and a function that
    // follows the C calling convention receives an aggregate parameter as a value, so we store
    // each such parameter in a stack variable and let the parameter stand for the variable.
    void emitNativeAggregateParams(IRFunc* func, LLVMInst* llvmFunc)
    {
        builder->insertIntoBlock(stackHeaderBlock);

        UInt i = 0;
        for (auto pp = func->getFirstParam(); pp; pp = pp->getNextParam(), ++i)
        {
            auto paramType = pp->getDataType();
            if (!types->isAggregateType(paramType))
                continue;

            auto sizeAlignment = types->getSizeAndAlignment(paramType, defaultPointerRules);
            LLVMInst* llvmVar =
                builder->emitAlloca(sizeAlignment.getStride(), sizeAlignment.alignment);
            emitNativeAggregateStore(llvmVar, builder->getFunctionArg(llvmFunc, int(i)), paramType);
            mapInstToLLVM[pp] = llvmVar;
        }
    }

    // Declares the global variable in LLVM IR and sets an initializer for it
    // if it is trivial.
    LLVMInst* emitGlobalVarDecl(IRGlobalVar* var)
    {
        IRPtrType* ptrType = var->getDataType();

        IRSizeAndAlignment sizeAndAlignment =
            types->getSizeAndAlignment(ptrType->getValueType(), defaultPointerRules);

        auto firstBlock = var->getFirstBlock();
        LLVMInst* llvmVar = nullptr;

        if (firstBlock)
        {
            auto returnInst = as<IRReturn>(firstBlock->getTerminator());
            if (returnInst)
            {
                // If the initializer is constant, we can emit that to the
                // variable directly.
                IRInst* val = returnInst->getVal();
                if (auto constantValue = maybeEmitConstant(val))
                {
                    // Easy case, it's just a constant in LLVM.
                    llvmVar = builder->declareGlobalVariable(
                        constantValue,
                        sizeAndAlignment.alignment,
                        isDeclExternallyVisible(var));
                }
            }
        }

        if (!llvmVar)
        {
            // No initializer, so emit it untyped.
            llvmVar = builder->declareGlobalVariable(
                sizeAndAlignment.getStride(),
                sizeAndAlignment.alignment,
                isDeclExternallyVisible(var));
            if (firstBlock)
                deferredGlobalVars.add(var);
        }

        CharSlice linkageName, prettyName;
        if (maybeGetName(&linkageName, &prettyName, var))
            builder->setName(llvmVar, linkageName);

        mapInstToLLVM[var] = llvmVar;
        return llvmVar;
    }

    void emitGlobalDebugInfo(IRModule* irModule)
    {
        for (auto inst : irModule->getGlobalInsts())
        {
            if (auto debugSource = as<IRDebugSource>(inst))
            {
                auto filename = as<IRStringLit>(debugSource->getFileName())->getStringSlice();

                String path = Path::getParentDirectory(filename);
                String file = Path::getFileName(filename);

                instToDebugLLVM[inst] = builder->getDebugFile(
                    CharSlice(file),
                    CharSlice(path),
                    getStringLitAsSlice(debugSource->getSource()));
            }
        }
    }

    void emitGlobalDeclarations(IRModule* irModule)
    {
        for (auto inst : irModule->getGlobalInsts())
        {
            if (auto func = as<IRFunc>(inst))
            {
                // A function without a body that has an intrinsic definition for the target
                // has no parameters that the definition could name, so it is not a function
                // of the LLVM module. The first call of it creates one from the types of its
                // arguments (see `kIROp_Call`).
                if (isIntrinsicWithoutBody(func))
                    continue;
                ensureFuncDecl(func);
            }
            else if (auto globalVar = as<IRGlobalVar>(inst))
                emitGlobalVarDecl(globalVar);
        }
    }

    String expandIntrinsic(
        IRInst* intrinsicInst,
        IRFunc* parentFunc,
        UnownedStringSlice intrinsicText)
    {
        String expanded;

        auto resultType = parentFunc->getResultType();

        char const* cursor = intrinsicText.begin();
        char const* end = intrinsicText.end();

        auto parseNumber = [&]()
        {
            char d = *cursor;
            SLANG_RELEASE_ASSERT(CharUtil::isDigit(d));
            UInt n = 0;
            while (CharUtil::isDigit(d))
            {
                n = n * 10 + (d - '0');
                cursor++;
                if (cursor == end)
                    break;
                d = *cursor;
            }
            return n;
        };

        while (cursor < end)
        {
            // Indicates the start of a 'special' sequence
            if (*cursor == '$')
            {
                cursor++;
                SLANG_RELEASE_ASSERT(cursor < end);
                char d = *cursor++;
                switch (d)
                {
                case 'S':
                case 'T':
                    // Value type of parameter
                    {
                        IRType* type = nullptr;
                        if (*cursor == 'R')
                        {
                            // Get the return type of the call
                            cursor++;
                            type = resultType;
                        }
                        else
                        {
                            UInt argIndex = parseNumber();
                            SLANG_RELEASE_ASSERT(argIndex < parentFunc->getParamCount());
                            type = parentFunc->getParamType(argIndex);
                        }

                        if (d == 'S')
                        {
                            IRSizeAndAlignment sizeAndAlignment =
                                types->getSizeAndAlignment(type, defaultPointerRules);
                            expanded.append(sizeAndAlignment.getStride());
                        }
                        else
                        {
                            auto llvmType = types->getValueType(type);
                            builder->printType(expanded, llvmType);
                        }
                    }
                    break;
                case '_': // '_<number>' excludes the type name
                case '0':
                case '1':
                case '2':
                case '3':
                case '4':
                case '5':
                case '6':
                case '7':
                case '8':
                case '9':
                    // Function parameter.
                    {
                        if (d != '_')
                            --cursor;
                        UInt argIndex = parseNumber();
                        SLANG_RELEASE_ASSERT(argIndex < parentFunc->getParamCount());
                        IRParam* param = nullptr;

                        for (IRParam* p : parentFunc->getParams())
                        {
                            if (argIndex == 0)
                            {
                                param = p;
                                break;
                            }
                            argIndex--;
                        }

                        auto llvmParam = findValue(param);
                        builder->printValue(expanded, llvmParam, d != '_');
                    }
                    break;
                case '[':
                    // Type operand
                    {
                        bool sizeQuery = false;
                        if (*cursor == 'S')
                        {
                            // '[S<number>]' returns the size of the type.
                            sizeQuery = true;
                            cursor++;
                        }
                        UInt argIndex = parseNumber() + 1;

                        SLANG_RELEASE_ASSERT(argIndex < intrinsicInst->getOperandCount());

                        auto arg = intrinsicInst->getOperand(argIndex);

                        IRType* argType = as<IRType>(arg);

                        if (sizeQuery)
                        {
                            IRSizeAndAlignment sizeAndAlignment =
                                types->getSizeAndAlignment(argType, defaultPointerRules);
                            expanded.append(sizeAndAlignment.getStride());
                        }
                        else
                        {
                            auto llvmType = types->getValueType(argType);
                            builder->printType(expanded, llvmType);
                        }

                        SLANG_ASSERT(*cursor == ']');
                        cursor++;
                    }
                    break;
                default:
                    SLANG_UNEXPECTED("bad format in intrinsic definition");
                    break;
                }
            }
            else
            {
                expanded.appendChar(*cursor);
                cursor++;
            }
        }

        // If the inline IR contains an assignment to %result, we assume that a
        // corresponding return instruction needs to be added automatically.
        bool hasReturnValue = as<IRVoidType>(resultType) == nullptr;
        bool resultFound = expanded.indexOf("%result") >= 0;

        if (!hasReturnValue || resultFound)
        {
            expanded.append("\nret ");
            if (hasReturnValue)
            {
                auto llvmResultType = types->getValueType(resultType);
                builder->printType(expanded, llvmResultType);
                expanded.append(" %result");
            }
            else
                expanded.append("void");
        }

        return expanded;
    }

    // If the Slang IR function containing a target intrinsic is not fully
    // specialized, this function creates a new concrete function based on the
    // call.
    IRFunc* createTargetIntrinsicFunc(IRCall* callInst)
    {
        IRBuilder irBuilder(callInst->getModule());

        auto resultType = callInst->getDataType();
        List<IRType*> paramTypes;

        for (IRInst* arg : callInst->getArgsList())
        {
            paramTypes.add(arg->getDataType());
        }

        IRFuncType* funcType =
            irBuilder.getFuncType(paramTypes.getCount(), paramTypes.begin(), resultType);
        IRFunc* func = irBuilder.createFunc();
        func->setFullType(funcType);

        irBuilder.setInsertInto(func);
        IRBlock* headerBlock = irBuilder.emitBlock();
        irBuilder.setInsertInto(headerBlock);

        for (IRInst* arg : callInst->getArgsList())
        {
            irBuilder.emitParam(arg->getDataType());
        }
        return func;
    }

    // This function inserts the given LLVM IR in the global scope.
    void emitTargetIntrinsicFunction(
        IRFunc* func,
        LLVMInst*& llvmFunc,
        IRInst* intrinsicInst,
        UnownedStringSlice intrinsicDef)
    {
        String llvmTextIR = expandIntrinsic(intrinsicInst, func, intrinsicDef);

        llvmFunc = builder->emitInlineIRFunction(
            llvmFunc,
            CharSlice(llvmTextIR.begin(), llvmTextIR.getLength()));
        mapInstToLLVM[func] = llvmFunc;
    }

    void emitGlobalValueWithCode(
        IRGlobalValueWithCode* code,
        LLVMInst* llvmFunc,
        FuncEpilogueCallback epilogueCallback)
    {
        sortBlocksInFunc(code);

        // Create all blocks first, so that branch instructions can refer
        // to blocks that haven't been filled in yet.
        for (auto irBlock : code->getBlocks())
        {
            LLVMInst* llvmBlock = builder->emitBlock(llvmFunc);
            mapInstToLLVM[irBlock] = llvmBlock;
        }

        // Then, fill in the blocks. Lucky for us, there is pretty much a
        // 1:1 correspondence between Slang IR blocks and LLVM IR blocks, so
        // this is straightforward.
        for (auto irBlock : code->getBlocks())
        {
            currentBlock = mapInstToLLVM.getValue(irBlock);
            builder->insertIntoBlock(currentBlock);

            // Then, add the regular instructions.
            for (auto irInst : irBlock->getOrdinaryInsts())
            {
                auto llvmInst = emitLLVMInstruction(irInst, epilogueCallback);
                if (llvmInst)
                    mapInstToLLVM[irInst] = llvmInst;
            }
        }
        currentBlock = nullptr;
    }

    void emitFuncDefinition(IRFunc* func)
    {
        LLVMInst* llvmFunc = ensureFuncDecl(func);
        debugInlinedScope = false;

        UnownedStringSlice intrinsicDef;
        IRInst* intrinsicInst;
        bool intrinsic = Slang::findTargetIntrinsicDefinition(
            func,
            codeGenContext->getTargetReq()->getTargetCaps(),
            intrinsicDef,
            intrinsicInst);
        if (intrinsic)
            emitTargetIntrinsicFunction(func, llvmFunc, intrinsicInst, intrinsicDef);

        LLVMDebugNode* llvmDebugFunc = nullptr;
        if (debug)
        {
            IRDebugFunction* debugFunc = nullptr;
            if (auto debugFuncDecoration = func->findDecoration<IRDebugFuncDecoration>())
                debugFunc = as<IRDebugFunction>(debugFuncDecoration->getDebugFunc());
            llvmDebugFunc = ensureDebugFunc(func, debugFunc);
        }

        builder->beginFunction(llvmFunc, llvmDebugFunc);

        if (!intrinsic)
        {
            // Aggregate return types are turned into an extra parameter instead of
            // a return value, so `storeArg` and `epilogue` are used to route the
            // ostensible return value into that parameter.
            //
            // A function that follows the C calling convention returns an aggregate as a
            // value instead, and takes its aggregate parameters as values.
            const bool followsCConvention =
                func->getDataType()->findAttr<IRNativeCallingConventionAttr>() != nullptr;

            LLVMInst* storeArg = nullptr;
            if (!followsCConvention && types->isAggregateType(func->getResultType()))
                storeArg = builder->getFunctionArg(llvmFunc, int(func->getParamCount()));

            auto epilogue = [&](IRReturn* ret) -> LLVMInst*
            {
                auto val = ret->getVal();
                if (storeArg)
                {
                    emitStore(storeArg, findValue(val), val->getDataType(), defaultPointerRules);
                    return builder->emitReturn();
                }
                if (followsCConvention && types->isAggregateType(val->getDataType()))
                {
                    return builder->emitReturn(
                        emitNativeAggregateLoad(findValue(val), val->getDataType()));
                }

                return nullptr;
            };

            stackHeaderBlock = builder->emitBlock(llvmFunc);
            if (followsCConvention)
                emitNativeAggregateParams(func, llvmFunc);

            emitGlobalValueWithCode(func, llvmFunc, epilogue);

            // Finally, we need no more stack variables and can make the
            // alloca header jump into the actual entry block.
            builder->insertIntoBlock(stackHeaderBlock);
            builder->emitBranch(mapInstToLLVM.getValue(func->getFirstBlock()));
            stackHeaderBlock = nullptr;
        }

        builder->endFunction(llvmFunc);

        // We need to emit the dispatching functions for entry points so that
        // they can be called.
        auto entryPointDecor = func->findDecoration<IREntryPointDecoration>();
        if (entryPointDecor && entryPointDecor->getProfile().getStage() == Stage::Compute)
        {
            auto groupName = String(entryPointDecor->getName()->getStringSlice());
            auto numThreadsDecor = func->findDecoration<IRNumThreadsDecoration>();

            LLVMInst* groupFunc = builder->emitComputeEntryPointWorkGroup(
                llvmFunc,
                getStringLitAsSlice(entryPointDecor->getName()),
                numThreadsDecor ? int(getIntVal(numThreadsDecor->getX())) : 1,
                numThreadsDecor ? int(getIntVal(numThreadsDecor->getY())) : 1,
                numThreadsDecor ? int(getIntVal(numThreadsDecor->getZ())) : 1,
                32);

            auto entryPointName = entryPointDecor->getName();
            builder->emitComputeEntryPointDispatcher(
                groupFunc,
                getStringLitAsSlice(entryPointName));
        }
    }

    void emitGlobalFunctions(IRModule* irModule)
    {
        // Use a separate worklist so that if new functions get added, they
        // won't get iterated over. That can happen in some circumstances with
        // __target_intrinsic.
        List<IRInst*> workList;
        for (auto inst : irModule->getGlobalInsts())
        {
            workList.add(inst);
        }

        for (auto inst : workList)
        {
            if (auto func = as<IRFunc>(inst))
            {
                if (isDefinition(func))
                    emitFuncDefinition(func);
            }
        }
    }

    // Declares the function that holds the initializers of the global variables.
    LLVMInst* declareGlobalInitializerFunc()
    {
        // The startup code of a C runtime library runs the functions that a module registers
        // as global constructors (llvm.global_ctors).
        if (doesTargetRequireLinkingWithCRT(codeGenContext->getTargetFormat()))
            return builder->declareGlobalConstructor();

        // A freestanding image has no such code, so its entry point calls the function, and
        // the module does not register it.
        LLVMInst* func = builder->declareFunction(
            builder->getFunctionType(builder->getVoidType(), Slice<LLVMType*>(nullptr, 0)),
            CharSlice("__slang_global_constructor"),
            0);
        builder->beginFunction(func, nullptr);
        return func;
    }

    // Emits all global initializers within a function that gets called during
    // the initialization of the program / library.
    void emitGlobalInstructionCtor()
    {
        if (deferredGlobalInsts.getCount() == 0 && deferredGlobalVars.getCount() == 0)
            return;

        globalConstructor = declareGlobalInitializerFunc();

        stackHeaderBlock = builder->emitBlock(globalConstructor);

        // The constructor runs the promoted global instructions first, in `initBlock`, and
        // then the global variables with non-trivial initializers. So a constant whose
        // initializer has an effect gets its value ahead of every global variable, wherever
        // the module declares it; the C-like emitters define such a constant ahead of the
        // global variables as well. We emit the code of the variables first, because it can
        // promote a global instruction that no function uses, and `initBlock` must store the
        // value of every promoted instruction.
        LLVMInst* initBlock = builder->emitBlock(globalConstructor);

        // The block that `initBlock` continues to, which is the first block of the first
        // variable.
        LLVMInst* blockAfterInit = nullptr;
        LLVMInst* prevBlock = nullptr;
        for (auto globalVar : deferredGlobalVars)
        {
            LLVMInst* llvmVar = mapInstToLLVM.getValue(globalVar);

            LLVMInst* afterBlock = builder->emitBlock(globalConstructor);

            auto epilogue = [&](IRReturn* ret) -> LLVMInst*
            {
                auto val = ret->getVal();
                emitStore(llvmVar, findValue(val), val->getDataType(), defaultPointerRules);
                return builder->emitBranch(afterBlock);
            };
            emitGlobalValueWithCode(globalVar, globalConstructor, epilogue);

            // Generate jump from prevBlock to firstBlock
            LLVMInst* llvmFirstBlock = mapInstToLLVM.getValue(globalVar->getFirstBlock());
            if (prevBlock)
            {
                builder->insertIntoBlock(prevBlock);
                builder->emitBranch(llvmFirstBlock);
            }
            else
            {
                blockAfterInit = llvmFirstBlock;
            }

            prevBlock = afterBlock;
        }

        if (prevBlock)
        {
            builder->insertIntoBlock(prevBlock);
            builder->emitReturn();
        }

        // Then, emit the promoted global instructions.
        builder->insertIntoBlock(initBlock);
        currentBlock = initBlock;
        inlineGlobalInstructions = true;

        for (auto [inst, globalVar] : deferredGlobalInsts)
        {
            // Emit the instructions needed to construct the value, and store
            // the results into the variable as appropriate. Several of the promoted
            // instructions can use the same call with an effect, and `findValue` emits
            // such a call only once (`globalConstructorCallResults`).
            auto llvmInst = findValue(inst);
            emitStore(globalVar, llvmInst, inst->getDataType(), defaultPointerRules);
        }

        inlineGlobalInstructions = false;
        currentBlock = nullptr;

        builder->insertIntoBlock(initBlock);
        if (blockAfterInit)
            builder->emitBranch(blockAfterInit);
        else
            builder->emitReturn();

        builder->insertIntoBlock(stackHeaderBlock);
        builder->emitBranch(initBlock);
        stackHeaderBlock = nullptr;
    }

    // The functions from here to `emitImageStartup` emit what an executable or a shared library
    // needs in order to start.
    //
    // An image that links the C library of the system starts in the startup code of that
    // library, which runs the global constructors that the module registers and calls `main`.
    // The module needs nothing more. A freestanding image links no C runtime library, so
    // nothing runs before the code of the module: the module defines the entry point of the
    // image, which calls the global constructor and, in an executable, calls `main` and ends
    // the process. Such a module does not register the constructor
    // (`declareGlobalInitializerFunc`). The link names the entry point to the linker
    // (`CodeGenContext::linkLLVMObjectCodeWithDownstream`). `doesTargetRequireLinkingWithCRT`
    // tells the two kinds of image apart, and docs/llvm-target.md describes the images of each
    // platform.

    // Returns the function of the module whose linkage name is `main`, which is the name that
    // `export __extern_cpp int main(...)` gets, or null if the module does not define one.
    IRFunc* findMainFunc(IRModule* irModule)
    {
        for (auto inst : irModule->getGlobalInsts())
        {
            auto func = as<IRFunc>(inst);
            if (!func || !isDefinition(func))
                continue;

            CharSlice linkageName, prettyName;
            if (maybeGetName(&linkageName, &prettyName, func) &&
                asStringSlice(linkageName) == toSlice("main"))
                return func;
        }
        return nullptr;
    }

    // Checks that `mainFunc` is `int main()` or `int main(int argc, NativeString* argv)`, the
    // two ways in which the startup code of an executable calls `main`, and reports an error
    // for any other signature. `outTakesArguments` tells which of the two it is.
    SlangResult checkMainFuncSignature(IRFunc* mainFunc, bool& outTakesArguments)
    {
        auto mainType = as<IRFuncType>(mainFunc->getDataType());
        const UInt paramCount = mainType->getParamCount();

        bool takesArguments = false;
        if (paramCount == 2)
        {
            auto argvType = as<IRPtrType>(mainType->getParamType(1));
            takesArguments = mainType->getParamType(0)->getOp() == kIROp_IntType && argvType &&
                             argvType->getValueType()->getOp() == kIROp_NativeStringType;
        }

        const bool hasSupportedParams = paramCount == 0 || takesArguments;
        if (!hasSupportedParams || mainType->getResultType()->getOp() != kIROp_IntType)
        {
            getSink()->diagnose(
                Diagnostics::ExecutableMainSignatureNotSupported{.location = mainFunc->sourceLoc});
            return SLANG_FAIL;
        }

        outTakesArguments = takesArguments;
        return SLANG_OK;
    }

    // Declares the function `name` that the image takes from outside of the module, such as a
    // function of `slang-rt`. It has the calling convention of C.
    LLVMInst* declareExternalFunction(
        const char* name,
        LLVMType* resultType,
        Slice<LLVMType*> paramTypes)
    {
        return builder->declareFunction(
            builder->getFunctionType(resultType, paramTypes),
            CharSlice(name),
            SLANG_LLVM_FUNC_ATTR_EXTERNALLYVISIBLE);
    }

    // Begins the function at which a freestanding image starts, and returns it. The caller
    // emits its code into `outFirstBlock`.
    LLVMInst* beginFreestandingImageEntryPoint(
        LLVMType* resultType,
        Slice<LLVMType*> paramTypes,
        LLVMInst*& outFirstBlock)
    {
        LLVMInst* entryPoint = builder->declareFunction(
            builder->getFunctionType(resultType, paramTypes),
            asCharSlice(getLLVMFreestandingImageEntryPointName()),
            SLANG_LLVM_FUNC_ATTR_EXTERNALLYVISIBLE);
        builder->beginFunction(entryPoint, nullptr);
        outFirstBlock = builder->emitBlock(entryPoint);
        builder->insertIntoBlock(outFirstBlock);
        return entryPoint;
    }

    // Emits the function at which a freestanding executable starts. The function does the work
    // that the startup code of a C runtime library does for other executables: it runs the
    // initializers of the global variables, calls `main`, and ends the process with the result
    // of `main`. `mainFunc` is the function `main` of the module, or null if the module does
    // not define it, and `mainTakesArguments` is what `checkMainFuncSignature` found.
    void emitFreestandingExecutableEntryPoint(IRFunc* mainFunc, bool mainTakesArguments)
    {
        LLVMType* voidType = builder->getVoidType();
        LLVMType* ptrType = builder->getPointerType();
        const Slice<LLVMType*> noParams(nullptr, 0);

        // An executable without `main` fails to link, as it does when the C++ compiler builds
        // it, so the entry point calls `main` whether or not the module defines it.
        LLVMInst* llvmMain = mainFunc ? ensureFuncDecl(mainFunc)
                                      : declareExternalFunction("main", int32Type, noParams);

        LLVMInst* getArgc = nullptr;
        LLVMInst* getArgv = nullptr;
        if (mainTakesArguments)
        {
            getArgc = declareExternalFunction("_slang_rt_get_argc", int32Type, noParams);
            getArgv = declareExternalFunction("_slang_rt_get_argv", ptrType, noParams);
        }
        LLVMInst* exitProcess =
            declareExternalFunction("_slang_rt_exit", voidType, Slice<LLVMType*>(&int32Type, 1));

        LLVMInst* block = nullptr;
        LLVMInst* entryPoint = beginFreestandingImageEntryPoint(voidType, noParams, block);

        const Slice<LLVMInst*> noArgs(nullptr, 0);
        if (globalConstructor)
            builder->emitCall(globalConstructor, noArgs);

        LLVMInst* exitCode = nullptr;
        if (mainTakesArguments)
        {
            LLVMInst* mainArgs[] = {
                builder->emitCall(getArgc, noArgs),
                builder->emitCall(getArgv, noArgs)};
            exitCode = builder->emitCall(llvmMain, Slice<LLVMInst*>(mainArgs, 2));
        }
        else
        {
            exitCode = builder->emitCall(llvmMain, noArgs);
        }

        // The entry point must not return: a process whose first thread returns keeps running
        // while it has other threads, and nothing would flush the output of `printf`.
        builder->emitCall(exitProcess, Slice<LLVMInst*>(&exitCode, 1));
        builder->emitUnreachable();
        builder->endFunction(entryPoint);
    }

    // Emits the function that the loader calls when it loads or unloads a freestanding shared
    // library, and for each thread that starts or ends. The function runs the initializers of
    // the global variables when the process loads the library.
    void emitFreestandingSharedLibraryEntryPoint()
    {
        LLVMType* ptrType = builder->getPointerType();

        // The loader passes the module handle, the reason for the call, and a reserved pointer,
        // and it expects a nonzero result for a library that loaded.
        LLVMType* paramTypes[] = {ptrType, int32Type, ptrType};
        LLVMInst* firstBlock = nullptr;
        LLVMInst* entryPoint = beginFreestandingImageEntryPoint(
            int32Type,
            Slice<LLVMType*>(paramTypes, 3),
            firstBlock);

        if (globalConstructor)
        {
            LLVMInst* initBlock = builder->emitBlock(entryPoint);
            LLVMInst* endBlock = builder->emitBlock(entryPoint);

            // The reason 1 (`DLL_PROCESS_ATTACH`) is the call for the load of the library.
            LLVMInst* isProcessAttach = builder->emitCompareOp(
                LLVMCompareOp::Equal,
                builder->getFunctionArg(entryPoint, 1),
                false,
                builder->getConstantInt(int32Type, 1),
                false);
            builder->emitCondBranch(isProcessAttach, initBlock, endBlock);

            builder->insertIntoBlock(initBlock);
            builder->emitCall(globalConstructor, Slice<LLVMInst*>(nullptr, 0));
            builder->emitBranch(endBlock);

            builder->insertIntoBlock(endBlock);
        }

        builder->emitReturn(builder->getConstantInt(int32Type, 1));
        builder->endFunction(entryPoint);
    }

    // Defines the symbol `_fltused`, which the linker requires in an image that has
    // floating-point code and which the C runtime library defines in other images. Every
    // freestanding image defines it, with or without such code: the four bytes of the symbol
    // cost less than a search of the module for floating-point code.
    void defineFltused()
    {
        const int64_t size = 4;
        const int64_t alignment = 4;
        const bool externallyVisible = true;
        LLVMInst* fltused = builder->declareGlobalVariable(size, alignment, externallyVisible);
        builder->setName(fltused, CharSlice("_fltused"));
    }

    // Adds the symbol aliases with which a freestanding image takes the functions of the C
    // library from `slang-rt`, which exports each function `name` as `_slang_rt_name`
    // (slang-rt-c-library.h).
    void addCLibrarySymbolAliases()
    {
        // The aliases travel in the object code, as options that the linker reads from it. The
        // command line of the link has a length limit, 8191 characters when `cmd.exe` starts
        // the compiler, which a list that grows would exceed.
#define SLANG_RT_C_FUNCTION(cName, rtName) \
    builder->addSymbolAlias(CharSlice(#cName), CharSlice(#rtName));
        SLANG_RT_C_LIBRARY_FUNCTIONS
#undef SLANG_RT_C_FUNCTION
    }

    // Checks the `main` of an executable on every platform, and fails if the startup code
    // cannot call it. For a freestanding image, the function then emits the entry point. It
    // emits nothing for an image that the C library of the system starts, and nothing for a
    // target that is not an executable or a shared library.
    SlangResult emitImageStartup(IRModule* irModule)
    {
        const bool isExecutable =
            codeGenContext->getTargetFormat() == CodeGenTarget::HostExecutable;

        // The startup code calls `main` in one of two ways on every platform, whether that
        // code is the entry point below or the C runtime library of the system.
        IRFunc* mainFunc = isExecutable ? findMainFunc(irModule) : nullptr;
        bool mainTakesArguments = false;
        if (mainFunc)
            SLANG_RETURN_ON_FAIL(checkMainFuncSignature(mainFunc, mainTakesArguments));

        if (doesTargetRequireLinkingWithCRT(codeGenContext->getTargetFormat()))
            return SLANG_OK;

        defineFltused();
        addCLibrarySymbolAliases();
        if (isExecutable)
            emitFreestandingExecutableEntryPoint(mainFunc, mainTakesArguments);
        else
            emitFreestandingSharedLibraryEntryPoint();
        return SLANG_OK;
    }

    // Returns, in the words of a diagnostic, what makes `inst` need a builder of version 4, or
    // null if a builder of version 3 emits `inst` as well.
    static const char* getFeatureOfBuilderVersion4(IRInst* inst)
    {
        if (as<IRAtomicOperation>(inst))
            return "an atomic operation";
        switch (inst->getOp())
        {
        case kIROp_Call:
            return isCallThroughAddress(cast<IRCall>(inst))
                       ? "a call through the address of a function"
                       : nullptr;
        case kIROp_Func:
            // The builder exports a function from an image from version 4 on.
            return isDllExportDefinition(cast<IRFunc>(inst)) ? "a [DllExport] function" : nullptr;
        default:
            return nullptr;
        }
    }

    // Reports `inst` if it needs a builder of version 4, and returns whether it does.
    bool diagnoseIfNeedsBuilderVersion4(IRInst* inst)
    {
        auto feature = getFeatureOfBuilderVersion4(inst);
        if (!feature)
            return false;
        getSink()->diagnose(Diagnostics::SlangLlvmLibraryLacksBuilder{
            .functionName = "createLLVMBuilder_V4",
            .neededBy = feature,
            .location = inst->sourceLoc});
        return true;
    }

    // Fails, with a diagnostic, if the code of `irModule` needs a builder of version 4 and the
    // `slang-llvm` library that we loaded has none.
    SlangResult checkBuilderVersion(IRModule* irModule)
    {
        if (builderHasVersion4)
            return SLANG_OK;

        // An older library is a state of the installation, not a defect of the compiler, so we
        // report an ordinary error before we emit anything, rather than an internal error at
        // the call of the missing method. We report the first instruction only, because every
        // one of them has the same remedy.
        for (auto globalInst : irModule->getGlobalInsts())
        {
            if (diagnoseIfNeedsBuilderVersion4(globalInst))
                return SLANG_FAIL;
            auto code = as<IRGlobalValueWithCode>(globalInst);
            if (!code)
                continue;
            for (auto block : code->getBlocks())
            {
                for (auto inst : block->getChildren())
                {
                    if (diagnoseIfNeedsBuilderVersion4(inst))
                        return SLANG_FAIL;
                }
            }
        }
        return SLANG_OK;
    }

    // Emits `irModule` and the startup code of the image into the LLVM module of the builder,
    // after a successful `init`. The function fails after it reports a diagnostic, and the
    // caller then does not ask the builder for output.
    SlangResult processModule(IRModule* irModule)
    {
        SLANG_RETURN_ON_FAIL(checkBuilderVersion(irModule));

        {
            IRBuilder irBuilder(irModule);
            defaultPointerRules = getTypeLayoutRuleForBuffer(
                codeGenContext->getTargetProgram(),
                irBuilder.getPtrType(irBuilder.getVoidType()));
        }

        emitGlobalDebugInfo(irModule);
        emitGlobalDeclarations(irModule);
        emitGlobalFunctions(irModule);
        emitGlobalInstructionCtor();
        SLANG_RETURN_ON_FAIL(emitImageStartup(irModule));

        // Some debug types may have been left as forward declared if they
        // were self-referential (e.g., struct containing a pointer to itself).
        // We have to resolve these last.
        for (auto [fwdDecl, concrete] : types->forwardDeclaredDebugTypes)
            builder->replaceDebugForwardDeclareType(fwdDecl, concrete);
        return SLANG_OK;
    }
};

SlangResult emitLLVMAssemblyFromIR(
    CodeGenContext* codeGenContext,
    IRModule* irModule,
    IArtifact** outArtifact)
{
    LLVMEmitter emitter;
    SLANG_RETURN_ON_FAIL(emitter.init(codeGenContext));
    SLANG_RETURN_ON_FAIL(emitter.processModule(irModule));
    ComPtr<IArtifact> artifact;
    SlangResult result = emitter.builder->generateAssembly(artifact.writeRef());
    SLANG_RETURN_ON_FAIL(emitter.checkBuilderResult(result, artifact));
    *outArtifact = artifact.detach();
    return SLANG_OK;
}

SlangResult emitLLVMObjectFromIR(
    CodeGenContext* codeGenContext,
    IRModule* irModule,
    IArtifact** outArtifact)
{
    LLVMEmitter emitter;
    SLANG_RETURN_ON_FAIL(emitter.init(codeGenContext));
    SLANG_RETURN_ON_FAIL(emitter.processModule(irModule));
    ComPtr<IArtifact> artifact;
    SlangResult result = emitter.builder->generateObjectCode(artifact.writeRef());
    SLANG_RETURN_ON_FAIL(emitter.checkBuilderResult(result, artifact));
    *outArtifact = artifact.detach();
    return SLANG_OK;
}

SlangResult emitLLVMJITFromIR(
    CodeGenContext* codeGenContext,
    IRModule* irModule,
    IArtifact** outArtifact)
{
    LLVMEmitter emitter;
    SLANG_RETURN_ON_FAIL(emitter.init(codeGenContext, true));
    SLANG_RETURN_ON_FAIL(emitter.processModule(irModule));

    // The JIT links the code against `slang-rt`, and it has no linker that would find the
    // library, so we load it here, with the shared library loader of the session, as we load
    // every other library of the compiler. A failed load is not an error of this compilation:
    // the JIT reports it if the code calls a function of the library. The builder of an older
    // `slang-llvm` library has no method that takes the library, and its JIT does not link
    // `slang-rt`.
    if (emitter.builderHasVersion4)
    {
        emitter.builder->setJITRuntimeLibrary(
            codeGenContext->getSession()->getOrLoadSlangRuntime());
    }

    ComPtr<IArtifact> artifact;
    SlangResult result = emitter.builder->generateJITLibrary(artifact.writeRef());
    SLANG_RETURN_ON_FAIL(emitter.checkBuilderResult(result, artifact));
    *outArtifact = artifact.detach();
    return SLANG_OK;
}

} // namespace Slang
