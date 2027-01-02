#include "slang-ir-check-unsupported-inst.h"

#include "slang-ir-insert-debug-value-store.h"
#include "slang-ir-sccp.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"
#include "slang/slang-rich-diagnostics.h"
#include "slang/slang-target.h"

namespace Slang
{

// Find an opaque handle type that cannot live in a function-local variable:
// a type for which `isImageSamplerOrAccelerationStructureType` holds, since
// SPIR-V forbids storing or loading those types
// (VUID-StandaloneSpirv-OpTypeImage-06924). We also search the element/field
// types of aggregates (arrays, structs, tuples), since storing an aggregate
// that contains such a handle has the same problem. Returns the leaf handle type if found (for
// diagnostics), or null otherwise. `visited` guards against cycles in
// (potentially self-referential) aggregate types, mirroring the peer helper
// `isOpaqueTypeImpl` in slang-legalize-types.cpp.
//
// Note: this is deliberately narrower than `isOpaqueType`. Buffer-backed
// resources (structured / byte-address buffers) and pointers lower to
// pointers and *can* be selected through control flow using SPIR-V variable
// pointers, so they must not be rejected here. `RayQuery`/`HitObject` are also
// excluded as they are legitimately declared as locals.
static IRType* findUnstorableOpaqueHandleType(IRType* type, HashSet<IRType*>& visited)
{
    if (!type)
        return nullptr;

    if (isImageSamplerOrAccelerationStructureType(type))
        return type;

    // Only recurse once per aggregate type to avoid cycling on self-referential
    // types.
    if (!visited.add(type))
        return nullptr;

    if (auto arrayType = as<IRArrayTypeBase>(type))
        return findUnstorableOpaqueHandleType(arrayType->getElementType(), visited);

    if (auto structType = as<IRStructType>(type))
    {
        for (auto field : structType->getFields())
        {
            if (auto found = findUnstorableOpaqueHandleType(field->getFieldType(), visited))
                return found;
        }
    }

    if (auto tupleType = as<IRTupleTypeBase>(type))
    {
        for (UInt i = 0; i < tupleType->getOperandCount(); i++)
        {
            if (auto elementType = as<IRType>(tupleType->getOperand(i)))
            {
                if (auto found = findUnstorableOpaqueHandleType(elementType, visited))
                    return found;
            }
        }
    }

    return nullptr;
}

static IRType* findUnstorableOpaqueHandleType(IRType* type)
{
    HashSet<IRType*> visited;
    return findUnstorableOpaqueHandleType(type, visited);
}

/// Return the innermost element type stored by a local variable after removing attributed wrappers
/// and homogeneous arrays.
//
// We do not inspect record fields because type legalization has already separated resources from
// programmer-declared aggregates before this check runs. Metal's `introduceExplicitGlobalContext`
// pass also creates a compiler-owned `KernelContext` local whose resource fields are valid in that
// record.
static IRType* getInnermostHomogeneousArrayElementType(IRType* type)
{
    type = as<IRType>(unwrapAttributedType(type));
    SLANG_RELEASE_ASSERT(type);
    while (auto arrayType = as<IRArrayTypeBase>(type))
    {
        type = as<IRType>(unwrapAttributedType(arrayType->getElementType()));
        SLANG_RELEASE_ASSERT(type);
    }
    return type;
}

/// Find a resource type supported by per-invocation replacement that DXBC or DXIL cannot represent
/// in mutable local storage.
//
// We descend through array layers because the downstream D3D compilers reject the local when its
// innermost element has an affected resource type. We then reuse the replacement predicate to
// recognize the resource categories supported by per-invocation replacement.
static IRType* findD3DUnsupportedLocalStorageType(IRType* type)
{
    type = getInnermostHomogeneousArrayElementType(type);
    if (isResourceValueOrArrayTypeSupportedForPerInvocationReplacement(type))
        return type;
    return nullptr;
}

/// Find a texture, image, or sampler type that Metal cannot place in mutable local storage.
//
// Metal rejects a texture, image, or sampler stored directly in `thread` storage. Structured and
// byte-address buffers are represented by pointers and are not subject to this restriction. Metal
// permits a fixed-size array with a texture, image, or sampler as its immediate element. The
// `transformByValueParamsToBorrows` pass
// uses this allowed form when a caller cannot supply an immutable address for a by-value array
// argument. It copies the argument into a local array and passes that array to the callee. An
// unsized array has no fixed amount of local storage. The current Metal storage contract permits
// exactly one fixed-size array layer and rejects nested arrays. For unsized and nested arrays, we
// inspect the innermost element. A texture, image, or sampler element makes the storage invalid. We
// remove attributed-type wrappers because they do not change the storage representation.
//
// TODO: Compile generated nested-array locals with metallib, and permit that form if the backend
// accepts its emitted representation.
static IRType* findMetalUnsupportedLocalStorageType(IRType* type)
{
    auto storageType = as<IRType>(unwrapAttributedType(type));
    SLANG_RELEASE_ASSERT(storageType);
    if (auto arrayType = as<IRArrayType>(storageType))
    {
        auto elementType = as<IRType>(unwrapAttributedType(arrayType->getElementType()));
        SLANG_RELEASE_ASSERT(elementType);
        if (as<IRResourceTypeBase>(elementType) || as<IRSamplerStateTypeBase>(elementType))
            return nullptr;
    }

    type = getInnermostHomogeneousArrayElementType(storageType);
    if (as<IRResourceTypeBase>(type) || as<IRSamplerStateTypeBase>(type))
        return type;
    return nullptr;
}

static void checkUnsupportedResourceLocals(
    IRFunc* func,
    TargetRequest* target,
    bool shouldUseD3DStorageRules,
    DiagnosticSink* sink)
{
    // The caller selects compiled D3D or Metal output. We use D3D storage rules when
    // `shouldUseD3DStorageRules` is true, and Metal storage rules otherwise.
    // We check each local variable against those rules. Resource specialization can leave a
    // resource as an SSA value, but phi elimination and parameter
    // lowering can create mutable storage for that value. We diagnose the storage, not the SSA
    // value, because the target may support passing the value without supporting a mutable local.
    // Several generated locals can refer to the same source declaration, so we report one error
    // per source location in this function.
    HashSet<SourceLoc::RawValue> diagnosedLocations;
    for (auto block : func->getBlocks())
    {
        for (auto inst : block->getChildren())
        {
            if (inst->getOp() != kIROp_Var)
                continue;

            auto pointerType = as<IRPtrTypeBase>(unwrapAttributedType(inst->getDataType()));
            SLANG_RELEASE_ASSERT(pointerType);
            auto valueType = pointerType->getValueType();
            SLANG_RELEASE_ASSERT(valueType);
            auto unsupportedType = shouldUseD3DStorageRules
                                       ? findD3DUnsupportedLocalStorageType(valueType)
                                       : findMetalUnsupportedLocalStorageType(valueType);
            if (!unsupportedType)
                continue;

            // A generated local may have no source location. We use its first use's location
            // when possible so that the diagnostic points to relevant user code. Without a
            // location, we still report the error; a missing location must not permit invalid IR.
            auto loc = inst->sourceLoc.isValid() ? inst->sourceLoc : findFirstUseLoc(inst);
            if (loc.isValid())
            {
                if (!diagnosedLocations.add(loc.getRaw()))
                    continue;
            }
            sink->diagnose(Diagnostics::OpaqueLocalStorageNotSupportedForTarget{
                .type = unsupportedType,
                .target = target->getTarget(),
                .location = loc});
        }
    }
}

void checkUnsupportedResourceLocals(IRModule* module, TargetRequest* target, DiagnosticSink* sink)
{
    // We validate resource locals for compiled D3D and Metal output after the passes that can
    // introduce local storage. This check is required even in minimum-optimization mode: skipping
    // an optimization does not make unsupported storage representable. HLSL source output is
    // excluded because its emitter can preserve the local for a downstream compiler to check.
    const bool shouldUseD3DStorageRules =
        isD3DTarget(target) && target->getTarget() != CodeGenTarget::HLSL;
    if (!shouldUseD3DStorageRules && !isMetalTarget(target))
        return;

    // We visit ordinary functions and functions returned by generics, matching the function
    // bodies that the general unsupported-instruction check examines at this compilation stage.
    for (auto globalInst : module->getGlobalInsts())
    {
        auto func = as<IRFunc>(globalInst);
        if (auto generic = as<IRGeneric>(globalInst))
            func = as<IRFunc>(findGenericReturnVal(generic));
        if (func)
            checkUnsupportedResourceLocals(func, target, shouldUseD3DStorageRules, sink);
    }
}

/// Return true if `target` rejects an instruction with opcode `op` whose operands are constants and
/// whose result is target-defined. WGSL rejects every such division, remainder and shift when the
/// shader is created, because its operands are const-expressions. The DXIL validator rejects such a
/// division or remainder, because DXC folds it to an undefined value, but HLSL masks the shift
/// count, so shifts are accepted.
static bool doesTargetRejectTargetDefinedConstantIntOp(TargetRequest* target, IROp op)
{
    if (isWGPUTarget(target))
        return true;
    if (isD3DTarget(target))
        return op == kIROp_Div || op == kIROp_IRem;
    return false;
}

/// Report E56116 for `inst` if it is an integer operation with constant operands and a
/// target-defined result that `target` rejects.
static void checkTargetDefinedConstantIntOp(
    IRInst* inst,
    TargetRequest* target,
    DiagnosticSink* sink)
{
    if (!doesTargetRejectTargetDefinedConstantIntOp(target, inst->getOp()))
        return;

    TargetDefinedConstantIntOp targetDefinedOp;
    if (!isTargetDefinedConstantIntOp(inst, targetDefinedOp))
        return;

    sink->diagnose(Diagnostics::TargetDefinedValueNotSupportedOnTarget{
        .arg0Val = targetDefinedOp.arg0Val,
        .op = targetDefinedOp.op,
        .arg1Val = targetDefinedOp.arg1Val,
        .target = target->getTarget(),
        .location = inst->sourceLoc});
}

void checkTargetDefinedConstantIntOps(IRModule* module, TargetRequest* target, DiagnosticSink* sink)
{
    if (!isWGPUTarget(target) && !isD3DTarget(target))
        return;

    // A `static const` initializer is lowered to a module-scope instruction, which the emitter
    // inlines at each use, so we check module-scope instructions as well as function bodies.
    // For example, `static const int k = INT_MIN / -1;` becomes a module-scope `div`.
    for (auto globalInst : module->getGlobalInsts())
        checkTargetDefinedConstantIntOp(globalInst, target, sink);

    overAllBlocks(
        module,
        [&](IRBlock* block)
        {
            for (auto inst : block->getChildren())
                checkTargetDefinedConstantIntOp(inst, target, sink);
        });
}

/// Report E40012 for `inst` if it is a `constexpr*TargetDefined` instruction. Lowering and SCCP
/// create these instructions only for an operation whose operands are all constants, so the
/// instruction is where constant folding failed, and the constant expressions that use it are not
/// reported separately.
static void checkUnevaluableConstExprInst(IRInst* inst, DiagnosticSink* sink)
{
    switch (inst->getOp())
    {
    case kIROp_ConstexprShlTargetDefined:
    case kIROp_ConstexprShrTargetDefined:
    case kIROp_ConstexprDivTargetDefined:
    case kIROp_ConstexprIRemTargetDefined:
        break;
    default:
        return;
    }

    for (UInt i = 0; i < inst->getOperandCount(); i++)
        SLANG_ASSERT(as<IRIntLit>(inst->getOperand(i)));

    sink->diagnose(Diagnostics::NeedCompileTimeConstant{.location = inst->sourceLoc});
}

void checkUnevaluableConstExprInsts(IRModule* module, DiagnosticSink* sink)
{
    // The instructions are hoistable, so they are usually at module scope, but we also check
    // function bodies so that the check does not depend on where the instructions are placed.
    for (auto globalInst : module->getGlobalInsts())
        checkUnevaluableConstExprInst(globalInst, sink);

    overAllBlocks(
        module,
        [&](IRBlock* block)
        {
            for (auto inst : block->getChildren())
                checkUnevaluableConstExprInst(inst, sink);
        });
}

// True if `target` is a C++/CUDA *kernel* output target. A `String` value is a
// reference to a reference-counted array of bytes, which host C++ output
// implements, and the LLVM-backed CPU path treats it as a `NativeString`. The
// C++/CUDA kernel targets implement neither, so emitting a `String` value for
// one of them would reference an undefined `String` type/method (issue #11297),
// and it must be diagnosed instead. (CUDA/PTX `String` usage is usually also
// rejected earlier by capability checks, since `String`'s members are
// `[require(cpp)]`; this is the backend-agnostic safety net.)
static bool isKernelCPPOrCUDASourceTarget(TargetRequest* target)
{
    switch (target->getTarget())
    {
    case CodeGenTarget::CPPSource:
    case CodeGenTarget::CPPHeader:
    case CodeGenTarget::PyTorchCppBinding:
    case CodeGenTarget::CUDASource:
    case CodeGenTarget::CUDAHeader:
    case CodeGenTarget::PTX:
        return true;
    case CodeGenTarget::ShaderSharedLibrary:
    case CodeGenTarget::ShaderHostCallable:
    case CodeGenTarget::ShaderObjectCode:
        // These are built from kernel C++ unless the user asks for LLVM.
        return !isCPUTargetViaLLVM(target);
    default:
        return false;
    }
}

// False for the targets on which a surviving function-typed value would be emitted as invalid
// output (issue #12367): kernel C++/CUDA, the Metal and WebGPU families, and `ShaderSharedLibrary`/
// `ShaderHostCallable`/`ShaderLLVMIR` (which lower through kernel C++). A `true` result does not
// mean the target can represent a function-typed value. HLSL and GLSL cannot either, but reject one
// loudly during emit (`E99999`), so this check need not cover them. SPIR-V is separately scoped:
// at the default optimization level it aborts in spirv-opt, but at `-O0` it can silently emit
// invalid output; closing that is tracked apart from this change.
static bool doesTargetSupportFuncTypedValue(TargetRequest* target)
{
    switch (target->getTarget())
    {
    // TODO: C++ and CUDA (the CPP*/CUDA*/PTX cases below) can represent a function pointer, so they
    // should eventually support a function-typed value and be removed from this list.
    case CodeGenTarget::CPPSource:
    case CodeGenTarget::CPPHeader:
    case CodeGenTarget::CUDASource:
    case CodeGenTarget::CUDAHeader:
    case CodeGenTarget::PTX:
    case CodeGenTarget::ShaderSharedLibrary:
    case CodeGenTarget::ShaderHostCallable:
    case CodeGenTarget::ShaderLLVMIR:
        return false;
    default:
        return !isMetalTarget(target) && !isWGPUTarget(target);
    }
}

// True if `funcType` has any parameter or result of type `String`.
static bool funcTypeReferencesStringType(IRFuncType* funcType)
{
    if (as<IRStringType>(funcType->getResultType()))
        return true;
    for (UInt i = 0; i < funcType->getParamCount(); i++)
    {
        if (as<IRStringType>(funcType->getParamType(i)))
            return true;
    }
    return false;
}

// True if `inst` produces or consumes a `String` value that requires the (host-
// only) `String` runtime. This is an inst whose result type is `String`
// (e.g. `MakeString`, or reading a `String` local), a call to a function
// whose signature takes/returns `String`, or `getStringLength`, which is what
// `String.getLength` lowers to.
//
// We key a call on the *callee's parameter type*, and `getStringLength` on its
// opcode, rather than on the types of the operands: a string literal is a
// constant of the module and not an instruction of the function, so
// `let s : String = "1"; s.getLength()` leaves no `String`-typed instruction
// besides the one that consumes the literal, and instructions that read a
// literal when the program is compiled (e.g. `getStringHash`) take a
// `String`-typed literal as well.
static bool instReferencesStringType(IRInst* inst)
{
    if (as<IRStringType>(inst->getDataType()))
        return true;

    if (inst->getOp() == kIROp_GetStringLength)
        return true;

    if (auto call = as<IRCall>(inst))
    {
        if (auto callee = call->getCalleeUse()->get())
        {
            if (auto funcType = as<IRFuncType>(callee->getFullType()))
                return funcTypeReferencesStringType(funcType);
        }
    }

    return false;
}

// Return true if `inst` is a `Constexpr*` instruction that constant folding did not evaluate.
// Specialization-constant-rate instructions also use the `Constexpr*` ops, but they are evaluated
// by the target when the pipeline is created, so they do not count as unevaluated.
static bool isUnevaluatedConstExprInst(IRInst* inst)
{
    switch (inst->getOp())
    {
    case kIROp_ConstexprAdd:
    case kIROp_ConstexprSub:
    case kIROp_ConstexprMul:
    case kIROp_ConstexprDiv:
    case kIROp_ConstexprIRem:
    case kIROp_ConstexprNeg:
    case kIROp_ConstexprShl:
    case kIROp_ConstexprShr:
    case kIROp_ConstexprBitAnd:
    case kIROp_ConstexprBitOr:
    case kIROp_ConstexprBitXor:
    case kIROp_ConstexprBitNot:
    case kIROp_ConstexprNot:
    case kIROp_ConstexprEql:
    case kIROp_ConstexprNeq:
    case kIROp_ConstexprGreater:
    case kIROp_ConstexprLess:
    case kIROp_ConstexprGeq:
    case kIROp_ConstexprLeq:
    case kIROp_ConstexprAnd:
    case kIROp_ConstexprOr:
    case kIROp_ConstexprSelect:
    case kIROp_ConstexprIntCast:
    case kIROp_ConstexprCastIntToFloat:
    case kIROp_ConstexprCastFloatToInt:
    case kIROp_ConstexprFloatCast:
    case kIROp_ConstexprCastIntToEnum:
    case kIROp_ConstexprCastEnumToInt:
    case kIROp_ConstexprEnumCast:
    case kIROp_ConstexprShlTargetDefined:
    case kIROp_ConstexprShrTargetDefined:
    case kIROp_ConstexprDivTargetDefined:
    case kIROp_ConstexprIRemTargetDefined:
        if (auto rateQualifiedType = as<IRRateQualifiedType>(inst->getFullType()))
        {
            if (as<IRSpecConstRate>(rateQualifiedType->getRate()))
                return false;
        }
        return true;

    default:
        return false;
    }
}

// Diagnose `inst` if it is an unevaluated constant expression instruction. A failed fold also
// leaves every constant expression that uses the result unevaluated, for example the comparison
// and the select in `int a[(1 << 40) == 0 ? 1 : 2]`. We report only the instruction whose
// operands were all evaluated, which is where folding failed, so that each failure is reported
// once.
void checkUnevaluatedConstExprInst(IRInst* inst, DiagnosticSink* sink)
{
    if (!isUnevaluatedConstExprInst(inst))
        return;

    for (UInt i = 0; i < inst->getOperandCount(); i++)
    {
        if (isUnevaluatedConstExprInst(inst->getOperand(i)))
            return;
    }

    sink->diagnose(Diagnostics::NeedCompileTimeConstant{.location = inst->sourceLoc});
}

void checkUnsupportedInst(TargetRequest* target, IRFunc* func, DiagnosticSink* sink)
{
    // We perform four independent checks. We diagnose unsupported function-typed values,
    // `GetArrayLength`, Khronos/WGSL opaque local storage and default construction, and `String`
    // values on kernel C++ or CUDA targets. We establish the target rules first, then scan the
    // function parameters and instructions once.

    // Resource specialization and SSA simplification run before this check. A resource value may
    // remain as an SSA instruction, which needs no local storage, or phi elimination may place it
    // in an `IRVar`. SPIR-V, GLSL, and WGSL cannot represent particular resource types in that
    // local storage. The D3D and Metal storage checks are separate so that their diagnostics also
    // run in minimum-optimization mode, which skips this general check.
    const bool shouldUseKhronosOrWGSLOpaqueDiagnostic =
        isKhronosTarget(target) || isWGPUTarget(target);
    // The `String` type has no runtime representation in kernel C++/CUDA output;
    // a use there (e.g. `let s : String = "1"; s.getLength();`) would otherwise
    // emit uncompilable code referencing an undefined `String`/method instead of
    // any diagnostic.
    const bool rejectString = isKernelCPPOrCUDASourceTarget(target);

    const bool supportsFuncTypedValue = doesTargetSupportFuncTypedValue(target);

    auto diagnoseFuncTypedValue = [&](IRInst* inst)
    {
        if (supportsFuncTypedValue || !as<IRFuncType>(unwrapArrayAndPointers(inst->getDataType())))
            return;
        // One mistake is reachable as several insts (the local, a parameter it flows to,
        // synthesized temporaries), some without a location. Reporting only those that can name a
        // position keeps it to one error per mistake instead of several pointing nowhere.
        auto loc = inst->sourceLoc.isValid() ? inst->sourceLoc : findFirstUseLoc(inst);
        if (loc.isValid())
            sink->diagnose(Diagnostics::FuncTypeNotSupportedOnTarget{.location = loc});
    };

    if (!supportsFuncTypedValue)
    {
        if (auto firstBlock = func->getFirstBlock(); firstBlock)
        {
            for (auto param : firstBlock->getParams())
                diagnoseFuncTypedValue(param);
        }
    }

    for (auto block : func->getBlocks())
    {
        for (auto inst : block->getChildren())
        {
            if (inst->getOp() == kIROp_Var)
                diagnoseFuncTypedValue(inst);

            switch (inst->getOp())
            {
            case kIROp_GetArrayLength:
                sink->diagnose(
                    Diagnostics::AttemptToQuerySizeOfUnsizedArray{.location = inst->sourceLoc});
                break;
            case kIROp_Var:
                if (shouldUseKhronosOrWGSLOpaqueDiagnostic)
                {
                    auto pointerType = as<IRPtrTypeBase>(unwrapAttributedType(inst->getDataType()));
                    SLANG_RELEASE_ASSERT(pointerType);
                    auto valueType = pointerType->getValueType();
                    SLANG_RELEASE_ASSERT(valueType);
                    if (auto opaqueType = findUnstorableOpaqueHandleType(valueType))
                    {
                        // A synthesized variable, such as one created by phi elimination, may have
                        // no source location. In that case we report the first operation that uses
                        // the storage so that the diagnostic still identifies relevant user code.
                        auto loc =
                            inst->sourceLoc.isValid() ? inst->sourceLoc : findFirstUseLoc(inst);
                        sink->diagnose(Diagnostics::OpaqueTypeInLocalVariableNotAllowedOnKhronos{
                            .type = opaqueType,
                            .location = loc});
                    }
                }
                break;
            case kIROp_DefaultConstruct:
                if (shouldUseKhronosOrWGSLOpaqueDiagnostic)
                {
                    // There is no default/zero value for an opaque handle (an
                    // image/sampler/subpass/acceleration-structure has no bit
                    // pattern we can materialize), so a `defaultConstruct` of such
                    // a type is invalid output for Khronos/WGSL. This typically
                    // arises from `Optional<Texture2D>` being lowered when a
                    // generic wrapper is instantiated with a resource type and a
                    // `none` payload is default-constructed (issue #7878); the
                    // front-end `Optional<T>` check does not fire because `T` is
                    // only known after specialization. Diagnose instead of letting
                    // the unhandled inst reach spirv-emit and abort.
                    if (auto handleType = findUnstorableOpaqueHandleType(inst->getDataType()))
                    {
                        auto loc =
                            inst->sourceLoc.isValid() ? inst->sourceLoc : findFirstUseLoc(inst);
                        sink->diagnose(Diagnostics::OpaqueTypeInLocalVariableNotAllowedOnKhronos{
                            .type = handleType,
                            .location = loc});
                    }
                }
                break;

            default:
                checkUnevaluatedConstExprInst(inst, sink);
                break;
            }

            // A `String` value has no valid lowering for a kernel C++/CUDA
            // target. Diagnose a `String`-typed result or a call into a
            // `String`-signature function (e.g. `String.getLength`) rather than
            // emitting uncompilable code referencing an undefined `String`.
            if (rejectString && instReferencesStringType(inst))
            {
                auto loc = inst->sourceLoc.isValid() ? inst->sourceLoc : findFirstUseLoc(inst);
                sink->diagnose(Diagnostics::StringTypeNotSupportedOnKernelTarget{.location = loc});
            }
        }
    }
}

// Return why MSL cannot express the floating-point atomic load, exchange, compare-exchange, min
// or max `atomic`, or nullptr if it can. Other atomic operations, and atomics whose value is not
// floating-point, also return nullptr. MSL has `atomic_float` load, exchange and compare-exchange
// on device memory only (MSL 4.1 spec, section 6.16.4), no floating-point atomic min or max, and
// integer-only texture atomics (section 6.13). For example, `Atomic<float>.load` through a device
// pointer fits, but the same load on a `groupshared Atomic<float>` does not. Device memory means
// the `Global` and `UserPointer` address spaces, which the Metal emitter prints as `device`.
static const char* getUnsupportedMetalFloatAtomicReason(IRAtomicOperation* atomic)
{
    switch (atomic->getOp())
    {
    case kIROp_AtomicLoad:
    case kIROp_AtomicExchange:
    case kIROp_AtomicCompareExchange:
    case kIROp_AtomicMin:
    case kIROp_AtomicMax:
        break;
    default:
        return nullptr;
    }
    auto valueType = atomic->getDataType();
    if (!isFloatingType(valueType))
        return nullptr;
    if (atomic->getOp() == kIROp_AtomicMin || atomic->getOp() == kIROp_AtomicMax)
        return "floating point atomic min or max";
    if (valueType->getOp() != kIROp_FloatType)
        return "floating point atomic operation on a type other than 32-bit float";
    if (getAtomicImageSubscript(atomic))
        return "floating point atomic operation on a texture";
    auto destPtrType = cast<IRPtrTypeBase>(atomic->getPtr()->getDataType());
    switch (destPtrType->getAddressSpace())
    {
    case AddressSpace::Global:
    case AddressSpace::UserPointer:
        return nullptr;
    default:
        return "floating point atomic operation outside device memory";
    }
}

// Diagnose an atomic operation on the texture element `subscript` that MSL cannot express. The
// MSL texture atomic members operate on one scalar texel, so a texture with a vector element type
// has none. An array texture takes its array index from the last component of the coordinate, so
// that coordinate must be a vector. Both diagnostics point at `subscript`, the texture access in
// the user's code.
static void checkUnsupportedMetalTextureAtomic(IRImageSubscript* subscript, DiagnosticSink* sink)
{
    auto resourceType = getImageSubscriptResourceType(subscript);
    if (auto textureType = as<IRTextureType>(resourceType))
    {
        if (as<IRVectorType>(textureType->getElementType()))
        {
            sink->diagnose(Diagnostics::UnsupportedTargetIntrinsic{
                .operation = "atomic operation on non-scalar texture",
                .location = subscript->sourceLoc});
        }
    }
    if (resourceType && getIntVal(resourceType->getIsArrayInst()) != 0 &&
        !as<IRVectorType>(subscript->getCoord()->getDataType()))
    {
        sink->diagnose(Diagnostics::UnsupportedTargetIntrinsic{
            .operation = "invalid image coordinate for atomic operation",
            .location = subscript->sourceLoc});
    }
}

// Diagnose a cooperative matrix type that the Metal emitter cannot express. The emitter writes a
// cooperative matrix as a `simdgroup_matrix`, which it supports only as an 8x8 matrix of `half` or
// `float` with subgroup scope.
static void checkUnsupportedMetalCoopMatrixType(IRCoopMatrixType* coopType, DiagnosticSink* sink)
{
    auto rows = getIntVal(coopType->getRowCount());
    auto cols = getIntVal(coopType->getColumnCount());
    if (rows != 8 || cols != 8)
    {
        sink->diagnose(Diagnostics::Unimplemented{
            .feature = "Metal cooperative matrices (simdgroup_matrix) only support 8x8 dimensions",
            .location = coopType->sourceLoc});
    }
    auto scope = getIntVal(coopType->getScope());
    if (scope != (IRIntegerValue)MemoryScope::Subgroup)
    {
        sink->diagnose(Diagnostics::Unimplemented{
            .feature = "Metal cooperative matrices (simdgroup_matrix) only support Subgroup scope",
            .location = coopType->sourceLoc});
    }
    auto elementType = coopType->getElementType();
    if (elementType->getOp() != kIROp_HalfType && elementType->getOp() != kIROp_FloatType)
    {
        sink->diagnose(Diagnostics::Unimplemented{
            .feature = "Metal cooperative matrices only support half and float element types",
            .location = coopType->sourceLoc});
    }
}

// Diagnose a cooperative matrix multiply-add that requests saturating accumulation, which the
// Metal emitter's `simdgroup_multiply_accumulate` cannot express.
static void checkUnsupportedMetalCoopMatMulAdd(IRCoopMatMulAdd* mulAdd, DiagnosticSink* sink)
{
    auto saturatingLit = as<IRBoolLit>(mulAdd->getSaturatingAccumulation());
    if (saturatingLit && saturatingLit->getValue())
    {
        sink->diagnose(Diagnostics::Unimplemented{
            .feature = "saturating accumulation for Metal cooperative matrices (simdgroup_matrix)",
            .location = mulAdd->sourceLoc});
    }
}

// Diagnose the instructions in `module` that the Metal emitter cannot express: unsupported atomic
// operations, cooperative matrix types, and saturating cooperative matrix multiply-adds. We visit
// only top-level functions because those are the bodies that the Metal emitter emits: a generic
// that remains at this point is not emitted, and its body can still hold pointers whose address
// space was never specialized. Cooperative matrix types are hoisted, deduplicated global
// instructions, so each one is checked once.
static void checkUnsupportedMetalInsts(IRModule* module, DiagnosticSink* sink)
{
    for (auto globalInst : module->getGlobalInsts())
    {
        if (auto coopType = as<IRCoopMatrixType>(globalInst))
        {
            checkUnsupportedMetalCoopMatrixType(coopType, sink);
            continue;
        }
        auto func = as<IRFunc>(globalInst);
        if (!func)
            continue;
        for (auto block : func->getBlocks())
        {
            for (auto inst : block->getChildren())
            {
                if (auto mulAdd = as<IRCoopMatMulAdd>(inst))
                {
                    checkUnsupportedMetalCoopMatMulAdd(mulAdd, sink);
                    continue;
                }
                auto atomic = as<IRAtomicOperation>(inst);
                if (!atomic)
                    continue;
                if (auto reason = getUnsupportedMetalFloatAtomicReason(atomic))
                {
                    sink->diagnose(Diagnostics::UnsupportedTargetIntrinsic{
                        .operation = reason,
                        .location = atomic->sourceLoc});
                }
                if (auto subscript = getAtomicImageSubscript(atomic))
                    checkUnsupportedMetalTextureAtomic(subscript, sink);
            }
        }
    }
}

/// Says whether a field of a struct is a use of the type of the field by the code of a program.
enum class StructFieldUse
{
    /// A field is a use of its type, whatever uses the struct of the field.
    Included,

