// slang-ast-expr.h
#pragma once

#include "slang-ast-base.h"

//
#include "ast/slang-ast-expr.h.fiddle"

FIDDLE()
namespace Slang
{

using SpvWord = uint32_t;

// Syntax class definitions for expressions.
//
// A placeholder for where an Expr is expected but is missing from source.
FIDDLE()
class IncompleteExpr : public Expr
{
    FIDDLE(...)
};

// Base class for expressions that will reference declarations
FIDDLE(abstract)
class DeclRefExpr : public Expr
{
    FIDDLE(...)
    // The declaration of the symbol being referenced

    FIDDLE() DeclRef<Decl> declRef;
    // The name of the symbol being referenced
    Name* name = nullptr;

    // The original expr before DeclRef resolution.
    Expr* originalExpr = nullptr;

    // The scope in which to perform lookup
    Scope* scope = nullptr;
};

FIDDLE()
class VarExpr : public DeclRefExpr
{
    FIDDLE(...)
};

FIDDLE()
class DefaultConstructExpr : public Expr
{
    FIDDLE(...)
};

// An expression that references an overloaded set of declarations
// having the same name.
FIDDLE()
class OverloadedExpr : public Expr
{
    FIDDLE(...)
    // The name that was looked up and found to be overloaded
    Name* name = nullptr;

    // Optional: the base expression is this overloaded result
    // arose from a member-reference expression.
    Expr* base = nullptr;

    Expr* originalExpr = nullptr;

    // The lookup result that was ambiguous
    LookupResult lookupResult2;
};

// An expression that references an overloaded set of declarations
// having the same name.
FIDDLE()
class OverloadedExpr2 : public Expr
{
    FIDDLE(...)
    // Optional: the base expression is this overloaded result
    // arose from a member-reference expression.
    Expr* base = nullptr;

    // The lookup result that was ambiguous
    List<Expr*> candidateExprs;
};

FIDDLE(abstract)
class LiteralExpr : public Expr
{
    FIDDLE(...)
    // The token that was used to express the literal. This can be
    // used to get the raw text of the literal, including any suffix.
    Token token;

    // The literal's type as determined by its suffix and value, and for GLSL
    // by the bit-pattern rule; used to mark the literal until a proper AST
    // expression type is attached.
    FIDDLE() BaseType suffixType = BaseType::Void;
};

FIDDLE()
class IntegerLiteralExpr : public LiteralExpr
{
    FIDDLE(...)
    FIDDLE() IntegerLiteralValue value;

    // The signed minimum integer exception. When true, the integer literal may
    // be negated to express the minimum integer value.
    //
    // This is used for graceful handling of numeric expressions such as:
    // - 2147483648           (INT_MIN)
    // - 9223372036854775808  (INT64_MIN)
    //
    // True if the integer literal:
    // - uses the decimal base
    // - does not have the unsigned suffix
    // - is a candidate for minimum signed integer
    //
    // This is used by parsePrefixExpr() to fix the type after negation (e.g.,
    // -2147483648 back from Int64 to Int).
    //
    // See also docs/language-reference/expressions-literal.md
    FIDDLE() bool signedMinimumIntException;
};

FIDDLE()
class FloatingPointLiteralExpr : public LiteralExpr
{
    FIDDLE(...)
    FIDDLE() FloatingPointLiteralValue value;
};

FIDDLE()
class BoolLiteralExpr : public LiteralExpr
{
    FIDDLE(...)
    FIDDLE() bool value;
};

FIDDLE()
class NullPtrLiteralExpr : public LiteralExpr
{
    FIDDLE(...)
};

FIDDLE()
class NoneLiteralExpr : public LiteralExpr
{
    FIDDLE(...)
};

FIDDLE()
class StringLiteralExpr : public LiteralExpr
{
    FIDDLE(...)
    // TODO: consider storing the "segments" of the string
    // literal, in the case where multiple literals were
    // lined up at the lexer level, e.g.:
    //
    //      "first" "second" "third"
    //
    FIDDLE() String value;
};

FIDDLE()
class MakeArrayFromElementExpr : public Expr
{
    FIDDLE(...)
};

// An initializer list, e.g. `{ 1, 2, 3 }`
FIDDLE()
class InitializerListExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() List<Expr*> args;

