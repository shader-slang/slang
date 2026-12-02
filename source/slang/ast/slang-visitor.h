// slang-visitor.h
#ifndef SLANG_VISITOR_H_INCLUDED
#define SLANG_VISITOR_H_INCLUDED

// This file defines the basic "Visitor" pattern for doing dispatch
// over the various categories of syntax node.

#include "slang-ast-dispatch.h"
#include "slang-ast-forward-declarations.h"
#include "slang-syntax.h"

namespace Slang
{

// Dispatch

#if 0 // FIDDLE TEMPLATE:
%function SLANG_VISITOR_DISPATCH_RESULT_IMPL(baseType)
%  for _,T in ipairs(baseType.subclasses) do
%    if not T.isAbstract then
    Result _dispatchImpl($T* obj)
    {
        return ((Derived*)this)->visit$T(obj);
    }
%    end
%  end
%end
#else // FIDDLE OUTPUT:
#define FIDDLE_GENERATED_OUTPUT_ID 0
#include "ast/slang-visitor.h.fiddle"
#endif // FIDDLE END

// Visitor with and without result

#if 0 // FIDDLE TEMPLATE:
%function SLANG_VISITOR_VISIT_RESULT_IMPL(baseType)
%  for _,T in ipairs(baseType.subclasses) do
    Result visit$T($T* obj)
    {
        return ((Derived*)this)->visit$(T.directSuperClass)(obj);
    }
%  end
%end
#else // FIDDLE OUTPUT:
#define FIDDLE_GENERATED_OUTPUT_ID 1
#include "ast/slang-visitor.h.fiddle"
#endif // FIDDLE END

// Args

#if 0 // FIDDLE TEMPLATE:
%function SLANG_VISITOR_DISPATCH_ARG_IMPL(baseType)
%  for _, T in ipairs(baseType.subclasses) do
%    if not T.isAbstract then
virtual void _dispatchImpl($T* obj, Arg const& arg)
{
    ((Derived*)this)->visit$T(obj, arg);
}
%    end
%  end
%end
#else // FIDDLE OUTPUT:
#define FIDDLE_GENERATED_OUTPUT_ID 2
#include "ast/slang-visitor.h.fiddle"
#endif // FIDDLE END

#if 0 // FIDDLE TEMPLATE:
%function SLANG_VISITOR_VISIT_ARG_IMPL(baseType)
% for _, T in ipairs(baseType.subclasses) do
void visit$T($T* obj, Arg const& arg)
{
    ((Derived*)this)->visit$(T.directSuperClass)(obj, arg);
}
%  end
%end
#else // FIDDLE OUTPUT:
#define FIDDLE_GENERATED_OUTPUT_ID 3
#include "ast/slang-visitor.h.fiddle"
#endif // FIDDLE END

//
// type Visitors
//

// Suppress VS2017 Unreachable code warning
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 4702)
#endif

template<typename Derived, typename Result = void>
struct TypeVisitor
{
    Result dispatch(Type* type)
    {
        return ASTNodeDispatcher<Type, Result>::dispatch(
            type,
            [&](auto obj) { return _dispatchImpl(obj); });
    }

    Result dispatchType(Type* type)
    {
        return ASTNodeDispatcher<Type, Result>::dispatch(
            type,
            [&](auto obj) { return _dispatchImpl(obj); });
    }

#if 0 // FIDDLE TEMPLATE:
        % SLANG_VISITOR_DISPATCH_RESULT_IMPL(Slang.Type)
        % SLANG_VISITOR_VISIT_RESULT_IMPL(Slang.Type)
#else // FIDDLE OUTPUT:
#define FIDDLE_GENERATED_OUTPUT_ID 4
#include "ast/slang-visitor.h.fiddle"
#endif // FIDDLE END
};

template<typename Derived, typename Arg>
struct TypeVisitorWithArg
{
    void dispatch(Type* type, Arg const& arg)
    {
        ASTNodeDispatcher<Type, void>::dispatch(type, [&](auto obj) { _dispatchImpl(obj, arg); });
    }

#if 0 // FIDDLE TEMPLATE:
    % SLANG_VISITOR_DISPATCH_ARG_IMPL(Slang.Type)
    % SLANG_VISITOR_VISIT_ARG_IMPL(Slang.Type)
#else // FIDDLE OUTPUT:
#define FIDDLE_GENERATED_OUTPUT_ID 5
#include "ast/slang-visitor.h.fiddle"
#endif // FIDDLE END
};