    /// A field is not a use of its type: the code uses the type where it uses the struct.
    Excluded,
};

/// Find the location at which to report a diagnostic about `type`, and store it in `outLoc`: the
/// nearest use of `type` by the code, directly or as a part of another type, that has a location.
/// Return true if the code uses `type`; a use by debug information is not a use by the code.
static bool findBestSourceLocForDiagnostic(
    IRInst* type,
    StructFieldUse structFieldUse,
    SourceLoc& outLoc)
{
    // A type that the core module or a precompiled module declares has no location, and neither
    // do the types that are built from it, so the nearest location can be several uses away.
    // For a field of type `ArrayList<int>` in a struct of the program, the way leads from
    // `RuntimeArrayObject<int>` over `Optional<RuntimeArrayObject<int>>` and the struct
    // `ArrayList<int>` to that field.
    //
    // An entry is `type`, a type that is built from it, or an instruction without a location that
    // uses one of these. When the way to the entry leads over a field of a struct, the entry has
    // the location of the first such field, which is that of the declaration of its struct: the
    // struct is where the program names `type`.
    struct Entry
    {
        IRInst* inst;
        SourceLoc fieldLoc;
    };
    List<Entry> workList;
    HashSet<IRInst*> visited;
    workList.add(Entry{type, SourceLoc()});
    visited.add(type);

    // Debug information and a type that is built from `type` are not uses by the code. The
    // location of the nearest of them is the result if no use by the code has a location, so that
    // a type that only debug information still names is reported with a location as well.
    SourceLoc fallbackLoc;
    bool isUsedByCode = false;
    for (Index i = 0; i < workList.getCount(); i++)
    {
        auto entry = workList[i];
        for (auto use = entry.inst->firstUse; use; use = use->nextUse)
        {
            auto user = use->getUser();

            // For `p->texture`, with `p` a pointer to a struct, the address of the field has a
            // pointer type of its own. The type of `p` is the one that the program names, so an
            // instruction that computes the address of a part of pointed-to data is not a use of
            // its type.
            if (entry.inst == type && isAddressInst(user))
                continue;

            // A struct holds the type of a field through the field, so the walk goes on from the
            // struct of a field.
            auto fieldLoc = entry.fieldLoc;
            bool isUseByCode = false;
            if (auto field = as<IRStructField>(user))
            {
                if (!fieldLoc.isValid())
                    fieldLoc = field->sourceLoc;
                user = field->getParent();
                isUseByCode = structFieldUse == StructFieldUse::Included;
            }
            else
            {
                isUseByCode = !as<IRType>(user) && !isDebugInfoInst(user);
            }

            // A use can be without a location: a struct of a precompiled module has none, and
            // neither has an instruction that a pass makes, as the code that `reinterpret<T>`
            // becomes. The walk then goes on to the nearest use that has one.
            auto loc = fieldLoc.isValid() ? fieldLoc : user->sourceLoc;
            if (isUseByCode)
            {
                isUsedByCode = true;
                if (loc.isValid())
                {
                    outLoc = loc;
                    return true;
                }
            }
            else if (!fallbackLoc.isValid())
            {
                fallbackLoc = loc;
            }
            if (visited.add(user))
                workList.add(Entry{user, fieldLoc});
        }
    }
    outLoc = fallbackLoc;
    return isUsedByCode;
}

// The capability system rejects a class on an unsupported target in the front end (see
// `getDeclaredCapabilitySet`), so this check is only a backstop: it reports the classes that
// reach a back end that cannot represent them because the front-end check was turned off with
// `-ignore-capabilities`, or let the use through. The capability check lets through a class that
// a program reaches only through a struct field.
void checkUnsupportedClassTypes(IRModule* module, TargetRequest* target, DiagnosticSink* sink)
{
    if (doesTargetSupportClassInstances(target))
        return;

    for (auto globalInst : module->getGlobalInsts())
    {
        // `RuntimeArrayObject<T>` is a class without a `class` instruction: its values have a
        // type of their own.
        if (!as<IRClassDataType>(globalInst) && !as<IRRuntimeArrayObjectType>(globalInst))
            continue;
        // The check reports a class whether or not the code uses it, so it takes only the
        // location.
        auto loc = globalInst->sourceLoc;
        if (!loc.isValid())
            findBestSourceLocForDiagnostic(globalInst, StructFieldUse::Included, loc);
        sink->diagnose(Diagnostics::ClassTypeNotSupportedOnTarget{
            .type = globalInst,
            .target = target->getTarget(),
            .location = loc});
    }
}

/// Return true if `inst` is a user pointer type whose pointed-to data holds a value of an opaque
/// type, such as a texture, and store one such opaque type in `outOpaqueType`.
static bool isUserPointerToOpaqueType(IRInst* inst, IRType*& outOpaqueType)
{
    if (!isUserPointerType(inst))
        return false;
    return isOpaqueType(cast<IRPtrType>(inst)->getValueType(), &outOpaqueType);
}

bool removeDebugVarsOfPointersToResources(IRModule* module)
{
    // The work list holds the pointer types that the check rejects and every type that a type
    // constructor builds from one, such as a pointer to such a pointer or an array of them. The
    // `DebugValue`s of a variable of such a type hold pointers that the code may not have
    // otherwise. A struct with a field of such a type is not on the list: its debug variable
    // stays, and the check does not count it as a use of the pointer type.
    List<IRInst*> workList;
    HashSet<IRInst*> visited;
    for (auto globalInst : module->getGlobalInsts())
    {
        IRType* resourceType = nullptr;
        if (!isUserPointerToOpaqueType(globalInst, resourceType))
            continue;
        visited.add(globalInst);
        workList.add(globalInst);
    }

    List<IRDebugVar*> debugVars;
    for (Index i = 0; i < workList.getCount(); i++)
    {
        for (auto use = workList[i]->firstUse; use; use = use->nextUse)
        {
            auto user = use->getUser();
            // A debug variable has no type operand, so a type that it uses is its own type.
            if (auto debugVar = as<IRDebugVar>(user))
                debugVars.add(debugVar);
            else if (as<IRType>(user) && visited.add(user))
                workList.add(user);
        }
    }

    for (auto debugVar : debugVars)
        removeDebugVar(debugVar);
    return debugVars.getCount() != 0;
}

void checkUnsupportedPointersToResources(
    IRModule* module,
    TargetRequest* target,
    DiagnosticSink* sink)
{
    // A concrete pointer type is a hoisted, deduplicated global instruction, so each one is
    // checked once, whatever uses it: a parameter, a local variable, a field or a function.
    for (auto globalInst : module->getGlobalInsts())
    {
        IRType* resourceType = nullptr;
        if (!isUserPointerToOpaqueType(globalInst, resourceType))
            continue;
        auto valueType = cast<IRPtrType>(globalInst)->getValueType();

        // The check reports a pointer type only if the code uses it. A field of a struct is not
        // such a use by itself: the code uses the pointer type where it uses the struct. The test
        // also skips a type without any use, which a pass leaves behind when it replaces a type.
        SourceLoc useLoc;
        if (!findBestSourceLocForDiagnostic(globalInst, StructFieldUse::Excluded, useLoc))
            continue;

        sink->diagnose(Diagnostics::PointerToResourceType{
            .valueType = valueType,
            .target = target->getTarget(),
            .resourceType = resourceType,
            .location = useLoc});
    }
}

void checkIsUniquelyReferencedOperands(IRModule* module, DiagnosticSink* sink)
{
    for (auto globalInst : module->getGlobalInsts())
    {
        // The emitter receives the functions and the initializers of global variables. A generic
        // that remains in the module is not emitted, and the types in it are not concrete.
        if (!as<IRFunc>(globalInst) && !as<IRGlobalVar>(globalInst))
            continue;
        for (auto block : cast<IRGlobalValueWithCode>(globalInst)->getBlocks())
        {
            for (auto inst : block->getChildren())
            {
                auto query = as<IRIsUniquelyReferenced>(inst);
                if (!query)
                    continue;
                auto addressType = cast<IRPtrTypeBase>(query->getAddress()->getDataType());
                auto referenceType = unwrapAttributedType(addressType->getValueType());
                if (isCountedReferenceType(referenceType))
                    continue;
                sink->diagnose(Diagnostics::IsUniquelyReferencedRequiresCountedReference{
                    .type = referenceType,
                    .location = query->sourceLoc});
            }
        }
    }
}

void checkUnsupportedInst(IRModule* module, TargetRequest* target, DiagnosticSink* sink)
{
    if (isMetalTarget(target))
        checkUnsupportedMetalInsts(module, sink);

    // The CUDA/PTX emitter has no type name for a multisampled texture, whereas
    // the host C++ emitter does.
    const bool supportsMultisampledTexture = !isCUDATarget(target);
    const bool supportsFuncTypedValue = doesTargetSupportFuncTypedValue(target);

    for (auto globalInst : module->getGlobalInsts())
    {
        if (!supportsFuncTypedValue)
        {
            // C++/CUDA/Metal move a global into a `KernelContext` struct field
            // (`introduceExplicitGlobalContext`), so a function-typed global appears as a field.
            if (auto structType = as<IRStructType>(globalInst))
            {
                for (auto field : structType->getFields())
                {
                    if (as<IRFuncType>(unwrapArrayAndPointers(field->getFieldType())))
                    {
                        auto key = field->getKey();
                        auto loc = key->sourceLoc.isValid() ? key->sourceLoc : findFirstUseLoc(key);
                        sink->diagnose(Diagnostics::FuncTypeNotSupportedOnTarget{.location = loc});
                    }
                }
            }
            // WGSL does not run that pass, so its globals stay module-scope variables.
            else if (globalInst->getOp() == kIROp_GlobalVar)
            {
                if (as<IRFuncType>(unwrapArrayAndPointers(globalInst->getDataType())))
                {
                    auto loc = globalInst->sourceLoc.isValid() ? globalInst->sourceLoc
                                                               : findFirstUseLoc(globalInst);
                    sink->diagnose(Diagnostics::FuncTypeNotSupportedOnTarget{.location = loc});
                }
            }
        }

        switch (globalInst->getOp())
        {
        case kIROp_VectorType:
        case kIROp_MatrixType:
            {
                if (!as<IRBasicType>(globalInst->getOperand(0)) &&
                    !as<IRPackedFloatType>(globalInst->getOperand(0)))
                {
                    sink->diagnose(Diagnostics::UnsupportedBuiltinType{
                        .type = globalInst,
                        .location = findFirstUseLoc(globalInst)});
                }
                break;
            }
        case kIROp_TextureType:
            {
                // Texture types are hoisted, deduplicated global insts, so checking
                // the type here catches every use site (global param, struct field,
                // local, parameter) with a single diagnostic.
                if (!supportsMultisampledTexture &&
                    as<IRTextureTypeBase>(globalInst)->isMultisample())
                {
                    sink->diagnose(Diagnostics::MultisampledTextureNotSupportedOnTarget{
                        .type = globalInst,
                        .location = findFirstUseLoc(globalInst)});
                }
                break;
            }
        case kIROp_Func:
            checkUnsupportedInst(target, as<IRFunc>(globalInst), sink);
            break;
        case kIROp_Generic:
            {
                auto generic = as<IRGeneric>(globalInst);
                auto innerFunc = as<IRFunc>(findGenericReturnVal(generic));
                if (innerFunc)
                    checkUnsupportedInst(target, innerFunc, sink);
                break;
            }
        default:
            checkUnevaluatedConstExprInst(globalInst, sink);
            break;
        }
    }
}

} // namespace Slang