    bool useCStyleInitialization = true;

    // Whether this list default-initializes an interface value, such as `IHelper h = {};`, in a
    // module whose language version predates Slang 2026. That is deprecated rather than an error
    // there, so semantic checking records it and IR generation reports it (E30521) when it
    // materializes the value. A default argument that the compiler synthesizes for an interface
    // member is checked once but materialized at each call that omits it, so only IR generation
    // knows whether the deprecated default is ever used.
    FIDDLE() bool isDeprecatedInterfaceDefault = false;
};

FIDDLE()
class GetArrayLengthExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() Expr* arrayExpr = nullptr;
};

FIDDLE()
class ExpandExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() Expr* baseExpr = nullptr;
};

FIDDLE()
class EachExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() Expr* baseExpr = nullptr;
};

// A base class for expressions with arguments
FIDDLE(abstract)
class ExprWithArgsBase : public Expr
{
    FIDDLE(...)
    FIDDLE() List<Expr*> arguments;

    // Indicates whether a constant fold failure of this expression has been
    // diagnosed. This avoids diagnosing the same issue by subsequent AST/IR
    // passes. This is translated as IRConstantFoldFailureDiagnosed in the
    // AST-to-IR lowering.
    //
    // For example, '123 << -1' has a target-defined result and cannot be
    // constant-folded.
    bool foldFailureDiagnosed{false};
};

// An aggregate type constructor
FIDDLE()
class AggTypeCtorExpr : public ExprWithArgsBase
{
    FIDDLE(...)
    FIDDLE() TypeExp base;
};


// A base expression being applied to arguments: covers
// both ordinary `()` function calls and `<>` generic application
FIDDLE(abstract)
class AppExprBase : public ExprWithArgsBase
{
    FIDDLE(...)
    FIDDLE() Expr* functionExpr = nullptr;

    // The original function expr before overload resolution.
    Expr* originalFunctionExpr = nullptr;

    // The source location of `(`, `)`, and `,` that marks the start/end of the application op and
    // each argument expr. This info is used by language server.
    List<SourceLoc> argumentDelimeterLocs;
};

FIDDLE()
class InvokeExpr : public AppExprBase
{
    FIDDLE(...)
};

FIDDLE()
class ExplicitCtorInvokeExpr : public InvokeExpr
{
    FIDDLE(...)
};

enum class TryClauseType
{
    None,
    Standard, // Normal `try` clause
    Optional, // (Not implemented) `try?` clause that returns an optional value.
    Assert, // (Not implemented) `try!` clause that should always succeed and triggers runtime error
            // if failed.
};

char const* getTryClauseTypeName(TryClauseType value);

FIDDLE()
class TryExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() Expr* base;

    FIDDLE() TryClauseType tryClauseType = TryClauseType::Standard;

    // The scope of this expr.
    Scope* scope = nullptr;
};

FIDDLE()
class NewExpr : public InvokeExpr
{
    FIDDLE(...)
};

FIDDLE()
class OperatorExpr : public InvokeExpr
{
    FIDDLE(...)
};

// A builtin arithmetic / comparison / bitwise / shift / unary operator on builtin
// integer/floating-point/bool scalar, vector, or matrix operands, recognized by the fast
// path during checking (see `convertToBuiltinArithmeticOp`). Unlike a generic `operator OP`
// call, it carries the resolved `BuiltinOperationKind` directly, so the operator-name ->
// kind mapping happens exactly once (at creation) and every consumer (constant folding via
// `BuiltinOperationIntVal`, IR lowering, for-loop trip-count inference) reads the kind rather
// than re-parsing an operator name. `arguments` holds 1 (unary) or 2 operands.
FIDDLE()
class BuiltinOperatorExpr : public ExprWithArgsBase
{
    FIDDLE(...)
    FIDDLE() BuiltinOperationKind op;