//
// Expression Visitors
//

template<typename Derived, typename Result = void>
struct ExprVisitor
{
    Result dispatch(Expr* expr)
    {
        return ASTNodeDispatcher<Expr, Result>::dispatch(
            expr,
            [&](auto obj) { return _dispatchImpl(obj); });
    }

#if 0 // FIDDLE TEMPLATE:
    % SLANG_VISITOR_DISPATCH_RESULT_IMPL(Slang.Expr)
    % SLANG_VISITOR_VISIT_RESULT_IMPL(Slang.Expr)
#else // FIDDLE OUTPUT:
#define FIDDLE_GENERATED_OUTPUT_ID 6
#include "ast/slang-visitor.h.fiddle"
#endif // FIDDLE END
};

template<typename Derived, typename Arg>
struct ExprVisitorWithArg
{
    void dispatch(Expr* expr, Arg const& arg)
    {
        ASTNodeDispatcher<Expr, void>::dispatch(expr, [&](auto obj) { _dispatchImpl(obj, arg); });
    }

#if 0 // FIDDLE TEMPLATE:
    % SLANG_VISITOR_DISPATCH_ARG_IMPL(Slang.Expr)
    % SLANG_VISITOR_VISIT_ARG_IMPL(Slang.Expr)
#else // FIDDLE OUTPUT:
#define FIDDLE_GENERATED_OUTPUT_ID 7
#include "ast/slang-visitor.h.fiddle"
#endif // FIDDLE END
};

/// A CRTP expression visitor that recursively walks and **mutates** child expression
/// pointers. Derived classes override specific `visitXXX` methods (returning the
/// replacement `Expr*`) and rely on the base for plain recursive traversal of all
/// other node types.
///
/// The default implementation for each expression type recurses into its child
/// expressions, reassigning each child pointer with the dispatch result, and
/// returns the (possibly-modified) expression. Leaf expressions simply return
/// themselves unchanged.
///
/// IMPORTANT: This visitor must provide visit methods for all `Expr` subclasses that
/// have child `Expr*` pointers that are part of the semantic checking process. When
/// adding new expression types to the AST, ensure corresponding visit methods are added
/// here. Use `ASTIteratorExprVisitor` in `slang-ast-iterator.h` as a reference for
/// coverage, but note that `originalExpr` and `originalFunctionExpr` fields are for
/// language server support only and should NOT be traversed during checking.
///
/// Inherits dispatch machinery from `ExprVisitor<Derived, Expr*>`.
template<typename Derived>
struct ModifyingExprVisitor : ExprVisitor<Derived, Expr*>
{
    Expr* dispatchIfNotNull(Expr* expr) { return expr ? this->dispatch(expr) : nullptr; }

    // --- Leaf / default ---
    Expr* visitExpr(Expr* e) { return e; }

    // --- Member / field access ---
    Expr* visitMemberExpr(MemberExpr* e)
    {
        e->baseExpression = dispatchIfNotNull(e->baseExpression);
        return e;
    }
    Expr* visitStaticMemberExpr(StaticMemberExpr* e)
    {
        e->baseExpression = dispatchIfNotNull(e->baseExpression);
        return e;
    }

    // --- Subscript ---
    Expr* visitIndexExpr(IndexExpr* e)
    {
        e->baseExpression = dispatchIfNotNull(e->baseExpression);
        for (auto& arg : e->indexExprs)
            arg = dispatchIfNotNull(arg);
        return e;
    }

    // Walk operands even when checking has replaced an operator call with a
    // BuiltinOperatorExpr, which has arguments but no functionExpr. For example,
    // lambda capture must still find scale in an already-checked `x / scale`.
    Expr* visitExprWithArgsBase(ExprWithArgsBase* e)
    {
        for (auto& arg : e->arguments)
            arg = dispatchIfNotNull(arg);
        return e;
    }

