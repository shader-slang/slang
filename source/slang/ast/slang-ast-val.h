// slang-ast-val.h
#pragma once

#include "core/slang-math-int-ops.h"
#include "slang-ast-base.h"
#include "slang-ast-decl.h"

//
#include "ast/slang-ast-val.h.fiddle"

FIDDLE()
namespace Slang
{

// Syntax class definitions for compile-time values.

FIDDLE()
class DirectDeclRef : public DeclRefBase
{
    FIDDLE(...)
public:
    DirectDeclRef(Decl* decl) { setOperands(decl); }

    DeclRefBase* _substituteImplOverride(
        ASTBuilder* astBuilder,
        SubstitutionSet subst,
        int* ioDiff);
    void _toTextOverride(StringBuilder& out);
    Val* _resolveImplOverride();
    DeclRefBase* _getBaseOverride();
};

// Represent an static member of a base decl.
// Note that we automatically fold the DeclRef if the path is known to be static.
// For example, MemberDeclRef(DirectDeclRef(A), B) ==> DirectDeclRef(B),
// and MemberDeclRef(MemberDeclRef(A, B), C) ==> MemberDeclRef(A, C).
//
FIDDLE()
class MemberDeclRef : public DeclRefBase
{
    FIDDLE(...)
public:
    DeclRefBase* getParentOperand() { return as<DeclRefBase>(getOperand(1)); }

    MemberDeclRef(Decl* decl, DeclRefBase* parent) { setOperands(decl, parent); }

    DeclRefBase* _substituteImplOverride(
        ASTBuilder* astBuilder,
        SubstitutionSet subst,
        int* ioDiff);

    void _toTextOverride(StringBuilder& out);

    Val* _resolveImplOverride();

    DeclRefBase* _getBaseOverride();
};


// Represent a lookup of witness of SuperType::`m_decl` from `lookupSource` type that we know
// conforms to SuperType.
FIDDLE()
class LookupDeclRef : public DeclRefBase
{
    FIDDLE(...)
public:
    // m_decl represents the decl in SuperType that we want to lookup.

    // The source type that we are looking up from.
    Type* getLookupSource() { return as<Type>(getOperand(1)); }

    // Witness that `lookupSource`:SuperType.
    SubtypeWitness* getWitness() { return as<SubtypeWitness>(getOperand(2)); }

    LookupDeclRef(Decl* declToLookup, Type* lookupSource, SubtypeWitness* witness)
    {
        setOperands(declToLookup, lookupSource, witness);
    }

    Decl* getSupDecl();

    DeclRefBase* _substituteImplOverride(
        ASTBuilder* astBuilder,
        SubstitutionSet subst,
        int* ioDiff);

    void _toTextOverride(StringBuilder& out);

    Val* _resolveImplOverride();

    DeclRefBase* _getBaseOverride();

private:
    Val* tryResolve(SubtypeWitness* newWitness, Type* newLookupSource);
};

// Represents a specialization of a generic decl.
FIDDLE()
class GenericAppDeclRef : public DeclRefBase
{
    FIDDLE(...)
public:
    DeclRefBase* getGenericDeclRef() { return as<DeclRefBase>(getOperand(1)); }
    Index getArgCount() { return getOperandCount() - 2; }
    Val* getArg(Index index) { return getOperand(index + 2); }

    GenericAppDeclRef(Decl* innerDecl, DeclRefBase* genericDeclRef, OperandView<Val> args)
    {
        m_operands.add(ValNodeOperand(innerDecl));
        m_operands.add(ValNodeOperand(genericDeclRef));
        for (auto arg : args)
        {
            m_operands.add(ValNodeOperand(arg));
        }
    }

    GenericAppDeclRef(Decl* innerDecl, DeclRefBase* genericDeclRef, ConstArrayView<Val*> args)
    {
        m_operands.add(ValNodeOperand(innerDecl));
        m_operands.add(ValNodeOperand(genericDeclRef));
        for (auto arg : args)
        {
            m_operands.add(ValNodeOperand(arg));
        }
    }

    GenericDecl* getGenericDecl();

    OperandView<Val> getArgs() { return OperandView<Val>(this, 2, getArgCount()); }

    DeclRefBase* _substituteImplOverride(
        ASTBuilder* astBuilder,
        SubstitutionSet subst,
        int* ioDiff);

    void _toTextOverride(StringBuilder& out);

    Val* _resolveImplOverride();

    DeclRefBase* _getBaseOverride();
};

// A compile-time integer (may not have a specific concrete value)
FIDDLE(abstract)
class IntVal : public Val
{
    FIDDLE(...)
    Type* getType() { return as<Type>(getOperand(0)); }

    Val* _resolveImplOverride() { return this; }

    bool isLinkTimeVal();
    bool _isLinkTimeValOverride() { return false; }
    Val* linkTimeResolve(Dictionary<String, IntVal*>& mapMangledNameToVal);
    Val* _linkTimeResolveOverride(Dictionary<String, IntVal*>&) { return this; }
};

// Trivial case of a value that is just a constant integer
FIDDLE()
class ConstantIntVal : public IntVal
{
    FIDDLE(...)
    IntegerLiteralValue getValue() { return getIntConstOperand(1); }

    // Overrides should be public so base classes can access
    void _toTextOverride(StringBuilder& out);

    ConstantIntVal(Type* inType, IntegerLiteralValue inValue) { setOperands(inType, inValue); }
    bool _isLinkTimeValOverride() { return false; }
};

// The logical "value" of a reference to a generic value parameter
FIDDLE()
class DeclRefIntVal : public IntVal
{
    FIDDLE(...)
    DeclRef<VarDeclBase> getDeclRef() { return as<DeclRefBase>(getOperand(1)); }

    // Overrides should be public so base classes can access
    void _toTextOverride(StringBuilder& out);
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);

    DeclRefIntVal(Type* inType, DeclRef<VarDeclBase> inDeclRef) { setOperands(inType, inDeclRef); }

    bool _isLinkTimeValOverride();
    Val* _linkTimeResolveOverride(Dictionary<String, IntVal*>& map);
};

FIDDLE()
class TypeCastIntVal : public IntVal
{
    FIDDLE(...)
    void _toTextOverride(StringBuilder& out);
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
    Val* _resolveImplOverride();

    Val* getBase() { return getOperand(1); }
    TypeCastIntVal(Type* inType, Val* inBase) { setOperands(inType, inBase); }

    static Val* tryFoldImpl(
        ASTBuilder* astBuilder,
        Type* resultType,
        Val* base,
        DiagnosticSink* sink);