    // Whether the operand element type belongs to the floating-point family, resolved once by
    // `SemanticsExprVisitor::convertToBuiltinArithmeticOp` (from a concrete `BasicExpressionType`
    // or from a generic parameter's `__BuiltinFloatingPointType` constraint) and read back by
    // `lowerBuiltinOperatorExpr` to choose `FRem` over `IRem` for `Mod`. IR lowering cannot
    // re-derive this the way checking did: the element type may still be an abstract, unspecialized
    // generic parameter at that point, which carries no concrete `BaseType` to inspect. Meaningless
    // for every other operator kind.
    FIDDLE() bool elementTypeIsFloatingPoint = false;
};

FIDDLE()
class InfixExpr : public OperatorExpr
{
    FIDDLE(...)
};

FIDDLE()
class PrefixExpr : public OperatorExpr
{
    FIDDLE(...)
};

FIDDLE()
class PostfixExpr : public OperatorExpr
{
    FIDDLE(...)
};

FIDDLE()
class IndexExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() Expr* baseExpression;
    FIDDLE() List<Expr*> indexExprs;

    // The source location of `(`, `)`, and `,` that marks the start/end of the application op and
    // each argument expr. This info is used by language server.
    List<SourceLoc> argumentDelimeterLocs;
};

FIDDLE()
class MemberExpr : public DeclRefExpr
{
    FIDDLE(...)
    FIDDLE() Expr* baseExpression = nullptr;
    SourceLoc memberOperatorLoc;
};

// Member expression that is dereferenced, e.g. `a->b`.
FIDDLE()
class DerefMemberExpr : public MemberExpr
{
    FIDDLE(...)
};

// Member looked up on a type, rather than a value
FIDDLE()
class StaticMemberExpr : public DeclRefExpr
{
    FIDDLE(...)
    Expr* baseExpression = nullptr;
    SourceLoc memberOperatorLoc;
};

FIDDLE()
struct MatrixCoord
{
    FIDDLE(...)

    bool operator==(const MatrixCoord& rhs) const { return row == rhs.row && col == rhs.col; };
    bool operator!=(const MatrixCoord& rhs) const { return !(*this == rhs); };

    // Rows and columns are zero indexed
    FIDDLE() Int32 row;
    FIDDLE() Int32 col;
};

FIDDLE()
class MatrixSwizzleExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() Expr* base = nullptr;
    FIDDLE() int elementCount;
    FIDDLE() MatrixCoord elementCoords[4];
    SourceLoc memberOpLoc;
};

FIDDLE()
class SwizzleExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() Expr* base = nullptr;
    FIDDLE() ShortList<uint32_t, 4> elementIndices;
    SourceLoc memberOpLoc;
};

// An operation to convert an l-value to a reference type.
FIDDLE()
class MakeRefExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() Expr* base = nullptr;
};

// A dereference of a pointer or pointer-like type
FIDDLE()
class DerefExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() Expr* base = nullptr;
};

// Any operation that performs type-casting
FIDDLE()
class TypeCastExpr : public InvokeExpr
{
    FIDDLE(...)
    //    TypeExp TargetType;
    //    Expr* Expression = nullptr;
};

// An explicit type-cast that appear in the user's code with `(type) expr` syntax
FIDDLE()
class ExplicitCastExpr : public TypeCastExpr
{
    FIDDLE(...)
};

// An implicit type-cast inserted during semantic checking
FIDDLE()
class ImplicitCastExpr : public TypeCastExpr
{
    FIDDLE(...)
};

// A builtin cast expr generated during semantic checking, where there is
// no associated conversion function decl.
FIDDLE()
class BuiltinCastExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() Expr* base = nullptr;
};

FIDDLE()
class LValueImplicitCastExpr : public TypeCastExpr
{
    FIDDLE(...)
    explicit LValueImplicitCastExpr(const TypeCastExpr& rhs)
        : Super(rhs)
    {
    }
};

