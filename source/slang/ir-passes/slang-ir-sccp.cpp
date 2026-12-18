// slang-ir-sccp.cpp
#include "slang-ir-sccp.h"

#include "core/slang-math-int-ops.h"
#include "slang-ir-translate.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir.h"
#include "slang/slang-rich-diagnostics.h"

#include <tuple>

namespace Slang
{

namespace
{
template<class Fn, class Tuple, class IndexSeq>
struct isApplicableImpl : std::false_type
{
};

template<class Fn, class Tuple, std::size_t... Is>
struct isApplicableImpl<Fn, Tuple, std::index_sequence<Is...>>
    : std::is_invocable<Fn, std::tuple_element_t<Is, std::remove_reference_t<Tuple>>...>
{
};

/// Helper to determine whether `Fn` can be invoked with parameter types in `Tuple`
///
/// This is used in genEvalImpl() to determine whether we need to supply the
/// result type argument.
///
/// When C++26 becomes available, we should switch to std::is_applicable_v.
template<class Fn, class Tuple>
inline constexpr bool isApplicable = isApplicableImpl<
    Fn,
    Tuple,
    std::make_index_sequence<std::tuple_size_v<std::remove_reference_t<Tuple>>>>::value;
} // namespace

/// Return the `MathIntType` of the IR integer or bool type with opcode `op`. Pointer-sized
/// integer types are 64 bits wide.
static MathIntType getMathIntTypeOfIRIntType(IROp op)
{
    switch (op)
    {
    case kIROp_BoolType:
        return MathIntType::BoolType;
    case kIROp_Int8Type:
        return MathIntType::Int8Type;
    case kIROp_Int16Type:
        return MathIntType::Int16Type;
    case kIROp_IntType:
        return MathIntType::Int32Type;
    case kIROp_Int64Type:
    case kIROp_IntPtrType:
        return MathIntType::Int64Type;
    case kIROp_UInt8Type:
        return MathIntType::UInt8Type;
    case kIROp_UInt16Type:
        return MathIntType::UInt16Type;
    case kIROp_UIntType:
        return MathIntType::UInt32Type;
    case kIROp_UInt64Type:
    case kIROp_UIntPtrType:
        return MathIntType::UInt64Type;
    default:
        SLANG_UNEXPECTED("not an IR integer type");
    }
}

static MathIntType getMathIntTypeOfIRIntType(const IRType* type)
{
    SLANG_ASSERT(type);
    return getMathIntTypeOfIRIntType(type->getOp());
}

/// Return the `MathIntValue` of the integer constant `irConst`, in the type of the constant.
static MathIntValue getMathIntValueOfIRIntLit(IRIntLit* irConst)
{
    return MathIntValue::constructFromValue(
        getMathIntTypeOfIRIntType(irConst->getDataType()),
        irConst->value.intVal);
}

bool isTargetDefinedConstantIntOp(IRInst* inst, TargetDefinedConstantIntOp& outOp)
{
    MathIntResult (*evalFunc)(const MathIntType&, const MathIntValue&, const MathIntValue&) =
        nullptr;
    const char* opName = nullptr;
    switch (inst->getOp())
    {
    case kIROp_Div:
        evalFunc = MathIntOps::div;
        opName = "/";
        break;
    case kIROp_IRem:
        evalFunc = MathIntOps::rem;
        opName = "%";
        break;
    case kIROp_Lsh:
        evalFunc = MathIntOps::lsh;
        opName = "<<";
        break;
    case kIROp_Rsh:
        evalFunc = MathIntOps::rsh;
        opName = ">>";
        break;
    default:
        return false;
    }

    // Vector operands and non-constant operands are not folded by SCCP, so their results are not
    // known to be target-defined.
    auto lhs = as<IRIntLit>(inst->getOperand(0));
    auto rhs = as<IRIntLit>(inst->getOperand(1));
    if (!lhs || !rhs)
        return false;

    const MathIntValue lhsVal = getMathIntValueOfIRIntLit(lhs);
    const MathIntValue rhsVal = getMathIntValueOfIRIntLit(rhs);
    const MathIntResult res =
        evalFunc(getMathIntTypeOfIRIntType(inst->getDataType()), lhsVal, rhsVal);
    if ((res.flags & MathIntResult::TargetDefined) == 0U)
        return false;

    outOp.arg0Val = lhsVal.toString();
    outOp.op = opName;
    outOp.arg1Val = rhsVal.toString();
    return true;
}

/// Return true if `inst` is a constant-composite constructor whose elements are all constant
/// literals: a `makeVector`/`makeMatrix` of literal elements, or the one-operand
/// `makeVectorFromScalar`/`makeMatrixFromScalar` splat. Such a tree is itself a constant
/// value: a constant vector or matrix has no `IRConstant` representation (the `IRConstant`
/// value union is scalar-only), so a constant composite is one of these make instructions.
/// The check is deliberately one level deep: a `makeMatrix` built from constant row vectors
/// is not recognized here (it becomes a lattice constant through the interpreted make-tree
/// case once its rows have), and `makeArray`/`makeStruct` composites are not covered yet.
static bool isConstantMakeTree(IRInst* inst)
{
    switch (inst->getOp())
    {
    case kIROp_MakeVector:
    case kIROp_MakeMatrix:
    case kIROp_MakeVectorFromScalar:
    case kIROp_MakeMatrixFromScalar:
        break;
    default:
        return false;
    }
    for (UInt i = 0; i < inst->getOperandCount(); i++)
    {
        if (!as<IRConstant>(inst->getOperand(i)))
            return false;
    }
    return true;
}

// This file implements the Sparse Conditional Constant Propagation (SCCP) optimization.
//
// We will apply the optimization over individual functions, so we will start with
// a context struct for the state that we will share across functions:
//
struct SharedSCCPContext
{
    IRModule* module = nullptr;
    TargetProgram* targetProgram = nullptr;
    DiagnosticSink* sink = nullptr;
    TranslationContext* translationContext = nullptr;
};
//
// Next we have a context struct that will be applied for each function (or other
// code-bearing value) that we optimize:
//
struct SCCPContext
{
    SharedSCCPContext* shared;   // shared state across functions
    IRGlobalValueWithCode* code; // the function/code we are optimizing

    // The SCCP algorithm applies abstract interpretation to the code of the
    // function using a "lattice" of values. We can think of a node on the
    // lattice as representing a set of values that a given instruction
    // might take on.
    //
    struct LatticeVal
    {
        // We will use three "flavors" of values on our lattice.
        //
        enum class Flavor
        {
            // The `None` flavor represent an empty set of values, meaning
            // that we've never seen any indication that the instruction
            // produces a (well-defined) value. This could indicate an
            // instruction that does not appear to execute, but it could
            // also indicate an instruction that we know invokes undefined
            // behavior, so we can freely pick a value for it on a whim.
            None,

            // The `Constant` flavor represents an instuction that we
            // have only ever seen produce a single, fixed value. It's
            // `value` field will hold that constant value.
            Constant,

            // The `Any` flavor represents an instruction that might produce
            // different values at runtime, so we go ahead and approximate
            // this as it potentially yielding any value whatsoever. A
            // more precise analysis could use sets or intervals of values,
            // but for SCCP anything that could take on more than 1 value
            // at runtime is assumed to be able to take on *any* value.
            Any,
        };

        // The flavor of this value (`None`, `Constant`, or `Any`)
        Flavor flavor;

        // If this is a `Constant` lattice value, then this field
        // points to the IR instruction that defines the actual constant value.
        // For all other flavors it should be null.
        //
        // That instruction is either a scalar `IRConstant` literal, or a
        // constant-composite make instruction -- a `makeVector`/`makeMatrix` (or their
        // `...FromScalar` splat forms) whose elements are all constants -- and for a
        // constant composite it can be the instruction the lattice value was queried for.
        // Consumers that read the constant as a scalar must therefore null-check
        // `as<IRConstant>(value)` and treat a composite constant as not a value they can
        // consume.
        IRInst* value = nullptr;

        // For convenience, we define `static` factory functions to
        // produce values of each of the flavors.

        static LatticeVal getNone()
        {
            LatticeVal result;
            result.flavor = Flavor::None;
            return result;
        }

        static LatticeVal getAny()
        {
            LatticeVal result;
            result.flavor = Flavor::Any;
            return result;
        }

        static LatticeVal getConstant(IRInst* value)
        {
            LatticeVal result;
            result.flavor = Flavor::Constant;
            result.value = value;
            return result;
        }

        // We also need to be able to test if two lattice
        // values are equal, so that we can avoid updating
        // downstream dependencies if our knowledge about
        // an instruction hasn't actually changed.
        //
        bool operator==(LatticeVal const& that)
        {
            return this->flavor == that.flavor && this->value == that.value;
        }

        bool operator!=(LatticeVal const& that) { return !(*this == that); }
    };

    // The set of opcodes the global-scope propagation can evaluate. This is a superset of the
    // free `isEvaluableOpCode` below: the free function serves the translation and
    // differentiability checks, which fold fewer operations, while the global-scope
    // propagation folds every constexpr operation and the constant-composite make
    // instructions.
    static bool isEvaluableOpCode(IROp op)
    {
        switch (op)
        {
        case kIROp_IntLit:
        case kIROp_BoolLit:
        case kIROp_FloatLit:
        case kIROp_StringLit:
        case kIROp_MakeVector:
        case kIROp_MakeMatrix:
        case kIROp_MakeVectorFromScalar:
        case kIROp_MakeMatrixFromScalar:
        case kIROp_Add:
        case kIROp_Sub:
        case kIROp_Mul:
        case kIROp_Div:
        case kIROp_Neg:
        case kIROp_Not:
        case kIROp_Eql:
        case kIROp_Neq:
        case kIROp_Leq:
        case kIROp_Geq:
        case kIROp_Less:
        case kIROp_And:
        case kIROp_Or:
        case kIROp_IRem:
        case kIROp_FRem:
        case kIROp_Greater:
        case kIROp_Lsh:
        case kIROp_Rsh:
        case kIROp_BitAnd:
        case kIROp_BitOr:
        case kIROp_BitXor:
        case kIROp_BitNot:
        case kIROp_BitCast:
        case kIROp_CastIntToFloat:
        case kIROp_CastFloatToInt:
        case kIROp_IntCast:
        case kIROp_FloatCast:
        case kIROp_Select:
        case kIROp_ConstexprAdd:
        case kIROp_ConstexprSub:
        case kIROp_ConstexprMul:
        case kIROp_ConstexprDiv:
        case kIROp_ConstexprNeg:
        case kIROp_ConstexprIRem:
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
            return true;
        default:
            return false;
        }
    }

    // If we imagine a variable (actually an SSA phi node...) that
    // might be assigned lattice value A at one point in the code,
    // and lattice value B at another point, we need a way to
    // combine these to form our knowledge of the possible value(s)
    // for the variable.
    //
    // In terms of computation on a lattice, we want the "meet"
    // operation, which computes the lower bound on what we know.
    // If we interpret our lattice values as sets, then we are
    // trying to compute the union.
    //
    LatticeVal meet(LatticeVal const& left, LatticeVal const& right)
    {
        // If either value is `None` (the empty set), then the union
        // will be the other value.
        //
        if (left.flavor == LatticeVal::Flavor::None)
            return right;
        if (right.flavor == LatticeVal::Flavor::None)
            return left;

        // If either value is `Any` (the universal set), then
        // the union is also the universal set.
        //
        if (left.flavor == LatticeVal::Flavor::Any)
            return LatticeVal::getAny();
        if (right.flavor == LatticeVal::Flavor::Any)
            return LatticeVal::getAny();

        // At this point we've ruled out the case where either value
        // is `None` *or* `Any`, so we can assume both values are
        // `Constant`s.
        SLANG_ASSERT(left.flavor == LatticeVal::Flavor::Constant);
        //
        SLANG_ASSERT(right.flavor == LatticeVal::Flavor::Constant);

        // If the two lattice values represent the *same* constant value
        // (they are the same singleton set) then the union is that
        // singleton set as well.
        //
        // TODO: This comparison assumes that constants with
        // the same value with be represented with the
        // same instruction, which is not *always*
        // guaranteed in the IR today.
        //
        if (left.value == right.value)
            return left;

        // Otherwise, we have two distinct singleton sets, and their
        // union should be a set with two elements. We can't represent
        // that on the lattice for SCCP, so the proper lower bound
        // is the universal set (`Any`)
        //
        return LatticeVal::getAny();
    }

    // During the execution of the SCCP algorithm, we will track our best
    // "estimate" so far of the set of values each instruction could take
    // on. This amounts to a mapping from IR instructions to lattice values,
    // where any instruction not present in the map is assumed to default
    // to the `None` case (the empty set)
    //
    Dictionary<IRInst*, LatticeVal> mapInstToLatticeVal;