    // Return the constant of type `resultType` that converting the floating-point value `value`
    // to `resultType` produces, truncating toward zero, or null when the conversion cannot be
    // folded. `resultType` must be an integer, `bool` or enum type. The conversion is not
    // folded when its result is target-defined: when the truncated value does not fit in
    // `resultType`, or `value` is NaN or infinite. For example, converting 300.0 to `int8_t`
    // is not folded, because C, C++ and SPIR-V leave the result undefined and GPUs commonly
    // saturate it to 127. A non-null `sink` then receives a target-defined value warning at
    // `loc`.
    static IntVal* tryFoldFromFloat(
        ASTBuilder* astBuilder,
        Type* resultType,
        double value,
        DiagnosticSink* sink,
        SourceLoc loc);

    bool _isLinkTimeValOverride()
    {
        if (auto intBase = as<IntVal>(getBase()))
            return intBase->isLinkTimeVal();
        return false;
    }

    Val* _linkTimeResolveOverride(Dictionary<String, IntVal*>& map);
};

// Return the index of the operand that alone gives the result of the short-circuiting
// operation `op` once its first operand is the constant `firstArg`, or -1 when the result
// depends on the remaining operands. For example, `true ? a : b` gives the value of operand 1
// (`a`), and `false && b` gives the truth value of operand 0 (`false`).
//
// Folding stops at the operand selected here because the language does not evaluate the other
// operands either. Folding them could report a diagnostic, or fail and leave the whole
// expression unfolded, for an operand that cannot affect the result, as in
// `true ? 3 : (1 << 32)`.
//
// A `?:` with a scalar condition always short-circuits. `&&` and `||` short-circuit unless
// `-disable-short-circuit` is given, which `logicalOpsShortCircuit` reflects. With that option,
// both operands are evaluated, so an operand that is not constant keeps the expression from
// being constant even when the first operand decides its value.
Index getShortCircuitResultArgIndex(
    BuiltinOperationKind op,
    ConstantIntVal* firstArg,
    bool logicalOpsShortCircuit);

// Return the `MathIntType` in which integer folding represents the values of `type`: the type
// itself for a builtin integer or `bool` type, or the tag type of an enum type. For example, the
// cases of `enum Flags : uint8_t` fold as `MathIntType::UInt8Type` values. Return
// `MathIntType::NullType`, whose width is 0, for any other type, such as `float` or a struct
// type, because integer folding does not represent its values.
MathIntType getIntegerFoldingMathIntType(ASTBuilder* astBuilder, Type* type);

// `BuiltinOperationKind` and its helpers (`getBuiltinOperationOpText` /
// `getBuiltinOperationKindFromString`) are declared in slang-ast-support-types.h, since they are
// shared with the AST-level `BuiltinOperatorExpr` node.

// A compile-time integer that is the result of a builtin operator applied to operands that
// are not all concrete yet (e.g. `N / 2` for a generic value parameter `N`). It identifies the
// operator by a `BuiltinOperationKind` enum rather than a resolved operator `DeclRef`, so it is
// the single `IntVal` representation for a builtin operator whether the expression was rewritten
// by the fast path (`BuiltinOperatorExpr`) or reached as a resolved operator call (`?:`, `&&`,
// `||`, or operators on enum/generic operands). It re-evaluates on substitution and folds once
// its operands become concrete.
FIDDLE()
class BuiltinOperationIntVal : public IntVal
{
    FIDDLE(...)
    BuiltinOperationKind getOp() { return (BuiltinOperationKind)getIntConstOperand(1); }
    OperandView<IntVal> getArgs() { return OperandView<IntVal>(this, 2, getOperandCount() - 2); }
    Index getArgCount() { return getOperandCount() - 2; }

    void _toTextOverride(StringBuilder& out);
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
    Val* _resolveImplOverride();

    BuiltinOperationIntVal(Type* inType, BuiltinOperationKind inOp, ArrayView<IntVal*> inArgs)
    {
        // `+`/`-`/`*`/unary-`-` are always represented as `PolynomialIntVal` (so value
        // unification can canonicalize them), and an all-constant fold of any operator produces
        // a `ConstantIntVal`; a `BuiltinOperationIntVal` is therefore never formed for these
        // opcodes. Keeping this invariant means there is a single `IntVal` representation per
        // builtin operator.
        SLANG_ASSERT(
            inOp != BuiltinOperationKind::Add && inOp != BuiltinOperationKind::Sub &&
            inOp != BuiltinOperationKind::Mul && inOp != BuiltinOperationKind::Neg);
        setOperands(inType, (IntegerLiteralValue)inOp);
        for (auto arg : inArgs)
            m_operands.add(ValNodeOperand(arg));
    }

    // Return the constant result of applying `op` to `newArgs`, or null when the operation
    // cannot be folded. `resultType` and the type of each constant argument must be an integer,
    // `bool` or enum type; a builtin type such as `float` is out of contract and fails a release
    // assertion. Folding fails when an argument is still symbolic, when a type is not a builtin
    // scalar or enum type, or when the result is undefined or target-defined. A non-null `sink`
    // receives the diagnostic for an undefined or target-defined result, but the return value is
    // null either way.
    //
    // `loc` is the source location of the operator expression being folded; it is used only to
    // locate the fold diagnostics (divide by zero and target-defined value). The sink-less
    // substitute/resolve callers leave it defaulted (they never diagnose).
    //
    // If `sink` is non-NULL, `foldFailureDiagnosed` must also be non-NULL. When:
    // - `*foldFailureDiagnosed` is `false`, a fold failure is diagnosed and `*foldFailureDiagnosed`
    //   is set to true to avoid duplicate diagnostics of the same issue later.
    // - `*foldFailureDiagnosed` is `true`, a fold failure will not be diagnosed by this function.
    static IntVal* tryFoldImpl(
        ASTBuilder* astBuilder,
        Type* resultType,
        BuiltinOperationKind op,
        List<IntVal*>& newArgs,
        DiagnosticSink* sink,
        bool* foldFailureDiagnosed,
        SourceLoc loc = SourceLoc());

    // Return true if every argument is a constant and the result of the operation is
    // target-defined, so that the operation cannot be folded. For example, `1 << 40` on `int`
    // and `INT_MIN / -1` have target-defined results. AST-to-IR lowering emits such an operation
    // as a target-defined constexpr op. The front end reports the failed fold when it folds with a
    // diagnostic sink, but not when it substitutes generic arguments, which folds without one.
    bool hasTargetDefinedValue();

    bool _isLinkTimeValOverride()
    {
        for (auto arg : getArgs())
        {
            if (arg->isLinkTimeVal())
                return true;
        }
        return false;
    }

    Val* _linkTimeResolveOverride(Dictionary<String, IntVal*>& map);
};

FIDDLE(abstract)
class SizeOfLikeIntVal : public IntVal
{
    FIDDLE(...)
    SizeOfLikeIntVal(Type* inType, Val* valArg) { setOperands(inType, valArg); }