    // --- Call / generic application ---
    // AppExprBase is the common base for InvokeExpr, GenericAppExpr, TypeCastExpr,
    // OperatorExpr, etc. All share functionExpr + arguments.
    // Note: originalFunctionExpr is for language server only and not traversed.
    Expr* visitAppExprBase(AppExprBase* e)
    {
        e->functionExpr = dispatchIfNotNull(e->functionExpr);
        return visitExprWithArgsBase(e);
    }

    // --- Unary-like ---
    Expr* visitDerefExpr(DerefExpr* e)
    {
        e->base = dispatchIfNotNull(e->base);
        return e;
    }
    Expr* visitSwizzleExpr(SwizzleExpr* e)
    {
        e->base = dispatchIfNotNull(e->base);
        return e;
    }
    Expr* visitMatrixSwizzleExpr(MatrixSwizzleExpr* e)
    {
        e->base = dispatchIfNotNull(e->base);
        return e;
    }
    Expr* visitOpenRefExpr(OpenRefExpr* e)
    {
        e->innerExpr = dispatchIfNotNull(e->innerExpr);
        return e;
    }
    Expr* visitParenExpr(ParenExpr* e)
    {
        e->base = dispatchIfNotNull(e->base);
        return e;
    }
    Expr* visitTryExpr(TryExpr* e)
    {
        e->base = dispatchIfNotNull(e->base);
        return e;
    }
    Expr* visitHigherOrderInvokeExpr(HigherOrderInvokeExpr* e)
    {
        e->baseFunction = dispatchIfNotNull(e->baseFunction);
        return e;
    }
    Expr* visitTreatAsDifferentiableExpr(TreatAsDifferentiableExpr* e)
    {
        e->innerExpr = dispatchIfNotNull(e->innerExpr);
        return e;
    }

    // --- Binary ---
    Expr* visitAssignExpr(AssignExpr* e)
    {
        e->left = dispatchIfNotNull(e->left);
        e->right = dispatchIfNotNull(e->right);
        return e;
    }

    // --- Let bindings ---
    Expr* visitLetExpr(LetExpr* e)
    {
        if (e->decl && e->decl->initExpr)
            e->decl->initExpr = dispatchIfNotNull(e->decl->initExpr);
        e->body = dispatchIfNotNull(e->body);
        return e;
    }

    // --- Cast-like ---
    Expr* visitCastToSuperTypeExpr(CastToSuperTypeExpr* e)
    {
        e->valueArg = dispatchIfNotNull(e->valueArg);
        return e;
    }
    Expr* visitModifierCastExpr(ModifierCastExpr* e)
    {
        e->valueArg = dispatchIfNotNull(e->valueArg);
        return e;
    }

    // --- Overloaded exprs ---
    Expr* visitOverloadedExpr(OverloadedExpr* e)
    {
        e->base = dispatchIfNotNull(e->base);
        // Note: originalExpr is for language server only and not traversed.
        return e;
    }
    Expr* visitOverloadedExpr2(OverloadedExpr2* e)
    {
        e->base = dispatchIfNotNull(e->base);
        for (auto& candidate : e->candidateExprs)
            candidate = dispatchIfNotNull(candidate);
        return e;
    }

    // --- Tuple / initializer list ---
    Expr* visitTupleExpr(TupleExpr* e)
    {
        for (auto& elem : e->elements)
            elem = dispatchIfNotNull(elem);
        return e;
    }
    Expr* visitInitializerListExpr(InitializerListExpr* e)
    {
        for (auto& arg : e->args)
            arg = dispatchIfNotNull(arg);
        return e;
    }

    // --- Type check / cast exprs ---
    Expr* visitIsTypeExpr(IsTypeExpr* e)
    {
        e->value = dispatchIfNotNull(e->value);
        e->typeExpr.exp = dispatchIfNotNull(e->typeExpr.exp);
        return e;
    }
    Expr* visitAsTypeExpr(AsTypeExpr* e)
    {
        e->value = dispatchIfNotNull(e->value);
        e->typeExpr = dispatchIfNotNull(e->typeExpr);
        return e;
    }
    Expr* visitMakeOptionalExpr(MakeOptionalExpr* e)
    {
        e->value = dispatchIfNotNull(e->value);
        e->typeExpr = dispatchIfNotNull(e->typeExpr);
        return e;
    }
    Expr* visitCastOptionalExpr(CastOptionalExpr* e)
    {
        e->valueArg = dispatchIfNotNull(e->valueArg);
        // innerVarDecl is synthetic — do not dispatch
        e->innerCoercedExpr = dispatchIfNotNull(e->innerCoercedExpr);
        return e;
    }