    // The scope `applyOnScope` is sweeping, so `reportCompositeDivideByZero` can walk its
    // instructions after convergence. Null while a function (`code`) is being processed.
    IRInst* scopeInstForDiagnostics = nullptr;

    // Updating the lattice value for an instruction is easy, but we'll
    // use a simple function to make our intention clear.
    //
    void setLatticeVal(IRInst* inst, LatticeVal const& val) { mapInstToLatticeVal[inst] = val; }

    // Querying the lattice value for an instruction isn't *just* a matter
    // of looking it up in the dictionary, because we need to account for
    // cases of lattice values that might come from outside the current
    // function.
    //
    LatticeVal getLatticeVal(IRInst* inst)
    {
        // Instructions that represent constant values should always
        // have a lattice value that reflects this.
        //
        switch (inst->getOp())
        {
        case kIROp_IntLit:
        case kIROp_FloatLit:
        case kIROp_StringLit:
        case kIROp_BoolLit:
            return LatticeVal::getConstant(inst);
            break;

            // TODO: extend constant composites to `makeArray`/`makeStruct` (issue
            // shader-slang/slang#14468 covers only vectors and matrices so far).
        case kIROp_MakeVector:
        case kIROp_MakeMatrix:
        case kIROp_MakeVectorFromScalar:
        case kIROp_MakeMatrixFromScalar:
            {
                // A constant-composite constructor whose every element is a constant literal
                // is itself a constant, so it resolves as one even in a fresh context (the
                // shared `tryConstantFoldInst` entry point) or from another scope. A value
                // already recorded in the map takes precedence, as defense in depth for the
                // monotone history: the map is the only place a widening (`Constant` met to
                // `Any`) can be recorded, and a mint must never re-narrow such a value.
                // Today an all-literal tree never acquires a map entry (its elements mint
                // `Constant` unconditionally, so the interpreted value never differs from
                // the mint and nothing is stored), so this lookup only serves trees whose
                // elements refine -- which `isConstantMakeTree` then rejects -- but keeping
                // the map authoritative here costs one lookup and keeps the mint safe under
                // future changes to what gets stored.
                LatticeVal latticeVal;
                if (mapInstToLatticeVal.tryGetValue(inst, latticeVal))
                    return latticeVal;
                if (isConstantMakeTree(inst))
                    return LatticeVal::getConstant(inst);
            }
            break;

        default:
            break;
        }

        // Look up in the dictionary and just return the value we get from it.
        LatticeVal latticeVal;
        if (mapInstToLatticeVal.tryGetValue(inst, latticeVal))
            return latticeVal;

        // If we can't find the value from dictionary, we want to return None if this is a value
        // in the same function as the one we are working with right now. If it is defined
        // elsewhere, we return Any.
        auto parentBlock = as<IRBlock>(inst->getParent());
        bool isProcessingGlobalScope = (code == nullptr);
        if (!parentBlock && isProcessingGlobalScope)
        {
            // We are folding constant in the global scope, continue registering the inst as Any.
        }
        else
        {
            // If we are processing a function and asked for the lattice value of an instruction
            // not contained in the current function, we will treat it as having potentially any
            // value, rather than the default of none.
            //
            if (!parentBlock || parentBlock->getParent() != code)
            {
                if (!parentBlock && shared->translationContext)
                {
                    auto resolvedInst = shared->translationContext->resolveInst(inst);
                    if (resolvedInst != inst)
                        return getLatticeVal(resolvedInst);
                }
                return LatticeVal::getAny();
            }
        }

        return LatticeVal::getNone();
    }

    // Along the way we might need to create new IR instructions
    // to represnet new constant values we find, or new control
    // flow instructiosn when we start simplifying things.
    //
    IRBuilder builderStorage;
    IRBuilder* getBuilder() { return &builderStorage; }

    // LatticeVal constant evaluation methods.
#define SLANG_SCCP_RETURN_IF_NONE_OR_ANY(v) \
    switch (v.flavor)                       \
    {                                       \
    case LatticeVal::Flavor::None:          \
        return LatticeVal::getNone();       \
    case LatticeVal::Flavor::Any:           \
        return LatticeVal::getAny();        \
    default:                                \
        break;                              \
    }

    LatticeVal evalCast(IRType* type, LatticeVal v0)
    {
        SLANG_SCCP_RETURN_IF_NONE_OR_ANY(v0)
        auto irConstant = as<IRConstant>(v0.value);
        // A `Constant` lattice value can also be a composite constant (a make tree), which
        // has no scalar value to cast; treat it as `Any`.
        if (!irConstant)
            return LatticeVal::getAny();

        IRInst* resultVal = nullptr;
        if (type->getOp() == irConstant->getOp())
            return LatticeVal::getConstant(irConstant);

        switch (type->getOp())
        {
        case kIROp_Int8Type:
        case kIROp_Int16Type:
        case kIROp_IntType:
        case kIROp_Int64Type:
        case kIROp_UInt8Type:
        case kIROp_UInt16Type:
        case kIROp_UIntType:
        case kIROp_UInt64Type:
        case kIROp_IntPtrType:
        case kIROp_UIntPtrType:
            switch (irConstant->getOp())
            {
            case kIROp_FloatLit:
                {
                    // A float value whose truncation does not fit in the destination type
                    // converts to a target-defined value, and converting it in C++ would be
                    // undefined behavior. For example, `(uint64_t)9223372036854775808.0` fits,
                    // but `(IRIntegerValue)` of 2^63 does not. We leave such a cast unfolded.
                    const MathIntResult res = MathIntOps::convertFloatValue(
                        getMathIntTypeOfIRIntType(type->getOp()),
                        irConstant->value.floatVal);
                    if (res.flags & MathIntResult::TargetDefined)
                        return LatticeVal::getAny();
                    resultVal = getBuilder()->getIntValue(type, res.value.getSignedValue());
                }
                break;
            case kIROp_IntLit:
            case kIROp_BoolLit:
                {
                    const IRIntegerValue intVal{irConstant->value.intVal};
                    resultVal = getBuilder()->getIntValue(type, intVal);
                }
                break;
            default:
                return LatticeVal::getAny();
            }
            break;
        case kIROp_FloatType:
        case kIROp_DoubleType:
        case kIROp_HalfType:
        case kIROp_FloatE4M3Type:
        case kIROp_FloatE5M2Type:
        case kIROp_BFloat16Type:
            switch (irConstant->getOp())
            {
            case kIROp_FloatLit:
                {
                    IRFloatingPointValue value = irConstant->value.floatVal;
                    // A conversion between floating-point types quiets a signaling NaN at run
                    // time, so the folded conversion does too. `getFloatValue` keeps the bits of
                    // a `float` or `double` NaN, so set the quiet bit here. Bit 51 is the quiet
                    // bit of a double, and of a `float` NaN held as one.
                    if (type->getOp() != irConstant->getDataType()->getOp() && Math::IsNaN(value))
                        value = Int64AsDouble(DoubleAsInt64(value) | (int64_t(1) << 51));
                    resultVal = getBuilder()->getFloatValue(type, value);
                }
                break;
            case kIROp_IntLit:
                {
                    // A `uint64_t` constant with the top bit set is stored as a negative
                    // `IRIntegerValue`, so we read the value in its own type. The value is
                    // rounded to `double` first and then to `type`, so an integer above 2^53
                    // can fold 1 ULP away from a single rounding to `float`.
                    const MathIntValue intVal =
                        getMathIntValueOfIRIntLit(cast<IRIntLit>(irConstant));
                    const IRFloatingPointValue floatVal =
                        intVal.isNegative() ? IRFloatingPointValue(intVal.getSignedValue())
                                            : IRFloatingPointValue(intVal.getUnsignedValue());
                    resultVal = getBuilder()->getFloatValue(type, floatVal);
                }
                break;
            case kIROp_BoolLit:
                resultVal = getBuilder()->getFloatValue(
                    type,
                    (IRFloatingPointValue)irConstant->value.intVal);
                break;
            default:
                return LatticeVal::getAny();
            }
            break;
        case kIROp_BoolType:
            switch (irConstant->getOp())
            {
            case kIROp_FloatLit:
                resultVal = getBuilder()->getBoolValue(irConstant->value.floatVal != 0);
                break;
            case kIROp_IntLit:
            case kIROp_BoolLit:
                {
                    resultVal = getBuilder()->getBoolValue(irConstant->value.intVal != 0);
                }
                break;
            default:
                return LatticeVal::getAny();
            }
        }
        if (!resultVal)
            return LatticeVal::getAny();
        return LatticeVal::getConstant(resultVal);
    }

    LatticeVal evalDefaultConstruct(IRType* type)
    {
        IRInst* resultVal = nullptr;
        switch (type->getOp())
        {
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
            resultVal = getBuilder()->getIntValue(type, (IRIntegerValue)0);
            break;

        case kIROp_FloatType:
        case kIROp_DoubleType:
        case kIROp_HalfType:
        case kIROp_FloatE4M3Type:
        case kIROp_FloatE5M2Type:
        case kIROp_BFloat16Type:
            resultVal = getBuilder()->getFloatValue(type, (IRFloatingPointValue)0.0);
            break;

        case kIROp_BoolType:
            resultVal = getBuilder()->getBoolValue(false);
            break;
        }
        if (!resultVal)
            return LatticeVal::getAny();
        return LatticeVal::getConstant(resultVal);
    }

    // Constexpr shifts, divisions and remainders whose target-defined result this pass has
    // reported. After the lattice values are applied, we replace each of them with its
    // target-defined constexpr op (see `replaceTargetDefinedConstexprInsts`).
    List<IRInst*> targetDefinedConstexprInsts;

    /// Return the target-defined constexpr op that replaces the constexpr op `op` when its
    /// result is target-defined, or `kIROp_Invalid` if `op` has no target-defined variant.
    static IROp getTargetDefinedConstexprOp(IROp op)
    {
        switch (op)
        {
        case kIROp_ConstexprShl:
            return kIROp_ConstexprShlTargetDefined;
        case kIROp_ConstexprShr:
            return kIROp_ConstexprShrTargetDefined;
        case kIROp_ConstexprDiv:
            return kIROp_ConstexprDivTargetDefined;
        case kIROp_ConstexprIRem:
            return kIROp_ConstexprIRemTargetDefined;
        default:
            return kIROp_Invalid;
        }
    }

    /// Return true if `inst` has a vector or matrix result type. A few bookkeeping paths treat
    /// such an instruction differently: the target-defined constexpr variant that replaces a
    /// reported constexpr op is a scalar-only mechanism (it assumes `IRConstant` operands), so
    /// a composite op carries the `IRConstantFoldFailureDiagnosed` decoration instead.
    static bool hasCompositeResultType(IRInst* inst)
    {
        return as<IRVectorType>(inst->getDataType()) != nullptr ||
               as<IRMatrixType>(inst->getDataType()) != nullptr;
    }

    /// Return true if `inst` takes the target-defined *variant* path: it is a constexpr op
    /// with a variant whose operands the variant mechanism can express. The replacement
    /// assumes scalar `IRConstant` operands, so a composite-result constexpr op is
    /// excluded and carries the fold-failure decoration instead.
    static bool usesTargetDefinedVariant(IRInst* inst)
    {
        return getTargetDefinedConstexprOp(inst->getOp()) != kIROp_Invalid &&
               !hasCompositeResultType(inst);
    }

    /// Return true if the target-defined result of `inst` has already been reported. A
    /// hoisted constexpr op on the variant path may be shared by several uses, so it is not
    /// decorated; instead this pass replaces it with its target-defined variant, which is
    /// never evaluated again. Every other instruction -- including composite constexpr
    /// ops, which the scalar-only variant cannot express -- carries
    /// `IRConstantFoldFailureDiagnosed` once reported, which is what keeps the
    /// "expected a compile-time constant" error pointing at the right source.
    bool isTargetDefinedFoldReported(IRInst* inst)
    {
        if (usesTargetDefinedVariant(inst))
            return targetDefinedConstexprInsts.contains(inst);

        return inst->findDecoration<IRConstantFoldFailureDiagnosed>() != nullptr;
    }

    /// Record that the target-defined result of `inst` has been reported.
    void markTargetDefinedFoldReported(IRInst* inst)
    {
        if (usesTargetDefinedVariant(inst))
            targetDefinedConstexprInsts.add(inst);
        else
            getBuilder()->addDecoration(inst, kIROp_ConstantFoldFailureDiagnosed);
    }

    /// A diagnostic about an instruction that SCCP has found while the propagation has not yet
    /// converged: a target-defined result (E30005), with the operands and the operator formatted
    /// for the message, or a division or remainder by zero (E30002).
    struct PendingFoldReport
    {
        enum class Kind
        {
            TargetDefinedValue,
            DivideByZero,
        };

        Kind kind;
        String arg0Val{};
        const char* op = nullptr;
        String arg1Val{};
    };