    Val* getValArg() { return getOperand(1); }

    bool _isLinkTimeValOverride() { return false; }
};

FIDDLE()
class SizeOfIntVal : public SizeOfLikeIntVal
{
    FIDDLE(...)
    SizeOfIntVal(Type* inType, Type* typeArg)
        : SizeOfLikeIntVal(inType, typeArg)
    {
    }

    void _toTextOverride(StringBuilder& out);
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
    Val* _resolveImplOverride();

    static Val* tryFoldOrNull(ASTBuilder* astBuilder, Type* intType, Type* newType);
    static Val* tryFold(ASTBuilder* astBuilder, Type* intType, Type* newType);
};

FIDDLE()
class AlignOfIntVal : public SizeOfLikeIntVal
{
    FIDDLE(...)
    AlignOfIntVal(Type* inType, Type* typeArg)
        : SizeOfLikeIntVal(inType, typeArg)
    {
    }

    void _toTextOverride(StringBuilder& out);
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
    Val* _resolveImplOverride();

    static Val* tryFoldOrNull(ASTBuilder* astBuilder, Type* intType, Type* newType);
    static Val* tryFold(ASTBuilder* astBuilder, Type* intType, Type* newType);
};

FIDDLE()
class CountOfIntVal : public SizeOfLikeIntVal
{
    FIDDLE(...)
    CountOfIntVal(Type* inType, Val* valArg)
        : SizeOfLikeIntVal(inType, valArg)
    {
    }

    void _toTextOverride(StringBuilder& out);
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
    Val* _resolveImplOverride();

    static Val* tryFoldOrNull(ASTBuilder* astBuilder, Type* intType, Val* newVal);
    static Val* tryFold(ASTBuilder* astBuilder, Type* intType, Val* newVal);
};

FIDDLE()
class IndexOfTypeInPackIntVal : public IntVal
{
    FIDDLE(...)
    IndexOfTypeInPackIntVal(Type* intType, Type* elementType, Type* packType)
    {
        setOperands(intType, elementType, packType);
    }
    Type* getElementType() const { return as<Type>(getOperand(1)); }
    Type* getPackType() const { return as<Type>(getOperand(2)); }

    enum class LookupResult
    {
        Unknown,
        Found,
        Missing,
        Ambiguous,
    };

    /// Finds the unique match once substitution has made every type comparison decidable.
    static LookupResult findIndex(Type* elementType, Type* packType, Index& outIndex);
    static IntVal* tryFold(
        ASTBuilder* astBuilder,
        Type* intType,
        Type* elementType,
        Type* packType);
    void _toTextOverride(StringBuilder& out);
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
    Val* _resolveImplOverride();
};

FIDDLE()
class FirstIntVal : public IntVal
{
    FIDDLE(...)
    FirstIntVal(Type* inType, Val* basePack) { setOperands(inType, basePack); }
    Val* getBasePack() const { return getOperand(1); }
    void _toTextOverride(StringBuilder& out);
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
    Val* _resolveImplOverride();
};

FIDDLE()
class LastIntVal : public IntVal
{
    FIDDLE(...)
    LastIntVal(Type* inType, Val* basePack) { setOperands(inType, basePack); }
    Val* getBasePack() const { return getOperand(1); }
    void _toTextOverride(StringBuilder& out);
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
    Val* _resolveImplOverride();
};

// A concrete pack of integer values, analogous to ConcreteTypePack for types.
FIDDLE()
class ConcreteIntValPack : public IntVal
{
    FIDDLE(...)
    ConcreteIntValPack(Type* inType, ArrayView<IntVal*> vals)
    {
        m_operands.add(ValNodeOperand(inType));
        for (auto v : vals)
            m_operands.add(ValNodeOperand(v));
    }
    Index getCount() { return getOperandCount() - 1; }
    IntVal* getElement(Index i) { return as<IntVal>(getOperand(i + 1)); }
    void _toTextOverride(StringBuilder& out);
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
    Val* _resolveImplOverride();
};

FIDDLE()
class TrimFirstIntValPack : public IntVal
{
    FIDDLE(...)
    TrimFirstIntValPack(Type* inType, Val* basePack) { setOperands(inType, basePack); }
    Val* getBasePack() const { return getOperand(1); }
    void _toTextOverride(StringBuilder& out);
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
    Val* _resolveImplOverride();
};

FIDDLE()
class TrimLastIntValPack : public IntVal
{
    FIDDLE(...)
    TrimLastIntValPack(Type* inType, Val* basePack) { setOperands(inType, basePack); }
    Val* getBasePack() const { return getOperand(1); }
    void _toTextOverride(StringBuilder& out);
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
    Val* _resolveImplOverride();
};

FIDDLE(abstract)
class ShapeTransformIntValPack : public IntVal
{
    FIDDLE(...)
};

FIDDLE()
class ShapeConcatIntValPack : public ShapeTransformIntValPack
{
    FIDDLE(...)
    ShapeConcatIntValPack(Type* inType, Val* leftPack, Val* rightPack, IntVal* axis)
    {
        setOperands(inType, leftPack, rightPack, axis);
    }
    Val* getLeftPack() const { return getOperand(1); }
    Val* getRightPack() const { return getOperand(2); }
    IntVal* getAxis() const { return as<IntVal>(getOperand(3)); }
    void _toTextOverride(StringBuilder& out);
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
    Val* _resolveImplOverride();
};

FIDDLE()
class ShapePermuteIntValPack : public ShapeTransformIntValPack
{
    FIDDLE(...)
    ShapePermuteIntValPack(Type* inType, Val* valuePack, Val* orderPack)
    {
        setOperands(inType, valuePack, orderPack);
    }
    Val* getValuePack() const { return getOperand(1); }
    Val* getOrderPack() const { return getOperand(2); }
    void _toTextOverride(StringBuilder& out);
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
    Val* _resolveImplOverride();
};

FIDDLE()
class ShapeSwapIntValPack : public ShapeTransformIntValPack
{
    FIDDLE(...)
    ShapeSwapIntValPack(Type* inType, Val* valuePack, IntVal* dim0, IntVal* dim1)
    {
        setOperands(inType, valuePack, dim0, dim1);
    }
    Val* getValuePack() const { return getOperand(1); }
    IntVal* getDim0() const { return as<IntVal>(getOperand(2)); }
    IntVal* getDim1() const { return as<IntVal>(getOperand(3)); }
    void _toTextOverride(StringBuilder& out);
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
    Val* _resolveImplOverride();
};

