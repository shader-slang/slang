// slang-check.h
#pragma once

// This file provides the public interface to the semantic
// checking infrastructure in `slang-check-*`.

#include "slang/ast/slang-syntax.h"

namespace Slang
{
class DiagnosticSink;
class EntryPoint;
class Linkage;
class Module;
class ShaderCompiler;
class ShaderLinkInfo;
class ShaderSymbol;

class TranslationUnitRequest;

constexpr UInt kMaxTypeNestingDepth = 128;

bool isGlobalShaderParameter(VarDeclBase* decl);
bool isFromCoreModule(Decl* decl);

void registerBuiltinDecl(SharedASTBuilder* sharedASTBuilder, Decl* decl);
void registerBuiltinDecl(ASTBuilder* astBuilder, Decl* decl);

void registerBuiltinDecls(Session* session, Decl* decl);

void collectBuiltinDeclsThatNeedRegistration(ModuleDecl* moduleDecl, List<Decl*>& outDecls);

Type* unwrapArrayType(Type* type);
Type* unwrapModifiedType(Type* type);

/// Return whether a value of `type` holds a class reference: the type is a class, or an array,
/// tuple or struct with an element or instance field that holds one. A class reference is never
/// null, so such a value has no default and must be initialized explicitly. Consider
/// `struct Holder { Counter counter; }` with `class Counter`: `Holder h;` without an initializer
/// would leave `h.counter` referring to no object. An `Optional<Counter>` does not hold a class
/// reference in this sense, because `none` is a valid value of it.
bool doesTypeHoldClassReference(ASTBuilder* astBuilder, Type* type);

OrderedDictionary<GenericTypeParamDeclBase*, List<Type*>> getCanonicalGenericConstraints(
    ASTBuilder* builder,
    DeclRef<ContainerDecl> genericDecl);
OrderedDictionary<Type*, List<Type*>> getCanonicalGenericConstraints2(
    ASTBuilder* builder,
    DeclRef<ContainerDecl> genericDecl);

// General utility function to collect all referenced declarations from a syntax node
void collectReferencedDecls(SemanticsVisitor* context, NodeBase* node, HashSet<Decl*>& outDecls);

void registerAssociatedMethods(SemanticsVisitor* context, DeclRef<Decl> declRef);
} // namespace Slang