    /// Instructions with a diagnostic that is not reported yet, in the order in which they were
    /// found. We report a diagnostic only if the converged lattice still proves the operands that
    /// it depends on constant, because until then the lattice value of a loop-carried variable is
    /// a guess, not a fact about the program. Consider this example:
    ///
    ///     int count = 32;
    ///     for (uint i = tid.x; i < tid.y; i++)
    ///     {
    ///         if (i != tid.x)
    ///             outputBuffer[i] = 1 << count;
    ///         count = 1;
    ///     }
    ///
    /// SCCP cannot decide the guard, and it evaluates `1 << count` with `count == 32` before it
    /// visits the back edge that sets `count` to 1. The shift never runs with a count of 32,
    /// because the first iteration skips it, so reporting that guess would be a false positive.
    /// The same holds for a divisor that is 0 only on the first iteration. Once the instruction
    /// has the lattice value `Any`, `updateValueForInst` does not evaluate it again when its
    /// operand also becomes `Any`, so `reportPendingFoldDiagnostics` checks the operands.
    ///
    /// Whether an operation may run with a target-defined value or a zero divisor at run time,
    /// for example on the first iteration of a loop, depends on every value that its operands can
    /// take. Constant propagation does not track that, so E30005 and E30002 do not cover such
    /// operations; a range analysis would be needed. `sccp-target-defined-loop-carried.slang` and
    /// `sccp-div-rem-by-zero-loop-carried.slang` in `tests/diagnostics` cover these cases.
    OrderedDictionary<IRInst*, PendingFoldReport> pendingFoldReports;

    /// Return true if the lattice value of every operand of `inst` is a constant.
    bool areAllOperandsConstantInLattice(IRInst* inst)
    {
        for (UInt i = 0; i < inst->getOperandCount(); i++)
        {
            if (getLatticeVal(inst->getOperand(i)).flavor != LatticeVal::Flavor::Constant)
                return false;
        }
        return true;
    }

    /// Return true if the converged lattice still proves the operands that `report` depends on
    /// constant: every operand for a target-defined result, and the divisor for a division by
    /// zero. A lattice value only moves from `None` to a constant to `Any`, so an operand that is
    /// still a constant has the value that the report was made from.
    bool doesPendingFoldReportHold(IRInst* inst, const PendingFoldReport& report)
    {
        switch (report.kind)
        {
        case PendingFoldReport::Kind::TargetDefinedValue:
            return areAllOperandsConstantInLattice(inst);
        case PendingFoldReport::Kind::DivideByZero:
            return getLatticeVal(inst->getOperand(1)).flavor == LatticeVal::Flavor::Constant;
        }
        SLANG_UNEXPECTED("unknown pending fold report kind");
    }

    /// Report E30002 for `inst` if it is a vector- or matrix-typed division or remainder
    /// whose divisor is a constant composite with a zero element. The check runs after the
    /// propagation has converged (see `reportCompositeDivideByZero`), decoupled from
    /// foldability: an operation with a non-constant dividend never folds, but its constant
    /// divisor is still a division by zero, exactly like the scalar path reports
    /// `runtimeValue / 0`.
    void reportCompositeDivideByZeroForInst(IRInst* inst)
    {
        if (!shared->sink)
            return;
        switch (inst->getOp())
        {
        case kIROp_Div:
        case kIROp_ConstexprDiv:
        case kIROp_IRem:
        case kIROp_FRem:
        case kIROp_ConstexprIRem:
            break;
        default:
            return;
        }
        if (!hasCompositeResultType(inst))
            return;
        if (constantCompositeHasIntegerZero(getLatticeVal(inst->getOperand(1))))
            shared->sink->diagnose(Diagnostics::DivideByZero{.location = inst->sourceLoc});
    }

    /// Report E30002 for every composite division or remainder with a zero element in its
    /// converged constant divisor. Checking the converged values (rather than reporting
    /// during interpretation) also covers a divisor that only becomes constant late in the
    /// propagation: an instruction the interpreter already valued `Any` is not re-evaluated
    /// when its divisor refines, but the converged map holds the divisor's final value.
    /// A loop-carried divisor that only looks zero on the first iteration is still safe:
    /// at convergence its lattice value is not a constant, so nothing is reported.
    void reportCompositeDivideByZero()
    {
        if (!shared->sink)
            return;
        if (code)
        {
            // Only blocks the propagation proved executable: the scalar path reports from
            // interpretation, and interpretation never runs for a dead block, so a division
            // in unreachable code must stay silent here too.
            for (auto block : code->getBlocks())
            {
                if (!isMarkedAsExecuted(block))
                    continue;
                for (auto inst : block->getChildren())
                    reportCompositeDivideByZeroForInst(inst);
            }
        }
        else
        {
            for (auto inst : scopeInstForDiagnostics->getChildren())
                reportCompositeDivideByZeroForInst(inst);
        }
    }

    /// Report the diagnostics in `pendingFoldReports` that hold for the converged lattice values.
    /// A reported target-defined result is also marked, so that later SCCP runs do not report it
    /// again.
    void reportPendingFoldDiagnostics()
    {
        for (const auto& [inst, report] : pendingFoldReports)
        {
            if (!doesPendingFoldReportHold(inst, report))
                continue;

            switch (report.kind)
            {
            case PendingFoldReport::Kind::TargetDefinedValue:
                shared->sink->diagnose(Diagnostics::TargetDefinedValue{
                    .arg0Val = report.arg0Val,
                    .op = report.op,
                    .arg1Val = report.arg1Val,
                    .location = inst->sourceLoc});
                markTargetDefinedFoldReported(inst);
                break;
            case PendingFoldReport::Kind::DivideByZero:
                shared->sink->diagnose(Diagnostics::DivideByZero{.location = inst->sourceLoc});
                break;
            }
        }
        pendingFoldReports.clear();
    }

    /// Return true if `c` is the integer constant 0. Both zero-divisor checks leave the
    /// division or remainder unfolded and report it as E30002 once the propagation has
    /// converged.
    static bool isIntegerZeroConstant(IRInst* c)
    {
        auto irConstant = as<IRConstant>(c);
        return irConstant && isIntegralType(irConstant->getDataType()) &&
               irConstant->value.intVal == 0;
    }

    /// Return true if `divisor` is a scalar lattice value holding the integer constant 0 --
    /// scalar zeros only; composite zeros are `constantCompositeHasIntegerZero`'s job.
    static bool isIntegerZeroDivisor(const LatticeVal& divisor)
    {
        return divisor.flavor == LatticeVal::Flavor::Constant &&
               isIntegerZeroConstant(divisor.value);
    }

    /// Replace each reported constexpr op in `targetDefinedConstexprInsts` with its
    /// target-defined variant. We do this after the lattice values have been applied, so that the
    /// operands are constants. For example, after `S<1, 40>` is specialized,
    /// `constexprShl(N, M)` becomes `constexprShl(1, 40)`, which this pass reports and replaces
    /// with `constexprShlTargetDefined(1, 40)`. That is the same instruction that lowering emits
    /// for `1 << 40` written directly, so a failed fold has one representation.
    bool replaceTargetDefinedConstexprInsts()
    {
        bool changed = false;
        for (auto inst : targetDefinedConstexprInsts)
        {
            ShortList<IRInst*, 2> operands;
            for (UInt i = 0; i < inst->getOperandCount(); i++)
            {
                // The result was computed from constant operands, and the lattice values
                // have been applied, so every operand is now that constant.
                SLANG_ASSERT(as<IRConstant>(inst->getOperand(i)));
                operands.add(inst->getOperand(i));
            }

            auto replacement = getBuilder()->emitIntrinsicInst(
                inst->getFullType(),
                getTargetDefinedConstexprOp(inst->getOp()),
                operands.getCount(),
                operands.getArrayView().getBuffer());

            // The replacement may be an existing instruction for the same failed fold, which
            // keeps its own location. A new one takes the location of the instruction it replaces,
            // so that the "expected a compile-time constant" error can point at the source.
            if (!replacement->sourceLoc.isValid())
                replacement->sourceLoc = inst->sourceLoc;

            inst->replaceUsesWith(replacement);
            inst->removeAndDeallocate();
            changed = true;
        }
        targetDefinedConstexprInsts.clear();
        return changed;
    }

    /// Evaluates a lattice value for unary/binary operation.
    ///
    /// @tparam    TIntMathFunc  Integer function type (MathIntOps)
    /// @tparam    TFloatFunc    Floating-point function type
    /// @param[in] inst          The IR instruction being evaluated. Used for diagnostics.
    /// @param[in] resultType    The result type to fold to: `inst->getDataType()` for a
    ///                          scalar operation, or the element type when the composite
    ///                          evaluator folds one element at a time.
    /// @param[in] intMathFunc   MathIntOps evaluation function. See below.
    /// @param[in] floatFunc     Floating-point function. See below.
    /// @param[in] opName        Operation name string. For example: `"+"` for addition.
    /// @param[in] vparams       Lattice value parameters. Number of arguments must match
    ///                          the number of value arguments expected by `intMathFunc`.
    /// @return                  Lattice value
    ///
    /// If any `vparams` value has the flavor None/Any, this function returns a matching
    /// None/Any lattice value.
    ///
    /// `intMathFunc` is the integer function used for evaluation. The function type is
    /// either `MathIntResult(const MathIntValue&... )` or
    /// `MathIntResult(const MathIntType&, const MathIntValue&... )`. The number of `MathIntValue`
    /// parameters must match the number of `vparams`.
    ///
    /// `floatFunc` is either:
    /// - a function of type `IRFloatingPointValue(IRFloatingPointValue...)` where the number of
    ///   `IRFloatingPointValue` arguments must match the number of `vparams`.
    /// - a Boolean value `false`, indicating that this operation does not support floating-point
    ///   operands.
    template<typename TIntMathFunc, typename TFloatFunc>
    LatticeVal genEvalImpl(
        IRInst* inst,
        IRType* resultType,
        const TIntMathFunc& intMathFunc,
        const TFloatFunc& floatFunc,
        const char* opName,
        std::convertible_to<LatticeVal> auto... vparams)
    {
        // check that lattice parameters have known values
        for (const auto& vparam : {vparams...})
            SLANG_SCCP_RETURN_IF_NONE_OR_ANY(vparam);

        // get IR constants
        auto toIrConstant = [](const LatticeVal& v) -> IRConstant*
        { return as<IRConstant>(v.value); };
        auto ctuple = std::make_tuple(toIrConstant(vparams)...);

        // A `Constant` lattice value can also be a composite constant (a make tree), which
        // has no scalar value this evaluator can consume; treat it as `Any`.
        const bool everyOperandIsScalarConstant =
            std::apply([](auto... x) { return (x && ...); }, ctuple);
        if (!everyOperandIsScalarConstant)
            return LatticeVal::getAny();

        // result
        IRInst* resultVal = nullptr;

        switch (resultType->getOp())
        {
        case kIROp_UInt8Type:
        case kIROp_UInt16Type:
        case kIROp_UIntType:
        case kIROp_UInt64Type:
        case kIROp_UIntPtrType:
        case kIROp_BoolType:
        case kIROp_Int8Type:
        case kIROp_Int16Type:
        case kIROp_IntType:
        case kIROp_Int64Type:
        case kIROp_IntPtrType:
            {
                auto getMathIntVal = [](IRConstant* irConst) -> MathIntValue
                {
                    return MathIntValue::constructFromValue(
                        getMathIntTypeOfIRIntType(irConst->getDataType()),
                        irConst->value.intVal);
                };

                auto argsTuple = std::apply(
                    [&getMathIntVal](const auto&... x)
                    { return std::make_tuple(getMathIntVal(x)...); },
                    ctuple);

                MathIntResult res{};

                if constexpr (isApplicable<TIntMathFunc, decltype(argsTuple)>)
                {
                    // intMathFunc with fixed result type

                    res = std::apply(intMathFunc, argsTuple);
                }
                else
                {
                    // intMathFunc(resultType, val1, val2)

                    const MathIntType resType{getMathIntTypeOfIRIntType(resultType)};
                    res = std::apply(
                        intMathFunc,
                        std::tuple_cat(std::make_tuple(resType), argsTuple));
                }

                // We'll fold only if the result does not have target-defined behavior.
                // Note that we'll allow regular integer overflows.
                if ((res.flags & MathIntResult::TargetDefined) == 0U)
                {
                    resultVal = getBuilder()->getIntValue(resultType, res.value.getSignedValue());
                }
                else if (shared->sink && !isTargetDefinedFoldReported(inst))
                {
                    if constexpr (std::tuple_size_v<decltype(argsTuple)> == 2U)
                    {
                        // We report the result once the propagation has converged, because an
                        // operand may still turn out not to be a constant.
                        pendingFoldReports[inst] = PendingFoldReport{
                            .kind = PendingFoldReport::Kind::TargetDefinedValue,
                            .arg0Val = std::get<0>(argsTuple).toString(),
                            .op = opName,
                            .arg1Val = std::get<1>(argsTuple).toString()};
                    }
                    else
                    {
                        SLANG_UNEXPECTED(
                            "Target-defined behavior of non-binary integer arithmetic op");
                    }
                }

                // Note: we shouldn't catch undefined behavior here. Division by
                // 0 is caught by the caller.
                SLANG_RELEASE_ASSERT((res.flags & MathIntResult::Undefined) == 0U);
                break;
            }

        case kIROp_FloatType:
        case kIROp_DoubleType:
        case kIROp_HalfType:
            if constexpr (std::is_same_v<bool, TFloatFunc>)
            {
                SLANG_ASSERT(!floatFunc);

                // `false` passed as TFloatFunc. This means that this op doesn't
                // support floating-point operands.
                break;
            }
            else
            {
                auto getFloatingPointValue = [](const IRConstant* irConst) -> IRFloatingPointValue
                { return irConst->value.floatVal; };

                auto argsTuple = std::apply(
                    [&getFloatingPointValue](const auto&... x)
                    { return std::make_tuple(getFloatingPointValue(x)...); },
                    ctuple);

                IRFloatingPointValue floatRes = std::apply(floatFunc, argsTuple);
                resultVal = getBuilder()->getFloatValue(resultType, floatRes);
                break;
            }
        default:
            break;
        }

        return resultVal ? LatticeVal::getConstant(resultVal) : LatticeVal::getAny();
    }