    // --- Existential ---
    // Note: ExtractExistentialValueExpr has originalExpr for language server only (not traversed)
    Expr* visitExtractExistentialValueExpr(ExtractExistentialValueExpr* e) { return e; }

    // --- Pack / expand ---
    Expr* visitPackExpr(PackExpr* e)
    {
        for (auto& arg : e->args)
            arg = dispatchIfNotNull(arg);
        return e;
    }
    Expr* visitExpandExpr(ExpandExpr* e)
    {
        e->baseExpr = dispatchIfNotNull(e->baseExpr);
        return e;
    }
    Expr* visitEachExpr(EachExpr* e)
    {
        e->baseExpr = dispatchIfNotNull(e->baseExpr);
        return e;
    }

    // --- Misc ---
    Expr* visitPartiallyAppliedGenericExpr(PartiallyAppliedGenericExpr* e)
    {
        e->originalExpr = dispatchIfNotNull(e->originalExpr);
        return e;
    }
    Expr* visitHGBCAsmExpr(HGBCAsmExpr* e)
    {
        for (HGBCAsmInst& inst : e->insts)
        {
            inst.opcode.expr = dispatchIfNotNull(inst.opcode.expr);
            for (HGBCAsmOperand& operand : inst.operands)
                operand.expr = dispatchIfNotNull(operand.expr);
        }
        return e;
    }
    Expr* visitSPIRVAsmExpr(SPIRVAsmExpr* e)
    {
        for (auto& inst : e->insts)
        {
            inst.opcode.expr = dispatchIfNotNull(inst.opcode.expr);
            for (auto& operand : inst.operands)
                operand.expr = dispatchIfNotNull(operand.expr);
        }
        return e;
    }
    Expr* visitAggTypeCtorExpr(AggTypeCtorExpr* e)
    {
        e->base.exp = dispatchIfNotNull(e->base.exp);
        return visitExprWithArgsBase(e);
    }
    Expr* visitGetArrayLengthExpr(GetArrayLengthExpr* e)
    {
        e->arrayExpr = dispatchIfNotNull(e->arrayExpr);
        return e;
    }
    Expr* visitAddressOfExpr(AddressOfExpr* e)
    {
        e->arg = dispatchIfNotNull(e->arg);
        return e;
    }

    // --- Cast-like (additional) ---
    Expr* visitBuiltinCastExpr(BuiltinCastExpr* e)
    {
        e->base = dispatchIfNotNull(e->base);
        return e;
    }
    Expr* visitFloatBitCastExpr(FloatBitCastExpr* e)
    {
        e->value = dispatchIfNotNull(e->value);
        return e;
    }

    // --- SizeOf-like ---
    Expr* visitSizeOfLikeExpr(SizeOfLikeExpr* e)
    {
        e->value = dispatchIfNotNull(e->value);
        e->dataLayout = dispatchIfNotNull(e->dataLayout);
        return e;
    }

    // --- Pack queries ---
    Expr* visitPackQueryExpr(PackQueryExpr* e)
    {
        e->value = dispatchIfNotNull(e->value);
        return e;
    }

    Expr* visitShapePackTransformExpr(ShapePackTransformExpr* e)
    {
        for (auto& arg : e->args)
            arg = dispatchIfNotNull(arg);
        return e;
    }

    Expr* visitPackBranchTypeExpr(PackBranchTypeExpr* e)
    {
        e->packOperand.exp = dispatchIfNotNull(e->packOperand.exp);
        e->emptyType.exp = dispatchIfNotNull(e->emptyType.exp);
        e->nonEmptyType.exp = dispatchIfNotNull(e->nonEmptyType.exp);
        return e;
    }

    // --- Detach ---
    Expr* visitDetachExpr(DetachExpr* e)
    {
        e->inner = dispatchIfNotNull(e->inner);
        return e;
    }