FIDDLE()
class ShapeReduceIntValPack : public ShapeTransformIntValPack
{
    FIDDLE(...)
    ShapeReduceIntValPack(Type* inType, Val* valuePack, IntVal* axis)
    {
        setOperands(inType, valuePack, axis);
    }
    Val* getValuePack() const { return getOperand(1); }
    IntVal* getAxis() const { return as<IntVal>(getOperand(2)); }
    void _toTextOverride(StringBuilder& out);
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
    Val* _resolveImplOverride();
};

// Analogous to ExpandType: represents an unexpanded value pattern over captured value packs.
FIDDLE()
class ExpandIntValPack : public IntVal
{
    FIDDLE(...)
    ExpandIntValPack(Type* inType, Val* patternVal, ArrayView<Val*> capturedPacks)
    {
        m_operands.add(ValNodeOperand(inType));
        m_operands.add(ValNodeOperand(patternVal));
        for (auto p : capturedPacks)
            m_operands.add(ValNodeOperand(p));
    }
    Val* getPatternVal() const { return getOperand(1); }
    Index getCapturedPackCount() { return getOperandCount() - 2; }
    Val* getCapturedPack(Index i) { return getOperand(i + 2); }
    void _toTextOverride(StringBuilder& out);
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
    Val* _resolveImplOverride();
};

// Analogous to EachType: indexes into a value pack during substitution using packExpansionIndex.
FIDDLE()
class EachIntVal : public IntVal
{
    FIDDLE(...)
    EachIntVal(Type* inType, Val* basePack) { setOperands(inType, basePack); }
    Val* getBasePack() const { return getOperand(1); }
    void _toTextOverride(StringBuilder& out);
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
};

FIDDLE()
class WitnessLookupIntVal : public IntVal
{
    FIDDLE(...)
    void _toTextOverride(StringBuilder& out);
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
    Val* _resolveImplOverride();

    SubtypeWitness* getWitness() { return as<SubtypeWitness>(getOperand(1)); }
    Decl* getKey() { return as<Decl>(getDeclOperand(2)); }

    WitnessLookupIntVal(Type* inType, SubtypeWitness* witness, Decl* key)
    {
        setOperands(inType, witness, key);
    }

    static Val* tryFoldOrNull(ASTBuilder* astBuilder, SubtypeWitness* witness, Decl* key);

    static Val* tryFold(ASTBuilder* astBuilder, SubtypeWitness* witness, Decl* key, Type* type);

    bool _isLinkTimeValOverride() { return false; }
};

// polynomial expression "2*a*b^3 + 1" will be represented as:
// { constantTerm:1, terms: [ { constFactor:2, paramFactors:[{"a", 1}, {"b", 3}] } ] }
FIDDLE()
class PolynomialIntValFactor : public Val
{
    FIDDLE(...)
public:
    IntVal* getParam() const { return as<IntVal>(getOperand(0)); }
    IntegerLiteralValue getPower() const { return getIntConstOperand(1); }

    PolynomialIntValFactor(IntVal* inParam, IntegerLiteralValue inPower)
    {
        setOperands(inParam, inPower);
    }

    Val* _resolveImplOverride();

    // for sorting only.
    bool operator<(const PolynomialIntValFactor& other) const
    {
        if (auto thisGenParam = as<DeclRefIntVal>(getParam()))
        {
            if (auto thatGenParam = as<DeclRefIntVal>(other.getParam()))
            {
                if (thisGenParam->equals(thatGenParam))
                    return getPower() < other.getPower();
                else
                    return thisGenParam->getDeclRef().getDecl() <
                           thatGenParam->getDeclRef().getDecl();
            }
            else
            {
                return true;
            }
        }
        else
        {
            if (const auto thatGenParam = as<DeclRefIntVal>(other.getParam()); thatGenParam)
            {
                return false;
            }
            return getParam() == other.getParam() ? getPower() < other.getPower()
                                                  : getParam() < other.getParam();
        }
    }
    // for sorting only.
    bool operator==(const PolynomialIntValFactor& other) const
    {
        if (auto thisGenParam = as<DeclRefIntVal>(getParam()))
        {
            if (auto thatGenParam = as<DeclRefIntVal>(other.getParam()))
            {
                if (thisGenParam->equals(thatGenParam) && getPower() == other.getPower())
                    return true;
            }
            return false;
        }
        return getPower() == other.getPower() && getParam() == other.getParam();
    }
    bool equals(const PolynomialIntValFactor& other) const
    {
        return getPower() == other.getPower() && getParam()->equals(other.getParam());
    }
};

FIDDLE()
class PolynomialIntValTerm : public Val
{
    FIDDLE(...)
public:
    IntegerLiteralValue getConstFactor() const { return getIntConstOperand(0); }
    OperandView<PolynomialIntValFactor> getParamFactors() const
    {
        return OperandView<PolynomialIntValFactor>(this, 1, getOperandCount() - 1);
    }

    Val* _resolveImplOverride();

    PolynomialIntValTerm(
        IntegerLiteralValue inConstFactor,
        ArrayView<PolynomialIntValFactor*> inParamFactors)
    {
        setOperands(inConstFactor);
        addOperands(inParamFactors);
    }

    PolynomialIntValTerm(
        IntegerLiteralValue inConstFactor,
        OperandView<PolynomialIntValFactor> inParamFactors)
    {
        setOperands(inConstFactor);
        addOperands(inParamFactors);
    }

    bool canCombineWith(const PolynomialIntValTerm& other) const
    {
        auto paramFactors = getParamFactors();
        if (paramFactors.getCount() != other.getParamFactors().getCount())
            return false;
        for (Index i = 0; i < getParamFactors().getCount(); i++)
        {
            if (!paramFactors[i]->equals(*other.getParamFactors()[i]))
                return false;
        }
        return true;
    }
    bool operator<(const PolynomialIntValTerm& other) const
    {
        auto constFactor = getConstFactor();
        auto paramFactors = getParamFactors();

        if (constFactor < other.getConstFactor())
            return true;
        else if (constFactor == other.getConstFactor())
        {
            auto otherParamFactors = other.getParamFactors();
            for (Index i = 0; i < paramFactors.getCount(); i++)
            {
                if (i >= otherParamFactors.getCount())
                    return false;
                if (*(paramFactors[i]) < *(otherParamFactors[i]))
                    return true;
                if (*(paramFactors[i]) == *(otherParamFactors[i]))
                {
                }
                else
                {
                    return false;
                }
            }
        }
        return false;
    }

    bool isLinkTimeVal()
    {
        for (auto factor : getParamFactors())
        {
            if (factor->getParam()->isLinkTimeVal())
                return true;
        }
        return false;
    }
};

FIDDLE()
class PolynomialIntVal : public IntVal
{
    FIDDLE(...)
public:
    IntegerLiteralValue getConstantTerm() { return getIntConstOperand(1); };
    OperandView<PolynomialIntValTerm> getTerms()
    {
        return OperandView<PolynomialIntValTerm>(this, 2, getOperandCount() - 2);
    };