    template<typename TFloatFunc>
    LatticeVal evalComparisonImpl(
        LatticeVal v0,
        LatticeVal v1,
        MathIntResult (&mathIntOpsFunc)(const MathIntValue& a, const MathIntValue& b),
        const TFloatFunc& floatFunc)
    {
        SLANG_SCCP_RETURN_IF_NONE_OR_ANY(v0)
        auto c0 = as<IRConstant>(v0.value);
        SLANG_SCCP_RETURN_IF_NONE_OR_ANY(v1)
        auto c1 = as<IRConstant>(v1.value);
        // A composite constant (a make tree) is not a scalar the comparison can read; treat
        // it as `Any`.
        if (!c0 || !c1)
            return LatticeVal::getAny();
        IRInst* resultVal = nullptr;

        // Check the operand types, not the result type (which is always bool for comparisons)
        // For mixed-type comparisons, use floating-point path if either operand is floating-point
        IRType* operandType0 = c0->getDataType();
        IRType* operandType1 = c1->getDataType();

        // Helper function to check if a type is floating-point
        auto isFloatingPointType = [](IROp op) -> bool
        { return op == kIROp_FloatType || op == kIROp_DoubleType || op == kIROp_HalfType; };

        IROp op0 = operandType0->getOp();
        IROp op1 = operandType1->getOp();

        // Use floating-point path if either operand is floating-point
        // Otherwise use integer path
        if (isFloatingPointType(op0) || isFloatingPointType(op1))
        {
            // Floating-point path - C++ operators follow IEEE 754 automatically
            resultVal =
                getBuilder()->getBoolValue(floatFunc(c0->value.floatVal, c1->value.floatVal));
        }
        else
        {
            // Integer path - all integer types
            const MathIntValue c0IntVal{
                MathIntValue::constructFromValue(getMathIntTypeOfIRIntType(op0), c0->value.intVal)};
            const MathIntValue c1IntVal{
                MathIntValue::constructFromValue(getMathIntTypeOfIRIntType(op1), c1->value.intVal)};
            resultVal =
                getBuilder()->getBoolValue(!mathIntOpsFunc(c0IntVal, c1IntVal).value.isZero());
        }
        if (!resultVal)
            return LatticeVal::getAny();
        return LatticeVal::getConstant(resultVal);
    }

    LatticeVal evalAdd(IRInst* inst, IRType* resultType, LatticeVal v0, LatticeVal v1)
    {
        return genEvalImpl(
            inst,
            resultType,
            MathIntOps::add,
            [](IRFloatingPointValue c0, IRFloatingPointValue c1) { return c0 + c1; },
            "+",
            v0,
            v1);
    }
    LatticeVal evalSub(IRInst* inst, IRType* resultType, LatticeVal v0, LatticeVal v1)
    {
        return genEvalImpl(
            inst,
            resultType,
            MathIntOps::sub,
            [](IRFloatingPointValue c0, IRFloatingPointValue c1) { return c0 - c1; },
            "-",
            v0,
            v1);
    }
    LatticeVal evalMul(IRInst* inst, IRType* resultType, LatticeVal v0, LatticeVal v1)
    {
        return genEvalImpl(
            inst,
            resultType,
            MathIntOps::mul,
            [](IRFloatingPointValue c0, IRFloatingPointValue c1) { return c0 * c1; },
            "*",
            v0,
            v1);
    }
    // Integer division and remainder are folded by `MathIntOps::div` and `MathIntOps::rem`, which
    // divide magnitudes as unsigned values, so `INT64_MIN / -1` cannot trap the host as x86-64
    // `idiv` would. Signed `MIN / -1` and `MIN % -1` are target-defined for every width, so they
    // are reported and left unfolded. A division by a zero constant does not reach these
    // functions: the scalar cases of `interpretOverLattice` report it as E30002 first, and a
    // composite divisor is caught by the zero check in `evalCompositeOverLattice`, with the
    // report emitted by `reportCompositeDivideByZero` once the propagation converges.
    LatticeVal evalDiv(IRInst* inst, IRType* resultType, LatticeVal v0, LatticeVal v1)
    {
        return genEvalImpl(
            inst,
            resultType,
            MathIntOps::div,
            [](IRFloatingPointValue c0, IRFloatingPointValue c1) { return c0 / c1; },
            "/",
            v0,
            v1);
    }
    LatticeVal evalRem(IRInst* inst, IRType* resultType, LatticeVal v0, LatticeVal v1)
    {
        return genEvalImpl(
            inst,
            resultType,
            MathIntOps::rem,
            [](IRFloatingPointValue c0, IRFloatingPointValue c1) { return fmod(c0, c1); },
            "%",
            v0,
            v1);
    }
    LatticeVal evalEql(LatticeVal v0, LatticeVal v1)
    {
        return evalComparisonImpl(
            v0,
            v1,
            MathIntOps::compEql,
            [](IRFloatingPointValue c0, IRFloatingPointValue c1) { return c0 == c1; });
    }
    LatticeVal evalNeq(LatticeVal v0, LatticeVal v1)
    {
        return evalComparisonImpl(
            v0,
            v1,
            MathIntOps::compNeq,
            [](IRFloatingPointValue c0, IRFloatingPointValue c1) { return c0 != c1; });
    }
    LatticeVal evalGeq(LatticeVal v0, LatticeVal v1)
    {
        return evalComparisonImpl(
            v0,
            v1,
            MathIntOps::compGeq,
            [](IRFloatingPointValue c0, IRFloatingPointValue c1) { return c0 >= c1; });
    }
    LatticeVal evalLeq(LatticeVal v0, LatticeVal v1)
    {
        return evalComparisonImpl(
            v0,
            v1,
            MathIntOps::compLeq,
            [](IRFloatingPointValue c0, IRFloatingPointValue c1) { return c0 <= c1; });
    }
    LatticeVal evalGreater(LatticeVal v0, LatticeVal v1)
    {
        return evalComparisonImpl(
            v0,
            v1,
            MathIntOps::compGreater,
            [](IRFloatingPointValue c0, IRFloatingPointValue c1) { return c0 > c1; });
    }
    LatticeVal evalLess(LatticeVal v0, LatticeVal v1)
    {
        return evalComparisonImpl(
            v0,
            v1,
            MathIntOps::compLess,
            [](IRFloatingPointValue c0, IRFloatingPointValue c1) { return c0 < c1; });
    }
    LatticeVal evalAnd(IRInst* inst, IRType* resultType, LatticeVal v0, LatticeVal v1)
    {
        return genEvalImpl(inst, resultType, MathIntOps::logicalAnd, false, "&&", v0, v1);
    }
    LatticeVal evalOr(IRInst* inst, IRType* resultType, LatticeVal v0, LatticeVal v1)
    {
        return genEvalImpl(inst, resultType, MathIntOps::logicalOr, false, "||", v0, v1);
    }
    LatticeVal evalNot(IRInst* inst, IRType* resultType, LatticeVal v0)
    {
        return genEvalImpl(inst, resultType, MathIntOps::logicalNot, false, "!", v0);
    }
    LatticeVal evalBitAnd(IRInst* inst, IRType* resultType, LatticeVal v0, LatticeVal v1)
    {
        return genEvalImpl(inst, resultType, MathIntOps::bitwiseAnd, false, "&", v0, v1);
    }
    LatticeVal evalBitOr(IRInst* inst, IRType* resultType, LatticeVal v0, LatticeVal v1)
    {
        return genEvalImpl(inst, resultType, MathIntOps::bitwiseOr, false, "|", v0, v1);
    }
    LatticeVal evalBitNot(IRInst* inst, IRType* resultType, LatticeVal v0)
    {
        return genEvalImpl(inst, resultType, MathIntOps::bitwiseNot, false, "~", v0);
    }
    LatticeVal evalBitXor(IRInst* inst, IRType* resultType, LatticeVal v0, LatticeVal v1)
    {
        return genEvalImpl(inst, resultType, MathIntOps::bitwiseXor, false, "^", v0, v1);
    }
    LatticeVal evalLsh(IRInst* inst, IRType* resultType, LatticeVal v0, LatticeVal v1)
    {
        return genEvalImpl(inst, resultType, MathIntOps::lsh, false, "<<", v0, v1);
    }
    LatticeVal evalRsh(IRInst* inst, IRType* resultType, LatticeVal v0, LatticeVal v1)
    {
        return genEvalImpl(inst, resultType, MathIntOps::rsh, false, ">>", v0, v1);
    }
    LatticeVal evalNeg(IRInst* inst, IRType* resultType, LatticeVal v0)
    {
        return genEvalImpl(
            inst,
            resultType,
            MathIntOps::neg,
            [](IRFloatingPointValue c) -> IRFloatingPointValue { return -c; },
            "-",
            v0);
    }

    LatticeVal evalBitCast(IRType* type, LatticeVal v0)
    {
        SLANG_SCCP_RETURN_IF_NONE_OR_ANY(v0)
        auto c0 = as<IRConstant>(v0.value);
        // A composite constant (a make tree) is not a scalar whose bits the bit-cast can
        // read. This guard is reachable in practice: `bit_cast` accepts vector and matrix
        // operands, and a vector-to-scalar bit-cast arrives here with a constant make-tree
        // operand.
        if (!c0)
            return LatticeVal::getAny();

        uint64_t sourceValueBits = 0;
        switch (c0->getDataType()->getOp())
        {
        case kIROp_FloatType:
            {
                // A `float` literal is read back by its bits; a `(float)` cast would quiet a
                // signaling NaN.
                sourceValueBits = DoubleToFloatBits(c0->value.floatVal);
                break;
            }
        case kIROp_DoubleType:
            {
                double dval = c0->value.floatVal;
                memcpy(&sourceValueBits, &dval, sizeof(dval));
                break;
            }
        case kIROp_BoolType:
            {
                sourceValueBits = c0->value.intVal;
                break;
            }
        default:
            if (isIntegralType(c0->getDataType()))
            {
                sourceValueBits = c0->value.intVal;
            }
            else
            {
                return LatticeVal::getAny();
            }
            break;
        }

        IRInst* resultVal = nullptr;
        switch (type->getOp())
        {
        case kIROp_Int64Type:
        case kIROp_UInt64Type:
            resultVal = getBuilder()->getIntValue(type, sourceValueBits);
            break;
        case kIROp_IntType:
        case kIROp_UIntType:
            resultVal = getBuilder()->getIntValue(type, (uint32_t)sourceValueBits);
            break;
        case kIROp_IntPtrType:
        case kIROp_UIntPtrType:
            // If running without targetProgram, we can't propagate
            // pointer-sized types because we don't know what the pointer size
            // is.
            if (shared->targetProgram)
            {
                if (getPointerSize(shared->targetProgram->getTargetReq()) == sizeof(uint64_t))
                    resultVal = getBuilder()->getIntValue(type, sourceValueBits);
                else
                    resultVal = getBuilder()->getIntValue(type, (uint32_t)sourceValueBits);
            }
            break;
        case kIROp_FloatType:
            {
                // Widening the bits through a `float` would quiet a signaling NaN.
                resultVal =
                    getBuilder()->getFloatValue(type, FloatBitsToDouble((uint32_t)sourceValueBits));
            }
            break;
        case kIROp_DoubleType:
            resultVal = getBuilder()->getFloatValue(type, Int64AsDouble(sourceValueBits));
            break;
        default:
            break;
        }
        if (!resultVal)
            return LatticeVal::getAny();
        return LatticeVal::getConstant(resultVal);
    }