    // --- Higher-order invocation (additional) ---
    Expr* visitDispatchKernelExpr(DispatchKernelExpr* e)
    {
        // DispatchKernelExpr inherits from HigherOrderInvokeExpr which has baseFunction
        e->baseFunction = dispatchIfNotNull(e->baseFunction);
        e->threadGroupSize = dispatchIfNotNull(e->threadGroupSize);
        e->dispatchSize = dispatchIfNotNull(e->dispatchSize);
        return e;
    }

    Expr* visitMakeGraphicsPipelineExpr(MakeGraphicsPipelineExpr* e)
    {
        e->baseFunction = dispatchIfNotNull(e->baseFunction);
        e->fragmentFunction = dispatchIfNotNull(e->fragmentFunction);
        e->settings = dispatchIfNotNull(e->settings);
        return e;
    }

    Expr* visitRayTraceExpr(RayTraceExpr* e)
    {
        e->baseFunction = dispatchIfNotNull(e->baseFunction);
        e->closestHitFunction = dispatchIfNotNull(e->closestHitFunction);
        e->missFunction = dispatchIfNotNull(e->missFunction);
        e->maxRecursionDepthExpr = dispatchIfNotNull(e->maxRecursionDepthExpr);
        return e;
    }
    Expr* visitRayPipelineCallExpr(RayPipelineCallExpr* e)
    {
        e->baseFunction = dispatchIfNotNull(e->baseFunction);
        e->anyHitFunction = dispatchIfNotNull(e->anyHitFunction);
        e->intersectionFunction = dispatchIfNotNull(e->intersectionFunction);
        e->payloadTypeExpr.exp = dispatchIfNotNull(e->payloadTypeExpr.exp);
        e->attributeTypeExpr.exp = dispatchIfNotNull(e->attributeTypeExpr.exp);
        e->pipeline = dispatchIfNotNull(e->pipeline);
        e->geometrySlot = dispatchIfNotNull(e->geometrySlot);
        e->raySlot = dispatchIfNotNull(e->raySlot);
        e->extent = dispatchIfNotNull(e->extent);
        e->maxRecursion = dispatchIfNotNull(e->maxRecursion);
        return e;
    }

    // --- Variable/Decl references ---
    // Note: VarExpr has originalExpr for language server only (not traversed)
    Expr* visitVarExpr(VarExpr* e) { return e; }

    // --- Type expressions ---
    Expr* visitSharedTypeExpr(SharedTypeExpr* e)
    {
        e->base.exp = dispatchIfNotNull(e->base.exp);
        return e;
    }
    Expr* visitAndTypeExpr(AndTypeExpr* e)
    {
        e->left.exp = dispatchIfNotNull(e->left.exp);
        e->right.exp = dispatchIfNotNull(e->right.exp);
        return e;
    }
    Expr* visitModifiedTypeExpr(ModifiedTypeExpr* e)
    {
        e->base.exp = dispatchIfNotNull(e->base.exp);
        return e;
    }
    Expr* visitFuncTypeExpr(FuncTypeExpr* e)
    {
        for (auto& param : e->parameters)
            param.exp = dispatchIfNotNull(param.exp);
        e->result.exp = dispatchIfNotNull(e->result.exp);
        return e;
    }
    Expr* visitTupleTypeExpr(TupleTypeExpr* e)
    {
        for (auto& member : e->members)
            member.exp = dispatchIfNotNull(member.exp);
        return e;
    }
    Expr* visitPointerTypeExpr(PointerTypeExpr* e)
    {
        e->base.exp = dispatchIfNotNull(e->base.exp);
        return e;
    }
};

//
// Statement Visitors
//

template<typename Derived, typename Result = void>
struct StmtVisitor
{
    Result dispatch(Stmt* stmt)
    {
        return ASTNodeDispatcher<Stmt, Result>::dispatch(
            stmt,
            [&](auto obj) { return _dispatchImpl(obj); });
    }

#if 0 // FIDDLE TEMPLATE:
    % SLANG_VISITOR_DISPATCH_RESULT_IMPL(Slang.Stmt)
    % SLANG_VISITOR_VISIT_RESULT_IMPL(Slang.Stmt)
#else // FIDDLE OUTPUT:
#define FIDDLE_GENERATED_OUTPUT_ID 8
#include "ast/slang-visitor.h.fiddle"
#endif // FIDDLE END
};