// To work around situations like int += uint
// where we want to allow an LValue to work with an implicit cast.
// The argument being cast *must* be an LValue.
FIDDLE()
class OutImplicitCastExpr : public LValueImplicitCastExpr
{
    FIDDLE(...)
    /// Allow explict construction from any TypeCastExpr
    explicit OutImplicitCastExpr(const TypeCastExpr& rhs)
        : Super(rhs)
    {
    }
};

FIDDLE()
class InOutImplicitCastExpr : public LValueImplicitCastExpr
{
    FIDDLE(...)
    /// Allow explict construction from any TypeCastExpr
    explicit InOutImplicitCastExpr(const TypeCastExpr& rhs)
        : Super(rhs)
    {
    }
};

/// A cast of a value to a supertype of its type.
///
/// The result type is stored in this expression's `type`.
///
FIDDLE()
class CastToSuperTypeExpr : public Expr
{
    FIDDLE(...)
    /// The value being cast.
    ///
    /// The type being cast from is `valueArg->type`.
    ///
    FIDDLE() Expr* valueArg = nullptr;

    /// A proof that the source type is equal to or a subtype of the result type.
    FIDDLE() Val* witnessArg = nullptr;
};

/// Construction of an existential box containing a value and its conformance witness.
///
/// The result type is an existential box type. The witness relates the contained value's type
/// to the interface constraining that box.
FIDDLE()
class MakeExistentialBoxExpr : public Expr
{
    FIDDLE(...)

    /// The contained value, whose type is the witness's source type.
    FIDDLE() Expr* valueExpr = nullptr;

    /// The contained value's conformance to the interface of the result box.
    FIDDLE() SubtypeWitness* witnessVal = nullptr;
};

/// A parsed `value is Type` test or a checked proof test or static type comparison.
///
/// A checked instance has a constant result, tests an optional constraint, or compares the
/// static type of `value` with `typeExpr.type`. A type-valued `value` denotes the type itself.
/// Runtime tests that compare conformance identities use `OpenedExistentialTypeTestExpr` instead.
FIDDLE()
class IsTypeExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() Expr* value = nullptr;
    FIDDLE() TypeExp typeExpr;

    /// The witness for an optional constraint from the tested type to `typeExpr.type`.
    ///
    /// The field is null for other checked tests.
    FIDDLE() Val* witnessArg = nullptr;

    /// A known result that does not evaluate `value`, or null when the result is not known.
    FIDDLE() BoolLiteralExpr* constantVal = nullptr;
};

/// A parsed `value as Type` expression or a checked optional cast by static type equality.
///
/// A checked instance compares the static type of `value` with the target type.
/// The result is `Optional<Type>`.
/// Casts that compare conformance identities use `OpenedExistentialTypeCastExpr` instead.
FIDDLE()
class AsTypeExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() Expr* value = nullptr;
    FIDDLE() Expr* typeExpr = nullptr;
};

/// A runtime test of whether an opened existential payload has a specified type.
///
/// The result is `bool`. The opened value and the target conformance refer to the same
/// interface, so their conformance witnesses can identify the concrete payload type.
//
// We use `OpenedExistentialTypeTestExpr` and `OpenedExistentialTypeCastExpr` as stopgaps to
// preserve compatibility with the mixed semantics of `is` and `as` on existential boxes.
// For example, `value as Foo` tests the payload when `Foo` conforms to the boxed interface,
// but `value as T` can compare the whole box type when `T` is an unresolved type parameter.
// TODO: We want simpler semantics that consistently apply both operators either to the box
// itself or to its opened payload. Choosing either rule changes existing behavior and needs
// a separate language-version decision.
FIDDLE()
class OpenedExistentialTypeTestExpr : public Expr
{
    FIDDLE(...)

    /// The opened payload value, whose type is `ExtractExistentialType`.
    FIDDLE() Expr* value = nullptr;

    /// The proper type to test against.
    FIDDLE() TypeExp targetType;

    /// The target type's conformance to the interface in `value`'s `ExtractExistentialType`.
    ///
    /// The checker supplies this witness when it creates the test. The witness may come from an
    /// optional constraint.
    FIDDLE() SubtypeWitness* targetWitness = nullptr;
};