    LatticeVal evalSelect(LatticeVal v0, LatticeVal v1, LatticeVal v2)
    {
        SLANG_SCCP_RETURN_IF_NONE_OR_ANY(v0)
        auto c0 = as<IRConstant>(v0.value);
        // A composite constant (a make tree) is not a condition the select can decide on;
        // treat it as `Any`.
        if (!c0)
            return LatticeVal::getAny();
        return c0->value.intVal != 0 ? v1 : v2;
    }

    /// Return the lattice value of element `index` of the operand lattice value `v`. A
    /// scalar constant returns itself, broadcast to every element, matching the language's
    /// scalar-operand rules; a `makeVectorFromScalar`/`makeMatrixFromScalar` splat does the
    /// same through its scalar operand; and a make-tree operand contributes the lattice
    /// value of its element instruction -- so an element operation that has already folded
    /// contributes its folded constant, which is what lets `makeVector(x * 2, 3) +
    /// makeVector(4, 2)` fold once `x * 2` does. The caller has already checked that the
    /// operand provides exactly one constant per element of the result, so `index` stays
    /// below the operand's element count.
    LatticeVal getCompositeOperandElement(const LatticeVal& v, UInt index)
    {
        if (as<IRConstant>(v.value))
            return v;
        if (v.value->getOp() == kIROp_MakeVectorFromScalar ||
            v.value->getOp() == kIROp_MakeMatrixFromScalar)
            return getLatticeVal(v.value->getOperand(0));
        if (v.value->getOp() == kIROp_MakeVector || v.value->getOp() == kIROp_MakeMatrix)
            return getLatticeVal(v.value->getOperand(index));
        return LatticeVal::getAny();
    }

    /// Return true if the constant-composite lattice value `v` has the integer constant zero
    /// among its elements: a scalar constant is itself the (broadcast) element, a
    /// `makeVectorFromScalar`/`makeMatrixFromScalar` splat contributes its scalar to every
    /// element, and make trees are walked through their operands' lattice values -- so an
    /// element operation that already folded contributes its folded constant. A matrix
    /// built row-wise (one vector operand per row) is flattened through those rows. Any
    /// non-constant element simply has no zero to find.
    bool constantCompositeHasIntegerZero(const LatticeVal& v)
    {
        if (v.flavor != LatticeVal::Flavor::Constant)
            return false;
        IRInst* value = v.value;
        if (as<IRConstant>(value))
            return isIntegerZeroConstant(value);
        switch (value->getOp())
        {
        case kIROp_MakeVectorFromScalar:
        case kIROp_MakeMatrixFromScalar:
            // Read the scalar's lattice value, not the operand instruction: a splat whose
            // scalar folds to zero during the propagation carries the folded zero in the
            // lattice, while the operand instruction is still the operation that produced it.
            return constantCompositeHasIntegerZero(getLatticeVal(value->getOperand(0)));
        case kIROp_MakeVector:
        case kIROp_MakeMatrix:
            break;
        default:
            return false;
        }
        for (UInt i = 0; i < value->getOperandCount(); i++)
        {
            if (constantCompositeHasIntegerZero(getLatticeVal(value->getOperand(i))))
                return true;
        }
        return false;
    }

    /// Fold `inst`, a vector- or matrix-typed operation, one element at a time.
    /// `elementEval` evaluates a single element from that element's operand lattice values
    /// with the scalar evaluators, and the folded element constants assemble into a
    /// `makeVector`/`makeMatrix` tree inserted right before `inst` -- the one representation
    /// of a constant composite that the emitters already consume.
    template<typename TElementEval>
    LatticeVal evalCompositeElements(
        IRInst* inst,
        UInt elementCount,
        const ShortList<LatticeVal, 3>& operandVals,
        TElementEval&& elementEval)
    {
        List<IRInst*> resultElements;
        for (UInt i = 0; i < elementCount; i++)
        {
            // The operand lattice values are all `Constant`, but an element lattice value can
            // still be `None` (not yet refined) or `Any` (widened since its tree's value was
            // computed); propagate that like the scalar evaluators do.
            ShortList<LatticeVal, 3> elementOperands;
            for (UInt j = 0; j < operandVals.getCount(); j++)
            {
                auto elementOperand = getCompositeOperandElement(operandVals[j], i);
                SLANG_SCCP_RETURN_IF_NONE_OR_ANY(elementOperand)
                elementOperands.add(elementOperand);
            }
            auto elementResult = elementEval(elementOperands);
            SLANG_SCCP_RETURN_IF_NONE_OR_ANY(elementResult)
            resultElements.add(elementResult.value);
        }
        auto compositeType = inst->getDataType();

        // Reuse the tree a previous evaluation of this instruction produced when the new
        // element results are the same constants. The lattice compares constants by
        // pointer, so emitting a fresh -- but equal -- tree registers as a value change on
        // every re-evaluation and re-queues this instruction's users, which compounds
        // along a chain of folds (a 24-link `x = x + x` vector chain measured 77 s
        // before this reuse). A re-evaluation that produces the same elements is a
        // worklist no-op when it returns the existing tree.
        LatticeVal previousVal;
        if (mapInstToLatticeVal.tryGetValue(inst, previousVal) &&
            previousVal.flavor == LatticeVal::Flavor::Constant)
        {
            IRInst* candidate = previousVal.value;
            if ((candidate->getOp() == kIROp_MakeVector ||
                 candidate->getOp() == kIROp_MakeMatrix) &&
                candidate->getDataType() == compositeType &&
                candidate->getOperandCount() == elementCount)
            {
                bool sameElements = true;
                for (UInt i = 0; i < elementCount; i++)
                {
                    if (candidate->getOperand(i) != resultElements[i])
                    {
                        sameElements = false;
                        break;
                    }
                }
                if (sameElements)
                    return LatticeVal::getConstant(candidate);
            }
        }

        getBuilder()->setInsertBefore(inst);
        auto resultTree = as<IRVectorType>(compositeType) ? getBuilder()->emitMakeVector(
                                                                compositeType,
                                                                elementCount,
                                                                resultElements.getBuffer())
                                                          : getBuilder()->emitMakeMatrix(
                                                                compositeType,
                                                                elementCount,
                                                                resultElements.getBuffer());
        return LatticeVal::getConstant(resultTree);
    }

    /// Fold a vector or matrix operation on all-constant operands component-wise, like the
    /// scalar evaluators fold scalars. Composite constants are `makeVector`/`makeMatrix`
    /// trees of element constants; a scalar operand broadcasts to every element.
    ///
    /// Only operations whose element-wise semantics are the composite semantics are folded:
    /// arithmetic (including division and remainder), bit operations, shifts, logical
    /// operations, comparisons, and `select`. A cast or bit-cast of a composite has a
    /// separate cause (shader-slang/slang#13444) and stays unfolded, and the matrix-product
    /// `mul()` intrinsic lowers to a call, so it never appears here.
    LatticeVal evalCompositeOverLattice(IRInst* inst)
    {
        ShortList<LatticeVal, 3> operandVals;
        for (UInt i = 0; i < inst->getOperandCount(); i++)
        {
            auto operandVal = getLatticeVal(inst->getOperand(i));
            SLANG_SCCP_RETURN_IF_NONE_OR_ANY(operandVal)
            operandVals.add(operandVal);
        }

        auto compositeType = inst->getDataType();
        IRType* elementType = nullptr;
        UInt elementCount = 0;
        if (auto vectorType = as<IRVectorType>(compositeType))
        {
            elementType = vectorType->getElementType();
            if (auto countLit = as<IRIntLit>(vectorType->getElementCount()))
                elementCount = (UInt)countLit->getValue();
        }
        else if (auto matrixType = as<IRMatrixType>(compositeType))
        {
            elementType = matrixType->getElementType();
            auto rowCountLit = as<IRIntLit>(matrixType->getRowCount());
            auto columnCountLit = as<IRIntLit>(matrixType->getColumnCount());
            if (rowCountLit && columnCountLit)
                elementCount = (UInt)(rowCountLit->getValue() * columnCountLit->getValue());
        }
        // A composite with a symbolic element count (a generic parameter) has no
        // component-wise fold.
        if (!elementType || elementCount == 0)
            return LatticeVal::getAny();

        // A composite operand must provide exactly one constant per element: a flat make
        // tree has one operand per element, a splat broadcasts one operand to all of them,
        // and a row-form `makeMatrix` (one vector operand per row) is left unfolded rather
        // than committed to a flat-index layout this fold would have to invent for it.
        for (UInt i = 0; i < operandVals.getCount(); i++)
        {
            auto operandVal = operandVals[i];
            auto operandOp = operandVal.value->getOp();
            if (as<IRConstant>(operandVal.value) || operandOp == kIROp_MakeVectorFromScalar ||
                operandOp == kIROp_MakeMatrixFromScalar)
                continue;
            if (operandVal.value->getOperandCount() != elementCount)
                return LatticeVal::getAny();
        }

        // The element evaluators are the scalar ones: a binary/unary arithmetic evaluator
        // folds each element to `elementType`, and a comparison folds each element to a
        // `bool`, exactly like the scalar cases of the same operation.
        auto evalBinary =
            [&](LatticeVal (SCCPContext::*eval)(IRInst*, IRType*, LatticeVal, LatticeVal))
        {
            return evalCompositeElements(
                inst,
                elementCount,
                operandVals,
                [this, inst, elementType, eval](const ShortList<LatticeVal, 3>& e)
                { return (this->*eval)(inst, elementType, e[0], e[1]); });
        };
        auto evalUnary = [&](LatticeVal (SCCPContext::*eval)(IRInst*, IRType*, LatticeVal))
        {
            return evalCompositeElements(
                inst,
                elementCount,
                operandVals,
                [this, inst, elementType, eval](const ShortList<LatticeVal, 3>& e)
                { return (this->*eval)(inst, elementType, e[0]); });
        };

        auto evalComparison = [&](LatticeVal (SCCPContext::*eval)(LatticeVal, LatticeVal))
        {
            return evalCompositeElements(
                inst,
                elementCount,
                operandVals,
                [this, eval](const ShortList<LatticeVal, 3>& e)
                { return (this->*eval)(e[0], e[1]); });
        };
        switch (inst->getOp())
        {
        case kIROp_Add:
        case kIROp_ConstexprAdd:
            return evalBinary(&SCCPContext::evalAdd);
        case kIROp_Sub:
        case kIROp_ConstexprSub:
            return evalBinary(&SCCPContext::evalSub);
        case kIROp_Mul:
        case kIROp_ConstexprMul:
            return evalBinary(&SCCPContext::evalMul);
        case kIROp_Neg:
        case kIROp_ConstexprNeg:
            return evalUnary(&SCCPContext::evalNeg);
        case kIROp_BitAnd:
        case kIROp_ConstexprBitAnd:
            return evalBinary(&SCCPContext::evalBitAnd);
        case kIROp_BitOr:
        case kIROp_ConstexprBitOr:
            return evalBinary(&SCCPContext::evalBitOr);
        case kIROp_BitXor:
        case kIROp_ConstexprBitXor:
            return evalBinary(&SCCPContext::evalBitXor);
        case kIROp_BitNot:
        case kIROp_ConstexprBitNot:
            return evalUnary(&SCCPContext::evalBitNot);
        case kIROp_Lsh:
        case kIROp_ConstexprShl:
            return evalBinary(&SCCPContext::evalLsh);
        case kIROp_Rsh:
        case kIROp_ConstexprShr:
            return evalBinary(&SCCPContext::evalRsh);
        case kIROp_And:
        case kIROp_ConstexprAnd:
            return evalBinary(&SCCPContext::evalAnd);
        case kIROp_Or:
        case kIROp_ConstexprOr:
            return evalBinary(&SCCPContext::evalOr);
        case kIROp_Not:
        case kIROp_ConstexprNot:
            return evalUnary(&SCCPContext::evalNot);
        case kIROp_Eql:
        case kIROp_ConstexprEql:
            return evalComparison(&SCCPContext::evalEql);
        case kIROp_Neq:
        case kIROp_ConstexprNeq:
            return evalComparison(&SCCPContext::evalNeq);
        case kIROp_Greater:
        case kIROp_ConstexprGreater:
            return evalComparison(&SCCPContext::evalGreater);
        case kIROp_Less:
        case kIROp_ConstexprLess:
            return evalComparison(&SCCPContext::evalLess);
        case kIROp_Leq:
        case kIROp_ConstexprLeq:
            return evalComparison(&SCCPContext::evalLeq);
        case kIROp_Geq:
        case kIROp_ConstexprGeq:
            return evalComparison(&SCCPContext::evalGeq);
        case kIROp_Select:
        case kIROp_ConstexprSelect:
            {
                // A scalar condition selects the whole composite operand, like the scalar
                // `evalSelect`; a composite condition selects per element.
                if (as<IRConstant>(operandVals[0].value))
                    return evalSelect(operandVals[0], operandVals[1], operandVals[2]);
                return evalCompositeElements(
                    inst,
                    elementCount,
                    operandVals,
                    [this](const ShortList<LatticeVal, 3>& e)
                    { return evalSelect(e[0], e[1], e[2]); });
            }
        case kIROp_Div:
        case kIROp_ConstexprDiv:
            {
                // A zero element in the divisor leaves the whole operation unfolded, like
                // the scalar case; `reportCompositeDivideByZero` reports it after the
                // propagation has converged.
                if (constantCompositeHasIntegerZero(operandVals[1]))
                    return LatticeVal::getAny();
                return evalBinary(&SCCPContext::evalDiv);
            }
        case kIROp_IRem:
        case kIROp_FRem:
        case kIROp_ConstexprIRem:
            {
                // A zero element in the divisor leaves the whole operation unfolded, like
                // the scalar case; `reportCompositeDivideByZero` reports it after the
                // propagation has converged.
                if (constantCompositeHasIntegerZero(operandVals[1]))
                    return LatticeVal::getAny();
                return evalBinary(&SCCPContext::evalRem);
            }
        default:
            return LatticeVal::getAny();
        }
    }