    bool isConstant() { return getOperandCount() == 1; }

    // Overrides should be public so base classes can access
    void _toTextOverride(StringBuilder& out);
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
    Val* _resolveImplOverride();

    static IntVal* neg(ASTBuilder* astBuilder, IntVal* base);
    static IntVal* add(ASTBuilder* astBuilder, IntVal* op0, IntVal* op1);
    static IntVal* sub(ASTBuilder* astBuilder, IntVal* op0, IntVal* op1);
    static IntVal* mul(ASTBuilder* astBuilder, IntVal* op0, IntVal* op1);
    PolynomialIntVal(
        Type* inType,
        IntegerLiteralValue inConstantTerm,
        ArrayView<PolynomialIntValTerm*> inTerms)
    {
        setOperands(inType, inConstantTerm);
        addOperands(inTerms);
    }

    bool _isLinkTimeValOverride()
    {
        for (auto factor : getTerms())
        {
            if (factor->isLinkTimeVal())
                return true;
        }
        return false;
    }
};

/// An unknown integer value indicating an erroneous sub-expression
FIDDLE()
class ErrorIntVal : public IntVal
{
    FIDDLE(...)
    ErrorIntVal(Type* inType) { setOperands(inType); }

    // TODO: We should probably eventually just have an `ErrorVal` here
    // and have all `Val`s that represent ordinary values hold their
    // `Type` so that we can have an `ErrorVal` of any type.

    // Overrides should be public so base classes can access
    void _toTextOverride(StringBuilder& out);
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
    Val* _resolveImplOverride() { return this; }
    bool _isLinkTimeValOverride() { return false; }
};

// A witness to the fact that some proposition is true, encoded
// at the level of the type system.
//
// Given a generic like:
//
//     void example<L>(L light)
//          where L : ILight
//     { ... }
//
// a call to `example()` needs two things for us to be sure
// it is valid:
//
// 1. We need a type `X` to use as the argument for the
//    parameter `L`. We might supply this explicitly, or
//    via inference.
//
// 2. We need a *proof* that whatever `X` we chose conforms
//    to the `ILight` interface.
//
// The easiest way to make such a proof is by construction,
// and a `Witness` represents such a constructive proof.
// Conceptually a proposition like `X : ILight` can be
// seen as a type, and witness prooving that proposition
// is a value of that type.
//
// We construct and store witnesses explicitly during
// semantic checking because they can help us with
// generating downstream code. By following the structure
// of a witness (the structure of a proof) we can, e.g.,
// navigate from the knowledge that `X : ILight` to
// the concrete declarations that provide the implementation
// of `ILight` for `X`.
//
FIDDLE(abstract)
class Witness : public Val
{
    FIDDLE(...)
};

// A witness that one type is a subtype of another
// (where by "subtype" we include both inheritance
// relationships and type-conforms-to-interface relationships)
//
// TODO: we may need to tease those apart.
FIDDLE(abstract)
class SubtypeWitness : public Witness
{
    FIDDLE(...)
    Val* _resolveImplOverride();

    Type* getSub() { return as<Type>(getOperand(0)); }
    Type* getSup() { return as<Type>(getOperand(1)); }

    ConversionCost _getOverloadResolutionCostOverride();
    ConversionCost getOverloadResolutionCost();
};

FIDDLE()
class TypePackSubtypeWitness : public SubtypeWitness
{
    FIDDLE(...)
    Type* getSub() { return as<Type>(getOperand(0)); }
    Type* getSup() { return as<Type>(getOperand(1)); }

    Index getCount() { return getOperandCount() - 2; }
    SubtypeWitness* getWitness(Index index) { return as<SubtypeWitness>(getOperand(index + 2)); }

    TypePackSubtypeWitness(Type* sub, Type* sup, ArrayView<SubtypeWitness*> witnesses)
    {
        setOperands(sub);
        addOperands(sup);
        for (auto w : witnesses)
            addOperands(ValNodeOperand(w));
    }

    void _toTextOverride(StringBuilder& out);
    Val* _resolveImplOverride();
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
};

/// Carries elementwise evidence for an optional pack constraint without asserting conformance.
/// An element is either a subtype witness or NoneWitness. Unlike TypePackSubtypeWitness, this
/// value is not a proof that every element conforms to the interface.
FIDDLE()
class OptionalWitnessPack : public Witness
{
    FIDDLE(...)
    Type* getSub() { return as<Type>(getOperand(0)); }
    Type* getSup() { return as<Type>(getOperand(1)); }
    Index getCount() { return getOperandCount() - 2; }
    Witness* getWitness(Index index) { return as<Witness>(getOperand(index + 2)); }

    OptionalWitnessPack(Type* sub, Type* sup, ArrayView<Witness*> witnesses)
    {
        setOperands(sub, sup);
        for (auto witness : witnesses)
            addOperands(ValNodeOperand(witness));
    }

    /// Uses the ordinary proof pack when every element supplies a subtype witness.
    static Witness* create(
        ASTBuilder* astBuilder,
        Type* sub,
        Type* sup,
        ArrayView<Witness*> witnesses);

    ConversionCost getOverloadResolutionCost();
    void _toTextOverride(StringBuilder& out);
    Val* _resolveImplOverride();
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
};

/// Records absent evidence for every element of a pack whose length is still dependent.
FIDDLE()
class AbsentWitnessPack : public Witness
{
    FIDDLE(...)
    Type* getSub() { return as<Type>(getOperand(0)); }
    Type* getSup() { return as<Type>(getOperand(1)); }

    AbsentWitnessPack(Type* sub, Type* sup) { setOperands(sub, sup); }

    static Witness* create(ASTBuilder* astBuilder, Type* sub, Type* sup);
    void _toTextOverride(StringBuilder& out);
    Val* _resolveImplOverride();
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
};

/// Projects optional evidence while its pack expansion index is still dependent.
FIDDLE()
class EachOptionalWitness : public Witness
{
    FIDDLE(...)
    Type* getSub() { return as<Type>(getOperand(0)); }
    Type* getSup() { return as<Type>(getOperand(1)); }
    Witness* getPatternWitness() { return as<Witness>(getOperand(2)); }

    EachOptionalWitness(Type* sub, Type* sup, Witness* patternWitness)
    {
        setOperands(sub, sup, patternWitness);
    }

    void _toTextOverride(StringBuilder& out);
    Val* _resolveImplOverride();
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
};

/// Reports unresolved optional constraints structurally, without considering checked statements.
bool isUncheckedOptionalWitness(Witness* witness);