/// An optional cast of an opened existential payload.
///
/// The result is `Optional<targetType>`, containing the payload when its concrete type matches
/// `targetType` and containing no value otherwise.
//
// We use `OpenedExistentialTypeCastExpr` for the payload-cast compatibility case described
// with `OpenedExistentialTypeTestExpr`.
FIDDLE()
class OpenedExistentialTypeCastExpr : public Expr
{
    FIDDLE(...)

    /// The opened payload value, whose type is `ExtractExistentialType`.
    FIDDLE() Expr* value = nullptr;

    /// The proper type to cast to.
    FIDDLE() TypeExp targetType;

    /// The target type's conformance to the interface in `value`'s `ExtractExistentialType`.
    ///
    /// The checker supplies this witness when it creates the cast. The witness may come from an
    /// optional constraint.
    FIDDLE() SubtypeWitness* targetWitness = nullptr;
};

FIDDLE(abstract)
class SizeOfLikeExpr : public Expr
{
    FIDDLE(...)
    // Set during the parse, could be an expression, a variable or a type
    FIDDLE() Expr* value = nullptr;

    // The (optional) data layout expression used for the value.
    FIDDLE() Expr* dataLayout = nullptr;

    // The type the size/alignment needs to operate on. Set during traversal of SemanticsExprVisitor
    FIDDLE() Type* sizedType = nullptr;

    // The type of `dataLayout`.
    FIDDLE() Type* dataLayoutType = nullptr;
};

FIDDLE()
class SizeOfExpr : public SizeOfLikeExpr
{
    FIDDLE(...)
};

FIDDLE()
class AlignOfExpr : public SizeOfLikeExpr
{
    FIDDLE(...)
};

FIDDLE()
class CountOfExpr : public SizeOfLikeExpr
{
    FIDDLE(...)
};

FIDDLE(abstract)
class PackQueryExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() Expr* value = nullptr;
};

FIDDLE()
class FirstExpr : public PackQueryExpr
{
    FIDDLE(...)
};

FIDDLE()
class LastExpr : public PackQueryExpr
{
    FIDDLE(...)
};

FIDDLE()
class TrimFirstExpr : public PackQueryExpr
{
    FIDDLE(...)
};

FIDDLE()
class TrimLastExpr : public PackQueryExpr
{
    FIDDLE(...)
};

FIDDLE(abstract)
class ShapePackTransformExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() List<Expr*> args;

    Expr* getArg(Index index) const { return args[index]; }
    Index getArgCount() const { return args.getCount(); }
};

FIDDLE()
class ShapeConcatExpr : public ShapePackTransformExpr
{
    FIDDLE(...)
};

FIDDLE()
class ShapePermuteExpr : public ShapePackTransformExpr
{
    FIDDLE(...)
};

FIDDLE()
class ShapeSwapExpr : public ShapePackTransformExpr
{
    FIDDLE(...)
};

FIDDLE()
class ShapeReduceExpr : public ShapePackTransformExpr
{
    FIDDLE(...)
};

/// Expression for compile-time bit casting from floating-point to integer.
/// __floatAsInt(expr) reinterprets the bits of a floating-point value as an integer.
/// The input can be:
///   - A floating-point literal with suffix: 1.0h (half), 1.0f or 1.0 (float), 1.0lf (double)
///   - An explicit cast: half(x), float(x), double(x)
/// Returns:
///   - half -> int16_t
///   - float -> int32_t (int)
///   - double -> int64_t
/// This is evaluated at compile-time when the argument is a constant.
FIDDLE()
class FloatBitCastExpr : public Expr
{
    FIDDLE(...)
    /// The floating-point expression being bit-cast
    FIDDLE() Expr* value = nullptr;
};

FIDDLE()
class AddressOfExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() Expr* arg = nullptr;
};

FIDDLE()
class MakeOptionalExpr : public Expr
{
    FIDDLE(...)
    // If `value` is null, this constructs an `Optional<T>` that doesn't have a value.
    FIDDLE() Expr* value = nullptr;
    FIDDLE() Expr* typeExpr = nullptr;
};