    // In order to perform constant folding, we need to be able to
    // interpret an instruction over the lattice values.
    //
    LatticeVal interpretOverLattice(IRInst* inst)
    {
        SLANG_UNUSED(inst);

        // Certain instruction always produce constants, and we
        // want to special-case them here.
        switch (inst->getOp())
        {
        case kIROp_IntLit:
        case kIROp_FloatLit:
        case kIROp_StringLit:
        case kIROp_BoolLit:
            return LatticeVal::getConstant(inst);

        case kIROp_MakeVector:
        case kIROp_MakeMatrix:
        case kIROp_MakeVectorFromScalar:
        case kIROp_MakeMatrixFromScalar:
            {
                // A constant-composite constructor is a constant exactly when every element
                // is, so its lattice value follows its operand lattice values the same way
                // the scalar evaluators treat theirs. This case is what re-interprets the
                // constructor when an element operation refines: consider
                // `makeVector(x * 2, 3)` in a loop body, where the `x * 2` lattice value
                // moves from `None` to a constant after the back edge -- the worklist
                // re-queues the constructor, its value moves from `None` to `Constant`
                // here, and its users are re-queued in turn, keeping every consumer's
                // estimate in step with the new element constants.
                for (UInt i = 0; i < inst->getOperandCount(); i++)
                {
                    auto elementVal = getLatticeVal(inst->getOperand(i));
                    SLANG_SCCP_RETURN_IF_NONE_OR_ANY(elementVal)
                }
                return LatticeVal::getConstant(inst);
            }

        // We might also want to special-case certain
        // instructions where we shouldn't bother trying to
        // constant-fold them and should just default to the
        // `Any` value right away.
        case kIROp_Call:
        case kIROp_ByteAddressBufferLoad:
        case kIROp_ByteAddressBufferStore:
        case kIROp_Alloca:
        case kIROp_Store:
        case kIROp_Load:
            return LatticeVal::getAny();
        default:
            break;
        }

        // TODO: We should now look up the lattice values for
        // the operands of the instruction.
        //
        // If all of the operands have `Constant` lattice values,
        // then we can potential execute the operation directly
        // on those constant values, create a fresh `IRConstant`,
        // and return a `Constant` lattice value for it. This
        // would allow us to achieve true constant folding here.
        //
        // Textbook discussions of SCCP often point out that it
        // is also possible to perform certain algebraic simplifications
        // here, such as evaluating a multiply by a `Constant` zero
        // to zero.
        //
        // As a default, if any operand has the `Any` value
        // then the result of the operation should be treated as
        // `Any`. There are exceptions to this, however, with the
        // multiply-by-zero example being an important example.
        // If we had previously decided that (Any * None) -> Any
        // but then we refine our estimates and have (Any * Constant(0)) -> Constant(0)
        // then we have violated the monotonicity rules for how
        // our values move through the lattice, and we may break
        // the convergence guarantees of the analysis.
        //
        // When we have a mix of `None` and `Constant` operands,
        // then the `None` values imply that our operation is using
        // uninitialized data or the results of undefined behavior.
        // We could try to propagate the `None` through, and allow
        // the compiler to speculatively assume that the operation
        // produces whatever value we find convenient. Alternatively,
        // we can be less aggressive and treat an operation with
        // `None` inputs as producing `Any` to make sure we don't
        // optimize the code based on non-obvious assumptions.
        //
        // We implement basic folding operations for scalar values, plus
        // component-wise folding of vector and matrix values whose elements are all
        // constant.
        if (hasCompositeResultType(inst))
            return evalCompositeOverLattice(inst);
        if (!as<IRBasicType>(inst->getDataType()) && !as<IRPackedFloatType>(inst->getDataType()))
            return LatticeVal::getAny();

        switch (inst->getOp())
        {
        case kIROp_IntCast:
        case kIROp_ConstexprIntCast:
        case kIROp_FloatCast:
        case kIROp_ConstexprFloatCast:
        case kIROp_CastIntToFloat:
        case kIROp_ConstexprCastIntToFloat:
        case kIROp_CastFloatToInt:
        case kIROp_ConstexprCastFloatToInt:
        case kIROp_ConstexprCastIntToEnum:
        case kIROp_ConstexprCastEnumToInt:
        case kIROp_ConstexprEnumCast:
            switch (inst->getOperandCount())
            {
            case 1:
                return evalCast(inst->getDataType(), getLatticeVal(inst->getOperand(0)));

            default:
                return LatticeVal::getAny();
            }
        case kIROp_DefaultConstruct:
            return evalDefaultConstruct(inst->getDataType());
        case kIROp_Add:
        case kIROp_ConstexprAdd:
            return evalAdd(
                inst,
                inst->getDataType(),
                getLatticeVal(inst->getOperand(0)),
                getLatticeVal(inst->getOperand(1)));
        case kIROp_Sub:
        case kIROp_ConstexprSub:
            return evalSub(
                inst,
                inst->getDataType(),
                getLatticeVal(inst->getOperand(0)),
                getLatticeVal(inst->getOperand(1)));
        case kIROp_Mul:
        case kIROp_ConstexprMul:
            return evalMul(
                inst,
                inst->getDataType(),
                getLatticeVal(inst->getOperand(0)),
                getLatticeVal(inst->getOperand(1)));
        case kIROp_Div:
        case kIROp_ConstexprDiv:
            {
                // A division by zero is reported once the propagation has converged, because
                // the divisor may still turn out not to be a constant.
                auto divisor = getLatticeVal(inst->getOperand(1));
                if (isIntegerZeroDivisor(divisor))
                {
                    if (shared->sink)
                        pendingFoldReports[inst] =
                            PendingFoldReport{.kind = PendingFoldReport::Kind::DivideByZero};
                    return LatticeVal::getAny();
                }
                return evalDiv(
                    inst,
                    inst->getDataType(),
                    getLatticeVal(inst->getOperand(0)),
                    divisor);
            }
        case kIROp_FRem:
        case kIROp_IRem:
        case kIROp_ConstexprIRem:
            {
                // A division by zero is reported once the propagation has converged, because
                // the divisor may still turn out not to be a constant.
                auto divisor = getLatticeVal(inst->getOperand(1));
                if (isIntegerZeroDivisor(divisor))
                {
                    if (shared->sink)
                        pendingFoldReports[inst] =
                            PendingFoldReport{.kind = PendingFoldReport::Kind::DivideByZero};
                    return LatticeVal::getAny();
                }
                return evalRem(
                    inst,
                    inst->getDataType(),
                    getLatticeVal(inst->getOperand(0)),
                    divisor);
            }
        case kIROp_Eql:
        case kIROp_ConstexprEql:
            return evalEql(getLatticeVal(inst->getOperand(0)), getLatticeVal(inst->getOperand(1)));
        case kIROp_Neq:
        case kIROp_ConstexprNeq:
            return evalNeq(getLatticeVal(inst->getOperand(0)), getLatticeVal(inst->getOperand(1)));
        case kIROp_Greater:
        case kIROp_ConstexprGreater:
            return evalGreater(
                getLatticeVal(inst->getOperand(0)),
                getLatticeVal(inst->getOperand(1)));
        case kIROp_Less:
        case kIROp_ConstexprLess:
            return evalLess(getLatticeVal(inst->getOperand(0)), getLatticeVal(inst->getOperand(1)));
        case kIROp_Leq:
        case kIROp_ConstexprLeq:
            return evalLeq(getLatticeVal(inst->getOperand(0)), getLatticeVal(inst->getOperand(1)));
        case kIROp_Geq:
        case kIROp_ConstexprGeq:
            return evalGeq(getLatticeVal(inst->getOperand(0)), getLatticeVal(inst->getOperand(1)));
        case kIROp_And:
        case kIROp_ConstexprAnd:
            return evalAnd(
                inst,
                inst->getDataType(),
                getLatticeVal(inst->getOperand(0)),
                getLatticeVal(inst->getOperand(1)));
        case kIROp_Or:
        case kIROp_ConstexprOr:
            return evalOr(
                inst,
                inst->getDataType(),
                getLatticeVal(inst->getOperand(0)),
                getLatticeVal(inst->getOperand(1)));
        case kIROp_Not:
        case kIROp_ConstexprNot:
            return evalNot(inst, inst->getDataType(), getLatticeVal(inst->getOperand(0)));
        case kIROp_BitAnd:
        case kIROp_ConstexprBitAnd:
            return evalBitAnd(
                inst,
                inst->getDataType(),
                getLatticeVal(inst->getOperand(0)),
                getLatticeVal(inst->getOperand(1)));
        case kIROp_BitOr:
        case kIROp_ConstexprBitOr:
            return evalBitOr(
                inst,
                inst->getDataType(),
                getLatticeVal(inst->getOperand(0)),
                getLatticeVal(inst->getOperand(1)));
        case kIROp_BitNot:
        case kIROp_ConstexprBitNot:
            return evalBitNot(inst, inst->getDataType(), getLatticeVal(inst->getOperand(0)));
        case kIROp_BitXor:
        case kIROp_ConstexprBitXor:
            return evalBitXor(
                inst,
                inst->getDataType(),
                getLatticeVal(inst->getOperand(0)),
                getLatticeVal(inst->getOperand(1)));
        case kIROp_BitCast:
            return evalBitCast(inst->getDataType(), getLatticeVal(inst->getOperand(0)));
        case kIROp_Neg:
        case kIROp_ConstexprNeg:
            return evalNeg(inst, inst->getDataType(), getLatticeVal(inst->getOperand(0)));
        case kIROp_Lsh:
        case kIROp_ConstexprShl:
            return evalLsh(
                inst,
                inst->getDataType(),
                getLatticeVal(inst->getOperand(0)),
                getLatticeVal(inst->getOperand(1)));
        case kIROp_Rsh:
        case kIROp_ConstexprShr:
            return evalRsh(
                inst,
                inst->getDataType(),
                getLatticeVal(inst->getOperand(0)),
                getLatticeVal(inst->getOperand(1)));
        case kIROp_Select:
        case kIROp_ConstexprSelect:
            return evalSelect(
                getLatticeVal(inst->getOperand(0)),
                getLatticeVal(inst->getOperand(1)),
                getLatticeVal(inst->getOperand(2)));
        default:
            break;
        }

        // A safe default is to assume that every instruction not
        // handled by one of the cases above could produce *any*
        // value whatsoever.
        return LatticeVal::getAny();
    }


    // For basic blocks, we will do tracking very similar to what we do for
    // ordinary instructions, just with a simpler lattice: every block
    // will either be marked as "never executed" or in a "possibly executed"
    // state. We track this as a set of the blocks that have been
    // marked as possibly executed, plus a getter and setter function.

    HashSet<IRBlock*> executedBlocks;

    bool isMarkedAsExecuted(IRBlock* block) { return executedBlocks.contains(block); }

    void markAsExecuted(IRBlock* block) { executedBlocks.add(block); }

    // The core of the algorithm is based on two work lists.
    // One list holds CFG nodes (basic blocks) that we have
    // discovered might execute, and thus need to be processed,
    // and the other holds SSA nodes (instructions) that need
    // their "estimated" value to be updated.

    List<IRBlock*> cfgWorkList;
    List<IRInst*> ssaWorkList;