FIDDLE()
class EachSubtypeWitness : public SubtypeWitness
{
    FIDDLE(...)
    EachSubtypeWitness(Type* sub, Type* sup, SubtypeWitness* patternWitness)
    {
        setOperands(sub, sup, patternWitness);
    }
    Type* getSub() { return as<Type>(getOperand(0)); }
    Type* getSup() { return as<Type>(getOperand(1)); }
    SubtypeWitness* getPatternTypeWitness() { return as<SubtypeWitness>(getOperand(2)); }
    void _toTextOverride(StringBuilder& out);
    Val* _resolveImplOverride();
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
};

FIDDLE()
class FirstSubtypeWitness : public SubtypeWitness
{
    FIDDLE(...)
    FirstSubtypeWitness(Type* sub, Type* sup, SubtypeWitness* patternWitness)
    {
        setOperands(sub, sup, patternWitness);
    }
    Type* getSub() { return as<Type>(getOperand(0)); }
    Type* getSup() { return as<Type>(getOperand(1)); }
    SubtypeWitness* getPatternTypeWitness() { return as<SubtypeWitness>(getOperand(2)); }
    void _toTextOverride(StringBuilder& out);
    Val* _resolveImplOverride();
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
};

FIDDLE()
class LastSubtypeWitness : public SubtypeWitness
{
    FIDDLE(...)
    LastSubtypeWitness(Type* sub, Type* sup, SubtypeWitness* patternWitness)
    {
        setOperands(sub, sup, patternWitness);
    }
    Type* getSub() { return as<Type>(getOperand(0)); }
    Type* getSup() { return as<Type>(getOperand(1)); }
    SubtypeWitness* getPatternTypeWitness() { return as<SubtypeWitness>(getOperand(2)); }
    void _toTextOverride(StringBuilder& out);
    Val* _resolveImplOverride();
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
};

FIDDLE()
class TrimFirstSubtypeWitness : public SubtypeWitness
{
    FIDDLE(...)
    TrimFirstSubtypeWitness(Type* sub, Type* sup, SubtypeWitness* patternWitness)
    {
        setOperands(sub, sup, patternWitness);
    }
    Type* getSub() { return as<Type>(getOperand(0)); }
    Type* getSup() { return as<Type>(getOperand(1)); }
    SubtypeWitness* getPatternTypeWitness() { return as<SubtypeWitness>(getOperand(2)); }
    void _toTextOverride(StringBuilder& out);
    Val* _resolveImplOverride();
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
};

FIDDLE()
class TrimLastSubtypeWitness : public SubtypeWitness
{
    FIDDLE(...)
    TrimLastSubtypeWitness(Type* sub, Type* sup, SubtypeWitness* patternWitness)
    {
        setOperands(sub, sup, patternWitness);
    }
    Type* getSub() { return as<Type>(getOperand(0)); }
    Type* getSup() { return as<Type>(getOperand(1)); }
    SubtypeWitness* getPatternTypeWitness() { return as<SubtypeWitness>(getOperand(2)); }
    void _toTextOverride(StringBuilder& out);
    Val* _resolveImplOverride();
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
};

FIDDLE()
class PackBranchSubtypeWitness : public SubtypeWitness
{
    FIDDLE(...)
    PackBranchSubtypeWitness(
        Type* sub,
        Type* sup,
        Val* packOperand,
        SubtypeWitness* emptyWitness,
        SubtypeWitness* nonEmptyWitness)
    {
        setOperands(sub, sup, packOperand, emptyWitness, nonEmptyWitness);
    }
    Type* getSub() { return as<Type>(getOperand(0)); }
    Type* getSup() { return as<Type>(getOperand(1)); }
    Val* getPackOperand() { return getOperand(2); }
    SubtypeWitness* getEmptyWitness() { return as<SubtypeWitness>(getOperand(3)); }
    SubtypeWitness* getNonEmptyWitness() { return as<SubtypeWitness>(getOperand(4)); }
    void _toTextOverride(StringBuilder& out);
    Val* _resolveImplOverride();
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
};

FIDDLE()
class ExpandSubtypeWitness : public SubtypeWitness
{
    FIDDLE(...)
    ExpandSubtypeWitness(Type* sub, Type* sup, SubtypeWitness* patternWitness)
    {
        setOperands(sub, sup, patternWitness);
    }
    Type* getSub() { return as<Type>(getOperand(0)); }
    Type* getSup() { return as<Type>(getOperand(1)); }
    SubtypeWitness* getPatternTypeWitness() { return as<SubtypeWitness>(getOperand(2)); }
    void _toTextOverride(StringBuilder& out);
    Val* _resolveImplOverride();
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
};

FIDDLE()
class TypeEqualityWitness : public SubtypeWitness
{
    FIDDLE(...)
    TypeEqualityWitness(Type* subType, Type* supType) { setOperands(subType, supType); }

    // Overrides should be public so base classes can access
    void _toTextOverride(StringBuilder& out);
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
};

FIDDLE(abstract)
class TypeCoercionWitness : public Witness
{
    FIDDLE(...)
    Type* getFromType() { return as<Type>(getOperand(0)); }
    Type* getToType() { return as<Type>(getOperand(1)); }
};

// Witness to non-user defined type-cast
FIDDLE()
class BuiltinTypeCoercionWitness : public TypeCoercionWitness
{
    FIDDLE(...)
    BuiltinTypeCoercionWitness(Type* fromType, Type* toType) { setOperands(fromType, toType); }

    void _toTextOverride(StringBuilder& out);
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
    Val* _resolveImplOverride();
};

// Witness to user defined type-cast
FIDDLE()
class DeclRefTypeCoercionWitness : public TypeCoercionWitness
{
    FIDDLE(...)
    DeclRefTypeCoercionWitness(Type* fromType, Type* toType, DeclRef<Decl> declRef)
    {
        setOperands(fromType, toType, declRef);
    }

    // DeclRef<> used for the cast
    DeclRef<Decl> getDeclRef() { return as<DeclRefBase>(getOperand(2)); }

    void _toTextOverride(StringBuilder& out);
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
    Val* _resolveImplOverride();
};

// A witness that one type is a subtype of another
// because some in-scope declaration says so
FIDDLE()
class DeclaredSubtypeWitness : public SubtypeWitness
{
    FIDDLE(...)
    DeclRef<Decl> getDeclRef() { return as<DeclRefBase>(getOperand(2)); }

    bool isEquality()
    {
        if (auto declRef = getDeclRef().as<GenericTypeConstraintDecl>())
            return declRef.getDecl()->isEqualityConstraint;
        return false;
    }

    bool isOptional()
    {
        if (auto declRef = getDeclRef().as<GenericTypeConstraintDecl>())
            return declRef.getDecl()->hasModifier<OptionalConstraintModifier>();
        return false;
    }

    // Overrides should be public so base classes can access
    void _toTextOverride(StringBuilder& out);
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
    Val* _resolveImplOverride();