/// Represents an implicit coercion from Optional<T> to Optional<U>
/// where T is implicitly coercible to U.
///
/// During IR lowering, this emits an if-else guarded by optionalHasValue:
///   - true branch:  getOptionalValue(valueArg) -> coerce to U -> makeOptionalValue
///   - false branch: makeOptionalNone
///
/// `innerVarDecl` is a synthetic VarDecl of type T. During IR lowering,
/// `context->setValue(innerVarDecl, extractedInnerValue)` is called before
/// lowering `innerCoercedExpr`, so that VarExpr references to innerVarDecl
/// resolve to the extracted inner value.
FIDDLE()
class CastOptionalExpr : public Expr
{
    FIDDLE(...)
    /// The source Optional<T> expression.
    FIDDLE() Expr* valueArg = nullptr;
    /// Synthetic placeholder VarDecl of type T (inner type of source Optional).
    FIDDLE() VarDecl* innerVarDecl = nullptr;
    /// Coercion expression from T to U, built referencing innerVarDecl.
    FIDDLE() Expr* innerCoercedExpr = nullptr;
};

/// A cast of a value to the same type, with different modifiers.
///
/// The type being cast to is stored as this expression's `type`.
///
FIDDLE()
class ModifierCastExpr : public Expr
{
    FIDDLE(...)
    /// The value being cast.
    ///
    /// The type being cast from is `valueArg->type`.
    ///
    FIDDLE() Expr* valueArg = nullptr;
};

FIDDLE()
class SelectExpr : public OperatorExpr
{
    FIDDLE(...)
};

FIDDLE()
class LogicOperatorShortCircuitExpr : public OperatorExpr
{
    FIDDLE(...)
public:
    enum Flavor
    {
        And, // &&
        Or,  // ||
    };
    FIDDLE() Flavor flavor;
};


FIDDLE()
class GenericAppExpr : public AppExprBase
{
    FIDDLE(...)
};

// An expression representing re-use of the syntax for a type in more
// than once conceptually-distinct declaration
FIDDLE()
class SharedTypeExpr : public Expr
{
    FIDDLE(...)
    // The underlying type expression that we want to share
    TypeExp base;
};

FIDDLE()
class AssignExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() Expr* left = nullptr;
    FIDDLE() Expr* right = nullptr;
};

// Just an expression inside parentheses `(exp)`
//
// We keep this around explicitly to be sure we don't lose any structure
// when we do rewriter stuff.
FIDDLE()
class ParenExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() Expr* base = nullptr;
};

// An expression that constructs a tuple `(arg1, arg2, ...)`
//
FIDDLE()
class TupleExpr : public Expr
{
    FIDDLE(...)
    List<Expr*> elements;
};


// An object-oriented `this` expression, used to
// refer to the current instance of an enclosing type.
FIDDLE()
class ThisExpr : public Expr
{
    FIDDLE(...)

    Scope* scope = nullptr;
};

// Represent a reference to the virtual __return_val object holding the return value of
// functions whose result type is non-copyable.
FIDDLE()
class ReturnValExpr : public Expr
{
    FIDDLE(...)

    Scope* scope = nullptr;
};

/// An expression that binds a temporary declaration while evaluating its body.
///
/// A `LetDecl` binds the initializer's value once. An ordinary `VarDecl` aliases an l-value
/// initializer, or binds the value of an r-value initializer.
FIDDLE()
class LetExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() VarDecl* decl = nullptr;
    FIDDLE() Expr* body = nullptr;
};

FIDDLE()
class ExtractExistentialValueExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() DeclRef<VarDeclBase> declRef;
    Expr* originalExpr;
};

FIDDLE()
class OpenRefExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() Expr* innerExpr = nullptr;
};

FIDDLE()
class DetachExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() Expr* inner = nullptr;
};

/// Base class for higher-order function application
/// Eg: foo(fn) where fn is a function expression.
///
FIDDLE(abstract)
class HigherOrderInvokeExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() Expr* baseFunction;
    FIDDLE() List<Name*> newParameterNames;
};