    // A key operation is to take an IR instruction and update
    // its "estimated" value on the lattice. This might happen when
    // we first discover the instruction could be executed, or
    // when we discover that one or more of its operands has
    // changed its lattice value so that we need to update our estimate.
    //
    void updateValueForInst(IRInst* inst)
    {
        // Block parameters are conceptually SSA "phi nodes", and it
        // doesn't make sense to update their values here, because the
        // actual candidate values for them comes from the predecessor blocks
        // that provide arguments. We will see that logic shortly, when
        // handling `IRUnconditionalBranch`.
        //
        if (as<IRParam, IRDynamicCastBehavior::NoUnwrap>(inst))
            return;

        // We want to special-case terminator instructions here,
        // since abstract interpretation of them should cause blocks to
        // be marked as executed, etc.
        //
        if (const auto terminator = as<IRTerminatorInst>(inst); terminator)
        {
            if (auto unconditionalBranch = as<IRUnconditionalBranch>(inst))
            {
                // When our abstract interpreter "executes" an unconditional
                // branch, it needs to mark the target block as potentially
                // executed. We do this by adding the target to our CFG work list.
                //
                auto target = unconditionalBranch->getTargetBlock();
                cfgWorkList.add(target);

                // Besides transferring control to another block, the other
                // thing our unconditional branch instructions do is provide
                // the arguments for phi nodes in the target block.
                // We thus need to interpret each argument on the branch
                // instruction like an "assignment" to the corresponding
                // parameter of the target block.
                //
                UInt argCount = unconditionalBranch->getArgCount();
                IRParam* pp = target->getFirstParam();
                for (UInt aa = 0; aa < argCount; ++aa, pp = pp->getNextParam())
                {
                    IRInst* arg = unconditionalBranch->getArg(aa);
                    IRInst* param = pp;

                    // We expect the number of arguments and parameters to match,
                    // or else the IR is violating its own invariants.
                    //
                    SLANG_ASSERT(param);

                    // We will update the value for the target block's parameter
                    // using our "meet" operation (union of sets of possible values)
                    //
                    LatticeVal oldVal = getLatticeVal(param);

                    // If we've already determined that the block parameter could
                    // have any value whatsoever, there is no reason to bother
                    // updating it.
                    //
                    if (oldVal.flavor == LatticeVal::Flavor::Any)
                        continue;

                    // We can look up the lattice value for the argument,
                    // because we should have interpreted it already
                    //
                    LatticeVal argVal = getLatticeVal(arg);

                    // Now we apply the meet operation and see if the value changed.
                    //
                    LatticeVal newVal = meet(oldVal, argVal);
                    if (newVal != oldVal)
                    {
                        // If the "estimated" value for the parameter has changed,
                        // then we need to update it in our dictionary, and then
                        // make sure that all of the users of the parameter get
                        // their estimates updated as well.
                        //
                        setLatticeVal(param, newVal);
                        for (auto use = param->firstUse; use; use = use->nextUse)
                        {
                            ssaWorkList.add(use->getUser());
                        }
                    }
                }
            }
            else if (auto conditionalBranch = as<IRConditionalBranch>(inst))
            {
                // An `IRConditionalBranch` is used for two-way branches.
                // We will look at the lattice value for the condition,
                // to see if we can narrow down which of the two ways
                // might actually be taken.
                //
                auto condVal = getLatticeVal(conditionalBranch->getCondition());

                // We do not expect to see a `None` value here, because that
                // would mean the user is branching based on an undefined
                // value.
                //
                // TODO: We should make sure there is no way for the user
                // to trigger this assert with bad code that involves
                // uninitialized variables. Right now we don't special
                // case the `undefined` instruction when computing lattice
                // values, so it shouldn't be a problem.
                //
                SLANG_ASSERT(condVal.flavor != LatticeVal::Flavor::None);

                // If the branch condition is a constant, we expect it to
                // be a Boolean constant. We won't assert that it is the
                // case here, just to be defensive.
                //
                if (condVal.flavor == LatticeVal::Flavor::Constant)
                {
                    if (auto boolConst = as<IRBoolLit>(condVal.value))
                    {
                        // Only one of the two targe blocks is possible to
                        // execute, based on what we know of the condition,
                        // so we will add that target to our work list and
                        // bail out now.
                        //
                        auto target = boolConst->getValue() ? conditionalBranch->getTrueBlock()
                                                            : conditionalBranch->getFalseBlock();
                        cfgWorkList.add(target);
                        return;
                    }
                }

                // As a fallback, if the condition isn't constant
                // (or somehow wasn't a Boolean constnat), we will
                // assume that either side of the branch could be
                // taken, so that both of the target blocks are
                // potentially executed.
                //
                cfgWorkList.add(conditionalBranch->getTrueBlock());
                cfgWorkList.add(conditionalBranch->getFalseBlock());
            }
            else if (auto switchInst = as<IRSwitch>(inst))
            {
                // The handling of a `switch` instruction is similar to the
                // case for a two-way branch, with the main difference that
                // we have to deal with an integer condition value.

                auto condVal = getLatticeVal(switchInst->getCondition());
                SLANG_ASSERT(condVal.flavor != LatticeVal::Flavor::None);

                UInt caseCount = switchInst->getCaseCount();
                if (condVal.flavor == LatticeVal::Flavor::Constant)
                {
                    if (auto condConst = as<IRIntLit>(condVal.value))
                    {
                        // At this point we have a constant integer condition
                        // value, and we just need to find the case (if any)
                        // that matches it. We will default to considering
                        // the `default` label as the target.
                        //
                        auto target = switchInst->getDefaultLabel();
                        for (UInt cc = 0; cc < caseCount; ++cc)
                        {
                            if (auto caseConst = as<IRIntLit>(switchInst->getCaseValue(cc)))
                            {
                                if (caseConst->getValue() == condConst->getValue())
                                {
                                    target = switchInst->getCaseLabel(cc);
                                    break;
                                }
                            }
                        }

                        // Whatever single block we decided will get executed,
                        // we need to make sure it gets processed and then bail.
                        //
                        cfgWorkList.add(target);
                        return;
                    }
                }

                // The fallback is to assume that the `switch` instruction might
                // branch to any of its cases, or the `default` label.
                //
                for (UInt cc = 0; cc < caseCount; ++cc)
                {
                    cfgWorkList.add(switchInst->getCaseLabel(cc));
                }
                cfgWorkList.add(switchInst->getDefaultLabel());
            }
            else if (auto targetSwitch = as<IRTargetSwitch>(inst))
            {
                for (UInt cc = 0; cc < targetSwitch->getCaseCount(); ++cc)
                {
                    cfgWorkList.add(targetSwitch->getCaseBlock(cc));
                }
            }
            // There are other cases of terminator instructions not handled
            // above (e.g., `return` instructions), but these can't cause
            // additional basic blocks in the CFG to execute, so we don't
            // need to consider them here.
            //
            // No matter what, we are done with a terminator instruction
            // after inspecting it, and there is no reason we have to
            // try and compute its "value."
            return;
        }

        // For an "ordinary" instruction, we will first check what value
        // has been registered for it already.
        //
        LatticeVal oldVal = getLatticeVal(inst);

        // If we have previous decided that the instruction could take
        // on any value whatsoever, then any further update to our
        // guess can't expand things more, and so there is nothing to do.
        //
        if (oldVal.flavor == LatticeVal::Flavor::Any)
        {
            return;
        }

        // Otherwise, we compute a new guess at the value of
        // the instruction based on the lattice values of the
        // stuff it depends on.
        //
        LatticeVal newVal = interpretOverLattice(inst);

        // If nothing changed about our guess, then there is nothing
        // further to do, because users of this instruction have
        // already computed their guess based on its current value.
        //
        if (newVal == oldVal)
        {
            return;
        }

        // If the guess did change, then we want to register our
        // new guess as the lattice value for this instruction.
        //
        setLatticeVal(inst, newVal);

        // Next we iterate over all the users of this instruction
        // and add them to our work list so that we can update
        // their values based on the new information.
        //
        for (auto use = inst->firstUse; use; use = use->nextUse)
        {
            ssaWorkList.add(use->getUser());
        }
    }

    // Run the constant folding on global scope and specialized types only.
    bool applyOnGlobalScope(IRModule* module)
    {
        bool changed = applyOnScope(module->getModuleInst());
        for (auto child : module->getModuleInst()->getChildren())
        {
            switch (child->getOp())
            {
            case kIROp_StructType:
            case kIROp_ClassDataType:
            case kIROp_InterfaceType:
            case kIROp_WitnessTable:
                changed |= applyOnScope(child);
                break;
            }
        }
        return changed;
    }

    bool applyOnScope(IRInst* scopeInst)
    {
        builderStorage = IRBuilder(scopeInst);
        for (auto child : scopeInst->getChildren())
        {
            // Only consider evaluable opcodes.
            if (!isEvaluableOpCode(child->getOp()))
                continue;

            updateValueForInst(child);
        }
        while (ssaWorkList.getCount())
        {
            auto inst = ssaWorkList[0];
            ssaWorkList.fastRemoveAt(0);
            // Only consider evaluable opcodes and insts at global scope.
            if (!isEvaluableOpCode(inst->getOp()) || inst->getParent() != scopeInst)
                continue;
            updateValueForInst(inst);
        }

        // The lattice values have converged, so we report the pending diagnostics whose operands
        // are still constants, and the composite divisions with a zero element in their
        // converged constant divisors.
        scopeInstForDiagnostics = scopeInst;
        reportPendingFoldDiagnostics();
        reportCompositeDivideByZero();
        scopeInstForDiagnostics = nullptr;

        bool changed = false;
        // Replace the insts with their values.

        List<IRInst*> instsToProcess;
        for (auto child : scopeInst->getChildren())
        {
            if (!isEvaluableOpCode(child->getOp()))
                continue;
            instsToProcess.add(child);
        }

        for (auto child : instsToProcess)
        {
            auto latticeVal = getLatticeVal(child);
            if (latticeVal.flavor == LatticeVal::Flavor::Constant && latticeVal.value != child)
            {
                child->replaceUsesWith(latticeVal.value);
                child->removeAndDeallocate();
            }
        }

        // With the constants applied, the operands of the target-defined constexpr ops that this
        // pass reported are constants, so we can replace those ops with their target-defined
        // variants.
        changed |= replaceTargetDefinedConstexprInsts();

        return changed;
    }