//
// Declaration Visitors
//

template<typename Derived, typename Result = void>
struct DeclVisitor
{
    Result dispatch(DeclBase* decl)
    {
        return ASTNodeDispatcher<DeclBase, Result>::dispatch(
            decl,
            [&](auto obj) { return _dispatchImpl(obj); });
    }

#if 0 // FIDDLE TEMPLATE:
    % SLANG_VISITOR_DISPATCH_RESULT_IMPL(Slang.DeclBase)
    % SLANG_VISITOR_VISIT_RESULT_IMPL(Slang.DeclBase)
#else // FIDDLE OUTPUT:
#define FIDDLE_GENERATED_OUTPUT_ID 9
#include "ast/slang-visitor.h.fiddle"
#endif // FIDDLE END
};

template<typename Derived, typename Arg>
struct DeclVisitorWithArg
{
    void dispatch(DeclBase* decl, Arg const& arg)
    {
        ASTNodeDispatcher<Expr, void>::dispatch(decl, [&](auto obj) { _dispatchImpl(obj, arg); });
    }

#if 0 // FIDDLE TEMPLATE:
    % SLANG_VISITOR_DISPATCH_ARG_IMPL(Slang.DeclBase)
    % SLANG_VISITOR_VISIT_ARG_IMPL(Slang.DeclBase)
#else // FIDDLE OUTPUT:
#define FIDDLE_GENERATED_OUTPUT_ID 10
#include "ast/slang-visitor.h.fiddle"
#endif // FIDDLE END
};


//
// Modifier Visitors
//

template<typename Derived, typename Result = void>
struct ModifierVisitor
{
    Result dispatch(Modifier* modifier)
    {
        return ASTNodeDispatcher<Modifier, Result>::dispatch(
            modifier,
            [&](auto obj) { return _dispatchImpl(obj); });
    }

#if 0 // FIDDLE TEMPLATE:
    % SLANG_VISITOR_DISPATCH_RESULT_IMPL(Slang.Modifier)
    % SLANG_VISITOR_VISIT_RESULT_IMPL(Slang.Modifier)
#else // FIDDLE OUTPUT:
#define FIDDLE_GENERATED_OUTPUT_ID 11
#include "ast/slang-visitor.h.fiddle"
#endif // FIDDLE END
};

//
// Val Visitors
//

template<typename Derived, typename Result = void, typename TypeResult = void>
struct ValVisitor : TypeVisitor<Derived, TypeResult>
{
    Result dispatch(Val* val)
    {
        return ASTNodeDispatcher<Val, Result>::dispatch(
            val,
            [&](auto obj) { return _dispatchImpl(obj); });
    }

#if 0 // FIDDLE TEMPLATE:
    % SLANG_VISITOR_DISPATCH_RESULT_IMPL(Slang.Val)
    % SLANG_VISITOR_VISIT_RESULT_IMPL(Slang.Val)
#else // FIDDLE OUTPUT:
#define FIDDLE_GENERATED_OUTPUT_ID 12
#include "ast/slang-visitor.h.fiddle"
#endif // FIDDLE END
};

/// A visitor with a handler for each concrete form of a condition clause.
template<typename Derived, typename Result = void>
struct ConditionClauseVisitor
{
    Result dispatch(ConditionClause* conditionClause)
    {
        SLANG_RELEASE_ASSERT(conditionClause);
        return ASTNodeDispatcher<ConditionClause, Result>::dispatch(
            conditionClause,
            [&](auto concreteCondition) { return _dispatchImpl(concreteCondition); });
    }

#if 0 // FIDDLE TEMPLATE:
    % SLANG_VISITOR_DISPATCH_RESULT_IMPL(Slang.ConditionClause)
#else // FIDDLE OUTPUT:
#define FIDDLE_GENERATED_OUTPUT_ID 13
#include "ast/slang-visitor.h.fiddle"
#endif // FIDDLE END
};

// Re-activate VS2017 warning settings
#ifdef _MSC_VER
#pragma warning(pop)
#endif
} // namespace Slang

#endif