FIDDLE()
class PrimalSubstituteExpr : public HigherOrderInvokeExpr
{
    FIDDLE(...)
};

FIDDLE(abstract)
class DifferentiateExpr : public HigherOrderInvokeExpr
{
    FIDDLE(...)
};

/// An expression of the form `__fwd_diff(fn)` to access the
/// forward-mode derivative version of the function `fn`
///
FIDDLE()
class ForwardDifferentiateExpr : public DifferentiateExpr
{
    FIDDLE(...)
};

/// An expression of the form `__bwd_diff(fn)` to access the
/// forward-mode derivative version of the function `fn`
///
FIDDLE()
class BackwardDifferentiateExpr : public DifferentiateExpr
{
    FIDDLE(...)
};

/// An expression of the form `__apply(fn)` to access the
/// apply-for-backward version of the function `fn`.
/// Used in __func_extension to define a custom forward pass
/// that returns a context for the backward pass.
///
FIDDLE()
class ApplyForBwdExpr : public DifferentiateExpr
{
    FIDDLE(...)
};

FIDDLE()
class FuncAsTypeExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() Expr* base = nullptr;
};

FIDDLE()
class FuncTypeOfExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() Expr* base = nullptr;
};

/// An expression of the form `__dispatch_kernel(fn, threadGroupSize, dispatchSize)` to
/// dispatch a compute kernel from host.
///
FIDDLE()
class DispatchKernelExpr : public HigherOrderInvokeExpr
{
    FIDDLE(...)
    FIDDLE() Expr* threadGroupSize;
    FIDDLE() Expr* dispatchSize;
};

FIDDLE()
class LambdaExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() ScopeDecl* paramScopeDecl;
    FIDDLE() Stmt* bodyStmt;
};

/// An express to mark its inner expression as an intended non-differential call.
FIDDLE()
class TreatAsDifferentiableExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() Expr* innerExpr;
    Scope* scope;

    enum Flavor
    {
        /// Represents a no_diff wrapper over
        /// a non-differentiable method.
        /// i.e. no_diff(fn(...))
        ///
        NoDiff,

        /// Represents a call to a method that
        /// is either marked differentiable, or has
        /// a user-defined derivative in scope.
        ///
        Differentiable
    };

    FIDDLE() Flavor flavor;
};

/// A type expression of the form `This`
///
/// Refers to the type of `this` in the current context.
///
FIDDLE()
class ThisTypeExpr : public Expr
{
    FIDDLE(...)

    Scope* scope = nullptr;
};

/// An HLSL type expression written as `unsigned` or `unsigned int`.
///
/// This syntax always denotes the built-in `uint` type, even if ordinary name lookup would find a
/// declaration named `uint` in the surrounding scope.
FIDDLE()
class HLSLUnsignedTypeExpr : public Expr
{
    FIDDLE(...)
};


/// A type expression of the form `ThisInterface`
///
/// Refers to the interface type itself, not the conforming type from an interface decl.
///
FIDDLE()
class ThisInterfaceExpr : public VarExpr
{
    FIDDLE(...)
};

/// A type expression of the form `Left & Right`.
FIDDLE()
class AndTypeExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() TypeExp left;
    FIDDLE() TypeExp right;
};

/// A type expression of the form `dyn IFoo` that denotes an existential box type.
///
/// The `interfaceType` operand denotes the interface constraining the box's payload.
FIDDLE()
class ExistentialBoxTypeExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() TypeExp interfaceType;
};

/// A type exprssion that applies one or more modifiers to another type
FIDDLE()
class ModifiedTypeExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() Modifiers modifiers;
    FIDDLE() TypeExp base;
};

/// A type expression that rrepresents a pointer type, e.g. T*
FIDDLE()
class PointerTypeExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() TypeExp base;
};

/// A type expression that represents a function type, e.g. (bool, int) -> float
FIDDLE()
class FuncTypeExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() List<TypeExp> parameters;
    FIDDLE() TypeExp result;
};