    DeclaredSubtypeWitness(Type* inSub, Type* inSup, DeclRef<Decl> inDeclRef)
    {
        setOperands(inSub, inSup, inDeclRef);
    }

    ConversionCost _getOverloadResolutionCostOverride();
};

FIDDLE()
class DiffTypeInfoWitness : public SubtypeWitness
{
    FIDDLE(...)

    /// Canonicalizes scalar absence to null while preserving elementwise pack evidence.
    static DiffTypeInfoWitness* create(ASTBuilder* astBuilder, ArrayView<Val*> operands);

    Type* getThisParamType() { return as<Type>(getOperand(0)); }

    SubtypeWitness* getThisTypeDiffWitness() { return as<SubtypeWitness>(getOperand(1)); }

    SubtypeWitness* getReturnTypeDiffWitness() { return as<SubtypeWitness>(getOperand(2)); }

    SubtypeWitness* getParamTypeDiffWitness(Index index)
    {
        return as<SubtypeWitness>(getOperand(3 + index));
    }

    Witness* getParamTypeDiffEvidence(Index index) { return as<Witness>(getOperand(3 + index)); }

    UCount getParamTypeCount() { return getOperandCount() - 3; }

    bool hasUncheckedOptionalEvidence()
    {
        if (isUncheckedOptionalWitness(getThisTypeDiffWitness()) ||
            isUncheckedOptionalWitness(getReturnTypeDiffWitness()))
            return true;
        for (Index i = 0; i < Index(getParamTypeCount()); ++i)
            if (isUncheckedOptionalWitness(getParamTypeDiffEvidence(i)))
                return true;
        return false;
    }

    void _toTextOverride(StringBuilder& out);
    Val* _resolveImplOverride();
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
};

FIDDLE()
class HigherOrderDiffTypeTranslationWitness : public SubtypeWitness
{
    FIDDLE(...)

    Witness* getBaseWitness() { return as<Witness>(getOperand(0)); }

    void _toTextOverride(StringBuilder& out);
    Val* _resolveImplOverride();
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
};


// A witness that `sub : sup` because `sub : mid` and `mid : sup`
FIDDLE()
class TransitiveSubtypeWitness : public SubtypeWitness
{
    FIDDLE(...)
    // Witness that `sub : mid`
    SubtypeWitness* getSubToMid() { return as<SubtypeWitness>(getOperand(2)); }

    // Witness that `mid : sup`
    SubtypeWitness* getMidToSup() { return as<SubtypeWitness>(getOperand(3)); }

    // Overrides should be public so base classes can access
    void _toTextOverride(StringBuilder& out);
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);

    TransitiveSubtypeWitness(
        Type* subType,
        Type* supType,
        SubtypeWitness* inSubToMid,
        SubtypeWitness* inMidToSup)
    {
        setOperands(subType, supType, inSubToMid, inMidToSup);
    }

    ConversionCost _getOverloadResolutionCostOverride();
};

// A witness that `sub : sup` because `sub` was wrapped into
// an existential of type `sup`.
FIDDLE()
class ExtractExistentialSubtypeWitness : public SubtypeWitness
{
    FIDDLE(...)
    // The declaration of the existential value that has been opened
    DeclRef<VarDeclBase> getDeclRef() { return as<DeclRefBase>(getOperand(2)); }

    ExtractExistentialSubtypeWitness(Type* inSub, Type* inSup, DeclRef<Decl> inDeclRef)
    {
        setOperands(inSub, inSup, inDeclRef);
    }

    // Overrides should be public so base classes can access
    void _toTextOverride(StringBuilder& out);
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
};

/// A witness of the fact that a user provided "__Dynamic" type argument is a
/// subtype to the existential type parameter.
FIDDLE()
class DynamicSubtypeWitness : public SubtypeWitness
{
    FIDDLE(...)
    DynamicSubtypeWitness(Type* inSub, Type* inSup) { setOperands(inSub, inSup); }
};

/// A witness for the "none" value of optional constraints.
FIDDLE()
class NoneWitness : public Witness
{
    FIDDLE(...)

    void _toTextOverride(StringBuilder& out);
    Val* _resolveImplOverride();
};

FIDDLE()
class HasDiffTypeInfoWitness : public Witness
{
    FIDDLE(...)
    HasDiffTypeInfoWitness(DeclRef<HasDiffTypeInfoConstraintDecl> inDeclRef)
    {
        setOperands(inDeclRef);
    }

    DeclRef<HasDiffTypeInfoConstraintDecl> getDeclRef() { return as<DeclRefBase>(getOperand(0)); }

    void _toTextOverride(StringBuilder& out);
    Val* _resolveImplOverride();
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
};

FIDDLE()
class DeclaredVariadicPackCountWitness : public Witness
{
    FIDDLE(...)
    DeclaredVariadicPackCountWitness(DeclRef<GenericVariadicPackCountConstraintDecl> inDeclRef)
    {
        setOperands(inDeclRef);
    }

    DeclRef<GenericVariadicPackCountConstraintDecl> getDeclRef()
    {
        return as<DeclRefBase>(getOperand(0));
    }

    void _toTextOverride(StringBuilder& out);
    Val* _resolveImplOverride();
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
};

FIDDLE()
class ConcreteVariadicPackCountWitness : public Witness
{
    FIDDLE(...)
    ConcreteVariadicPackCountWitness(IntVal* actualCount, IntVal* expectedCount)
    {
        setOperands(actualCount, expectedCount);
    }

    IntVal* getActualCount() const { return as<IntVal>(getOperand(0)); }
    IntVal* getExpectedCount() const { return as<IntVal>(getOperand(1)); }

    void _toTextOverride(StringBuilder& out);
    Val* _resolveImplOverride();
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
};

FIDDLE()
class NonEmptyPackWitness : public Witness
{
    FIDDLE(...)
    NonEmptyPackWitness(Val* pack) { setOperands(pack); }
    Val* getPack() const { return getOperand(0); }

    void _toTextOverride(StringBuilder& out);
    Val* _resolveImplOverride();
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
};

/// A value that represents a modifier attached to some other value
FIDDLE()
class ModifierVal : public Val
{
    FIDDLE(...)
    Val* _resolveImplOverride() { return this; }
};

FIDDLE()
class TypeModifierVal : public ModifierVal
{
    FIDDLE(...)
};

FIDDLE()
class ResourceFormatModifierVal : public TypeModifierVal
{
    FIDDLE(...)
};

FIDDLE()
class UNormModifierVal : public ResourceFormatModifierVal
{
    FIDDLE(...)
    void _toTextOverride(StringBuilder& out);
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
};

FIDDLE()
class SNormModifierVal : public ResourceFormatModifierVal
{
    FIDDLE(...)
    void _toTextOverride(StringBuilder& out);
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
};