    // The `apply()` function will run the full algorithm.
    //
    bool apply()
    {
        bool changed = false;
        // We start with the busy-work of setting up our IR builder.
        //
        builderStorage = IRBuilder(shared->module);

        // We expect the caller to have filtered out functions with
        // no bodies, so there should always be at least one basic block.
        //
        auto firstBlock = code->getFirstBlock();
        SLANG_ASSERT(firstBlock);

        // The entry block is always going to be executed when the
        // function gets called, so we will process it right away.
        //
        cfgWorkList.add(firstBlock);

        // The parameters of the first block are our function parameters,
        // and we want to operate on the assumption that they could have
        // any value possible, so we will record that in our dictionary.
        //
        for (auto pp : firstBlock->getParams())
        {
            setLatticeVal(pp, LatticeVal::getAny());
        }

        // Now we will iterate until both of our work lists go dry.
        //
        while (cfgWorkList.getCount() || ssaWorkList.getCount())
        {
            // Note: there is a design choice to be had here
            // around whether we do `if if` or `while while`
            // for these nested checks. The choice can affect
            // how long things take to converge.

            // We will start by processing any blocks that we
            // have determined are potentially reachable.
            //
            while (cfgWorkList.getCount())
            {
                // We pop one block off of the work list.
                //
                auto block = cfgWorkList[0];
                cfgWorkList.fastRemoveAt(0);

                // We only want to process blocks that haven't
                // already been marked as executed, so that we
                // don't do redundant work.
                //
                if (!isMarkedAsExecuted(block))
                {
                    // We should mark this new block as executed,
                    // so we can ignore it if it ever ends up on
                    // the work list again.
                    //
                    markAsExecuted(block);

                    // If the block is potentially executed, then
                    // that means the instructions in the block are too.
                    // We will walk through the block and update our
                    // guess at the value of each instruction, which
                    // may in turn add other blocks/instructions to
                    // the work lists.
                    //
                    for (auto inst : block->getDecorationsAndChildren())
                    {
                        updateValueForInst(inst);
                    }
                }
            }

            // Once we've cleared the work list of blocks, we
            // will start looking at individual instructions that
            // need to be updated.
            //
            while (ssaWorkList.getCount())
            {
                // We pop one instruction that needs an update.
                //
                auto inst = ssaWorkList[0];
                ssaWorkList.fastRemoveAt(0);

                // Before updating the instruction, we will check if
                // the parent block of the instructin is marked as
                // being executed. If it isn't, there is no reason
                // to update the value for the instruction, since
                // it might never be used anyway.
                //
                IRBlock* block = as<IRBlock>(inst->getParent());

                // It is possible that an instruction ended up on
                // our SSA work list because it is a user of an
                // instruction in a block of `code`, but it is not
                // itself an instruction a block of `code`.
                //
                // For example, if `code` is an `IRGeneric` that
                // yields a function, then `inst` might be an
                // instruction of that nested function, and not
                // an instruction of the generic itself.
                // Note that in such a case, the `inst` cannot
                // possible affect the values computed in the outer
                // generic, or the control-flow paths it might take,
                // so there is no reason to consider it.
                //
                // We guard against this case by only processing `inst`
                // if it is a child of a block in the current `code`.
                //
                if (!block || block->getParent() != code)
                    continue;

                if (isMarkedAsExecuted(block))
                {
                    // If the instruction is potentially executed, we update
                    // its lattice value based on our abstraction interpretation.
                    //
                    updateValueForInst(inst);
                }
            }
        }

        // Once the work lists are empty, our "guesses" at the value
        // of different instructions and the potentially-executed-ness
        // of blocks should have converged to a conservative steady state.
        //
        // We are now equiped to start using the information we've gathered
        // to modify the code.

        // The lattice values have converged, so we report the pending diagnostics whose operands
        // are still constants, and the composite divisions with a zero element in their
        // converged constant divisors.
        reportPendingFoldDiagnostics();
        reportCompositeDivideByZero();

        // First, we will walk through all the code and replace instructions
        // with constants where it is possible.
        //
        List<IRInst*> instsToRemove;
        for (auto block : code->getBlocks())
        {
            for (auto inst : block->getDecorationsAndChildren())
            {
                // We look for instructions that have a constnat value on
                // the lattice.
                //
                LatticeVal latticeVal = getLatticeVal(inst);
                if (latticeVal.flavor != LatticeVal::Flavor::Constant)
                    continue;

                // As a small sanity check, we won't go replacing an
                // instruction with itself (this shouldn't really come
                // up, since constants are supposed to be at the global
                // scope right now)
                //
                IRInst* constantVal = latticeVal.value;
                if (constantVal == inst)
                    continue;

                // We replace any uses of the instruction with its
                // constant expected value, and add it to a list of
                // instructions to be removed *iff* the instruction
                // is known to have no obersvable side effects.
                //
                inst->replaceUsesWith(constantVal);
                if (!inst->mightHaveSideEffects())
                {
                    // Don't delete phi parameters, they will be cleaned up in CFG simplification.
                    if (inst->getOp() != kIROp_Param)
                        instsToRemove.add(inst);
                }
            }
        }

        if (instsToRemove.getCount() != 0)
            changed = true;

        // Once we've replaced the uses of instructions that evaluate
        // to constants, we make a second pass to remove the instructions
        // themselves (or at least those without side effects).
        //
        for (auto inst : instsToRemove)
        {
            inst->removeAndDeallocate();
        }

        // As in `applyOnScope`, we replace the target-defined constexpr ops that this pass
        // reported once the constants have been applied.
        changed |= replaceTargetDefinedConstexprInsts();

        // Next we are going to walk through all of the terminator
        // instructions on blocks and look for ones that branch
        // based on a constant condition. These will be rewritten
        // to use direct branching instructions, which will of course
        // need to be emitted using a builder.
        //
        auto builder = getBuilder();
        for (auto block : code->getBlocks())
        {
            auto terminator = block->getTerminator();

            // We check if we have a `switch` instruction with a constant
            // integer as its condition.
            //
            if (auto switchInst = as<IRSwitch>(terminator))
            {
                if (auto constVal = as<IRIntLit>(switchInst->getCondition()))
                {
                    // We will select the one branch that gets taken, based
                    // on the constant condition value. The `default` label
                    // will of course be taken if no `case` label matches.
                    //
                    IRBlock* target = switchInst->getDefaultLabel();
                    UInt caseCount = switchInst->getCaseCount();
                    for (UInt cc = 0; cc < caseCount; ++cc)
                    {
                        auto caseVal = switchInst->getCaseValue(cc);
                        if (auto caseConst = as<IRIntLit>(caseVal))
                        {
                            if (caseConst->getValue() == constVal->getValue())
                            {
                                target = switchInst->getCaseLabel(cc);
                                break;
                            }
                        }
                    }

                    // Once we've found the target, we will emit a direct
                    // branch to it before the old terminator, and then remove
                    // the old terminator instruction.
                    //
                    builder->setInsertBefore(terminator);
                    builder->emitBranch(target);
                    terminator->removeAndDeallocate();
                    changed = true;
                }
            }
            else if (auto condBranchInst = as<IRConditionalBranch>(terminator))
            {
                if (auto constVal = as<IRBoolLit>(condBranchInst->getCondition()))
                {
                    // The case for a two-sided conditional branch is similar
                    // to the `switch` case, but simpler.

                    IRBlock* target = constVal->getValue() ? condBranchInst->getTrueBlock()
                                                           : condBranchInst->getFalseBlock();

                    builder->setInsertBefore(terminator);
                    builder->emitBranch(target);
                    terminator->removeAndDeallocate();
                    changed = true;
                }
            }
        }

        // At this point we've replaced some conditional branches
        // that would always go the same way (e.g., a `while(true)`),
        // which should render some of our blocks unreachable.
        // We will collect all those unreachable blocks into a list
        // of blocks to be removed, and then go about trying to
        // remove them.
        //
        List<IRBlock*> unreachableBlocks;
        for (auto block : code->getBlocks())
        {
            if (!isMarkedAsExecuted(block))
            {
                unreachableBlocks.add(block);
            }
        }
        //
        // It might seem like we could just do:
        //
        //      block->removeAndDeallocate();
        //
        // for each of the blocks in `unreachableBlocks`, but there
        // is a subtle point that has to be considered:
        //
        // We have a structured control-flow representation where
        // certain branching instructions name "join points" where
        // control flow logically re-converges. It is possible that
        // one of our unreachable blocks is still being used as
        // a join point.
        //
        // For example:
        //
        //      if(A)
        //          return B;
        //      else
        //          return C;
        //      D;
        //
        // In the above example, the block that computes `D` is
        // unreachable, but it is still the join point for the `if(A)`
        // branch.
        //
        // Rather than complicate the encoding of join points to
        // try to special-case an unreachable join point, we will
        // instead retain the join point as a block with only a single
        // `unreachable` instruction.
        //
        // To detect which blocks are unreachable and unreferenced,
        // we will check which blocks have any uses. Of course, it
        // might be that some of our unreachable blocks still reference
        // one another (e.g., an unreachable loop) so we will start
        // by removing the instructions from the bodies of our unreachable
        // blocks to eliminate any cross-references between them.
        //
        for (auto block : unreachableBlocks)
        {
            // TODO: In principle we could produce a diagnostic here
            // if any of these unreachable blocks appears to have
            // "non-trivial" code in it (that is, any code explicitly
            // written by the user, and not just code synthesized by
            // the compiler to satisfy language rules). Making that
            // determination could be tricky, so for now we will
            // err on the side of allowing unreachable code without
            // a warning.
            //
            block->removeAndDeallocateAllDecorationsAndChildren();
        }
        //
        // At this point every one of our unreachable blocks is empty,
        // and there should be no branches from reachable blocks
        // to unreachable ones.
        //
        // We will iterate over our unreachable blocks, and process
        // them differently based on whether they have any remaining uses.
        //
        for (auto block : unreachableBlocks)
        {
            // At this point there had better be no edges branching to
            // our block. We determined it was unreachable, so there had
            // better not be branches from reachable blocks to this one,
            // and all the unreachable blocks had their instructions
            // removed, so there should be no branches to it from other
            // unreachable blocks (or itself).
            //
            SLANG_ASSERT(block->getPredecessors().isEmpty());

            // If the block is completely unreferenced, we can safely
            // remove and deallocate it now.
            //
            if (!block->hasUses())
            {
                block->removeAndDeallocate();
            }
            else
            {
                // Otherwise, the block has at least one use (but
                // no predecessors), which should indicate that it
                // is an unreachable join point.
                //
                // We will keep the block around, but its entire
                // body will consist of a single `unreachable`
                // instruction.
                //
                builder->setInsertInto(block);
                builder->emitUnreachable();
            }
        }
        return changed;
    }
};

static bool applySparseConditionalConstantPropagationRec(
    const SCCPContext& globalContext,
    IRInst* inst)
{
    bool changed = false;
    if (auto code = as<IRGlobalValueWithCode>(inst))
    {
        if (code->getFirstBlock())
        {
            SCCPContext context;
            context.shared = globalContext.shared;
            context.code = code;
            context.mapInstToLatticeVal = globalContext.mapInstToLatticeVal;
            changed |= context.apply();
        }
    }

    for (auto childInst : inst->getDecorationsAndChildren())
    {
        switch (childInst->getOp())
        {
        case kIROp_Func:
        case kIROp_Block:
        case kIROp_Generic:
            break;
        default:
            // Skip other op codes.
            continue;
        }
        changed |= applySparseConditionalConstantPropagationRec(globalContext, childInst);
    }
    return changed;
}

bool applySparseConditionalConstantPropagation(
    IRModule* module,
    TargetProgram* targetProgram,
    DiagnosticSink* sink)
{
    if (sink && sink->getErrorCount())
        return false;

    SharedSCCPContext shared;
    shared.module = module;
    shared.targetProgram = targetProgram;
    shared.sink = sink;

    // First we fold constants at global scope.
    SCCPContext globalContext;
    globalContext.shared = &shared;
    globalContext.code = nullptr;
    bool changed = globalContext.applyOnGlobalScope(module);

    // Now run recursive SCCP passes on each child code block.
    changed |= applySparseConditionalConstantPropagationRec(globalContext, module->getModuleInst());

    return changed;
}

bool applySparseConditionalConstantPropagationForGlobalScope(
    IRModule* module,
    TargetProgram* targetProgram,
    DiagnosticSink* sink)
{
    if (sink && sink->getErrorCount())
        return false;

    SharedSCCPContext shared;
    shared.module = module;
    shared.targetProgram = targetProgram;
    shared.sink = sink;
    SCCPContext globalContext;
    globalContext.shared = &shared;
    globalContext.code = nullptr;
    bool changed = globalContext.applyOnGlobalScope(module);
    return changed;
}

bool applySparseConditionalConstantPropagation(
    IRInst* func,
    TargetProgram* targetProgram,
    DiagnosticSink* sink,
    TranslationContext* translationContext)
{
    if (sink && sink->getErrorCount())
        return false;

    SharedSCCPContext shared;
    shared.module = func->getModule();
    shared.targetProgram = targetProgram;
    shared.sink = sink;
    shared.translationContext = translationContext;

    SCCPContext globalContext;
    globalContext.shared = &shared;
    globalContext.code = nullptr;

    // Run recursive SCCP passes on each child code block.
    return applySparseConditionalConstantPropagationRec(globalContext, func);
}

IRInst* tryConstantFoldInst(IRModule* module, TargetProgram* targetProgram, IRInst* inst)
{
    SharedSCCPContext shared;
    shared.module = module;
    shared.targetProgram = targetProgram;
    SCCPContext instContext;
    instContext.shared = &shared;
    instContext.code = nullptr;
    instContext.builderStorage = IRBuilder(module);
    auto foldResult = instContext.interpretOverLattice(inst);
    if (!foldResult.value)
    {
        return inst;
    }
    inst->replaceUsesWith(foldResult.value);
    return foldResult.value;
}

bool isEvaluableOpCode(IROp op)
{
    switch (op)
    {
    case kIROp_IntLit:
    case kIROp_BoolLit:
    case kIROp_FloatLit:
    case kIROp_StringLit:
    case kIROp_Add:
    case kIROp_Sub:
    case kIROp_Mul:
    case kIROp_Div:
    case kIROp_Neg:
    case kIROp_Not:
    case kIROp_Eql:
    case kIROp_Neq:
    case kIROp_Leq:
    case kIROp_Geq:
    case kIROp_Less:
    case kIROp_And:
    case kIROp_Or:
    case kIROp_IRem:
    case kIROp_FRem:
    case kIROp_Greater:
    case kIROp_Lsh:
    case kIROp_Rsh:
    case kIROp_BitAnd:
    case kIROp_BitOr:
    case kIROp_BitXor:
    case kIROp_BitNot:
    case kIROp_BitCast:
    case kIROp_CastIntToFloat:
    case kIROp_CastFloatToInt:
    case kIROp_IntCast:
    case kIROp_FloatCast:
    case kIROp_Select:
    case kIROp_ConstexprAdd:
    case kIROp_ConstexprSub:
    case kIROp_ConstexprMul:
    case kIROp_ConstexprDiv:
    case kIROp_ConstexprNeg:
    case kIROp_ConstexprIntCast:
    case kIROp_ConstexprCastIntToFloat:
    case kIROp_ConstexprCastFloatToInt:
    case kIROp_ConstexprFloatCast:
    case kIROp_ConstexprCastIntToEnum:
    case kIROp_ConstexprCastEnumToInt:
    case kIROp_ConstexprEnumCast:
        return true;
    default:
        return false;
    }
}

} // namespace Slang