FIDDLE()
class TupleTypeExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() List<TypeExp> members;
};

FIDDLE()
class PackBranchTypeExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() TypeExp packOperand;
    FIDDLE() TypeExp emptyType;
    FIDDLE() TypeExp nonEmptyType;
};

/// An expression that applies a generic after only some of its ordinary
/// arguments have been provided.
///
FIDDLE()
class PartiallyAppliedGenericExpr : public Expr
{
    FIDDLE(...)
public:
    Expr* originalExpr = nullptr;
    Expr* baseExpr = nullptr;

    /// The generic being applied
    DeclRef<GenericDecl> baseGenericDeclRef;

    /// Ordinary arguments already provided by the partial generic application.
    /// Witness arguments are deliberately not stored here; they are formed only
    /// after the remaining ordinary arguments are inferred.
    List<Val*> providedOrdinaryArgs;
};


/// An expression that holds a set of argument exprs that got matched to a pack parameter
/// during overload resolution.
///
FIDDLE()
class PackExpr : public Expr
{
    FIDDLE(...)
    FIDDLE() List<Expr*> args;
};

FIDDLE()
struct SPIRVAsmOperand
{
    FIDDLE(...)

public:
    enum Flavor
    {
        Literal,      // No prefix
        Id,           // Prefixed with %
        ResultMarker, // "result" (without quotes)
        NamedValue,   // Any other identifier
        SlangValue,
        SlangValueAddr,
        SlangImmediateValue,
        SlangType,
        SampledType, // __sampledType(T), this becomes a 4 vector of the component type of T
        ImageType,   // __imageType(texture), returns the equivalaent OpTypeImage of a given texture
                     // typed value.
        SampledImageType, // __sampledImageType(texture), returns the equivalent OpTypeSampledImage
                          // of a given texture typed value.
        ConvertTexel,     // __convertTexel(value), converts `value` to the native texel type of a
                          // texture.
        TruncateMarker,   // __truncate, an invented instruction which coerces to the result type by
                          // truncating the element count
        EntryPoint,       // __entryPoint, a placeholder for the id of a referencing entryPoint.
        BuiltinVar,
        GLSL450Set,
        NonSemanticDebugPrintfExtSet,
        RayPayloadFromLocation, // insert from scope of all payloads in the spir-v shader the
                                // payload identified by the integer value provided
        RayAttributeFromLocation,
        RayCallableFromLocation,
    };

    // The flavour and token describes how this was parsed
    FIDDLE() Flavor flavor;
    // The single token this came from
    Token token;

    // If this was a SlangValue or SlangValueAddr or SlangType, then we also
    // store the expression, which should be a single VarExpr because we only
    // parse single idents at the moment
    FIDDLE() Expr* expr = nullptr;

    // If this is part of a bitwise or expression, this will point to the
    // remaining operands values in such an expression must be of flavour
    // Literal or NamedValue
    FIDDLE() List<SPIRVAsmOperand> bitwiseOrWith = List<SPIRVAsmOperand>();

    // If this is a named value then we calculate the value here during
    // checking. If this is an opcode, then the parser will populate this too
    // (or set it to 0xffffffff);
    FIDDLE() SpvWord knownValue = 0xffffffff;
    // Although this might be a constant in the source we should actually pass
    // it as an id created with OpConstant
    FIDDLE() bool wrapInId = false;

    // Once we've checked things, the SlangType and BuiltinVar flavour operands
    // will have this type populated.
    FIDDLE() TypeExp type = TypeExp();
};

FIDDLE()
struct SPIRVAsmInst
{
    FIDDLE(...)

public:
    FIDDLE() SPIRVAsmOperand opcode;
    FIDDLE() List<SPIRVAsmOperand> operands;
};

FIDDLE()
class SPIRVAsmExpr : public Expr
{
    FIDDLE(...)
public:
    FIDDLE() List<SPIRVAsmInst> insts;
    // Records whether the internal __assumeValidResourceOperands qualifier is present.
    FIDDLE() bool assumeValidResourceOperands = false;
};

} // namespace Slang