FIDDLE()
class NoDiffModifierVal : public TypeModifierVal
{
    FIDDLE(...)
    void _toTextOverride(StringBuilder& out);
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
};

/// Represents the result of differentiating a function.
FIDDLE()
class DifferentiateVal : public Val
{
    FIDDLE(...)
    DifferentiateVal(DeclRef<Decl> inFunc) { setOperands(inFunc); }

    DeclRef<Decl> getFunc() { return as<DeclRefBase>(getOperand(0)); }

    void _toTextOverride(StringBuilder& out);
    Val* _substituteImplOverride(ASTBuilder* astBuilder, SubstitutionSet subst, int* ioDiff);
    Val* _resolveImplOverride();
};

FIDDLE()
class ForwardDifferentiateVal : public DifferentiateVal
{
    FIDDLE(...)
    ForwardDifferentiateVal(DeclRef<Decl> inFunc)
        : DifferentiateVal(inFunc)
    {
    }
};

FIDDLE()
class BackwardDifferentiateVal : public DifferentiateVal
{
    FIDDLE(...)
    BackwardDifferentiateVal(DeclRef<Decl> inFunc)
        : DifferentiateVal(inFunc)
    {
    }
};

FIDDLE()
class BackwardDifferentiateIntermediateTypeVal : public DifferentiateVal
{
    FIDDLE(...)
    BackwardDifferentiateIntermediateTypeVal(DeclRef<Decl> inFunc)
        : DifferentiateVal(inFunc)
    {
    }
};

FIDDLE()
class BackwardDifferentiatePrimalVal : public DifferentiateVal
{
    FIDDLE(...)
    BackwardDifferentiatePrimalVal(DeclRef<Decl> inFunc)
        : DifferentiateVal(inFunc)
    {
    }
};

FIDDLE()
class BackwardDifferentiatePropagateVal : public DifferentiateVal
{
    FIDDLE(...)
    BackwardDifferentiatePropagateVal(DeclRef<Decl> inFunc)
        : DifferentiateVal(inFunc)
    {
    }
};

/// A value that represents a UInt set stored as a list of bitmask operands.
/// This is used for efficient deduplication of capability sets through ASTBuilder caching.
FIDDLE()
class UIntSetVal : public Val
{
    FIDDLE(...)

    /// Get the number of bitmask operands
    Index getBitmaskCount() const { return getOperandCount(); }

    /// Get a specific bitmask operand as a constant integer value
    ConstantIntVal* getBitmaskOperand(Index index) const
    {
        return as<ConstantIntVal>(getOperand(index));
    }
    UIntSet::Element getBitmask(Index index) const
    {
        return static_cast<UIntSet::Element>(getBitmaskOperand(index)->getValue());
    }

    /// Get all bitmask operands as a view
    Val::OperandView<ConstantIntVal> getBitmasks() const
    {
        return Val::OperandView<ConstantIntVal>(this, 0, getOperandCount());
    }

    /// Convert this UIntSetVal to a UIntSet
    UIntSet toUIntSet() const;

    /// Create a UIntSetVal from a UIntSet using the given ASTBuilder
    static UIntSetVal* fromUIntSet(ASTBuilder* astBuilder, const UIntSet& uintSet);

    void _toTextOverride(StringBuilder& out);
    Val* _resolveImplOverride() { return this; }
};


template<typename F>
void SubstitutionSet::forEachGenericSubstitution(F func) const
{
    if (!declRef)
        return;
    for (auto subst = declRef; subst; subst = subst->getBase())
    {
        if (auto genSubst = as<GenericAppDeclRef>(subst))
            func(genSubst->getGenericDecl(), genSubst->getArgs());
    }
}

template<typename F>
void SubstitutionSet::forEachSubstitutionArg(F func) const
{
    if (!declRef)
        return;
    for (auto subst = declRef; subst; subst = subst->getBase())
    {
        if (auto genSubst = as<GenericAppDeclRef>(subst))
        {
            for (auto arg : genSubst->getArgs())
                func(arg);
        }
        else if (auto thisSubst = as<LookupDeclRef>(subst))
        {
            func(thisSubst->getWitness()->getSub());
        }
    }
}

inline bool isTypeEqualityWitness(Val* witness)
{
    if (auto declaredWitness = as<DeclaredSubtypeWitness>(witness))
    {
        return declaredWitness->isEquality();
    }
    else if (as<TypeEqualityWitness>(witness))
    {
        return true;
    }
    else if (auto eachWitness = as<EachSubtypeWitness>(witness))
    {
        return isTypeEqualityWitness(eachWitness->getPatternTypeWitness());
    }
    else if (auto typePackWitness = as<TypePackSubtypeWitness>(witness))
    {
        for (Index i = 0; i < typePackWitness->getCount(); i++)
        {
            if (!isTypeEqualityWitness(typePackWitness->getWitness(i)))
                return false;
        }
        return true;
    }
    else if (auto expandWitness = as<ExpandSubtypeWitness>(witness))
    {
        return isTypeEqualityWitness(expandWitness->getPatternTypeWitness());
    }
    else if (auto firstWitness = as<FirstSubtypeWitness>(witness))
    {
        return isTypeEqualityWitness(firstWitness->getPatternTypeWitness());
    }
    else if (auto lastWitness = as<LastSubtypeWitness>(witness))
    {
        return isTypeEqualityWitness(lastWitness->getPatternTypeWitness());
    }
    else if (auto trimFirstWitness = as<TrimFirstSubtypeWitness>(witness))
    {
        return isTypeEqualityWitness(trimFirstWitness->getPatternTypeWitness());
    }
    else if (auto trimLastWitness = as<TrimLastSubtypeWitness>(witness))
    {
        return isTypeEqualityWitness(trimLastWitness->getPatternTypeWitness());
    }
    // Every other `SubtypeWitness` kind -- `Transitive`, `ExtractExistential`, `Dynamic`,
    // `DiffTypeInfo`, `HigherOrderDiffTypeTranslation`, `PackBranch` -- denotes a genuine,
    // non-equality subtype relationship, for which `false` is the correct answer; a catch-all
    // abort here would wrongly reject valid input. Equality is witnessed only by a
    // `TypeEqualityWitness`, an equality `DeclaredSubtypeWitness`, or one of the pack wrappers
    // above, which reduce to the equality of their pattern witness (or, for `TypePack`, of every
    // element witness). A new pack wrapper that should reduce to an inner witness must be given an
    // arm above; without one it silently answers `false`, a wrong result indistinguishable from a
    // legitimate non-equality `false`.
    return false;
}

bool isValuePack(Val* val);
bool isAbstractValuePack(Val* val);

} // namespace Slang
