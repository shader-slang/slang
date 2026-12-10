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

/// Describes the class references that a value of some type holds by value. A type holds a class
/// reference if it is a class or an `Optional` of a type that holds one, or an array, tuple or
/// struct with an element or instance field that holds one. Consider `class Counter`:
///
/// - `int` and `int[2]` hold no class reference.
/// - `T`, `T[2]` and `struct Box<T> { T item; }` in a generic hold a class reference only for
///   some type arguments: a required one when `T` is `Counter`, and none when `T` is `int`. The
///   same goes for an associated type and for `This` in an interface.
/// - `Optional<Counter>` and `Optional<Counter>[2]` hold only optional references. `none` is a
///   value of an optional reference, so such a type has a default value.
/// - `Counter`, `Counter[2]` and `struct Holder { Counter counter; }` hold a required reference:
///   one that always refers to an object. Only `new` creates that object, so such a type has no
///   zero or synthesized default value; storage of the type is initialized by an initializer or
///   by an explicit constructor, such as a default constructor of `Holder` that assigns
///   `counter`.
///
/// Storage of a type that holds an optional or a required reference is never read while it is
/// uninitialized, because uninitialized storage is neither `none` nor a reference to an object.
/// A global or a `static` variable of such a type needs an initializer. A local variable may be
/// declared without one, as in `Counter counter;` or `T result;`:
/// `checkClassReferenceInitialization` reports where a function reads the variable before
/// assigning it, and for storage of a dependent type it records the read, which is then
/// reported for each specialization in which the storage holds a class reference.
///
/// The enumerators are ordered so that the larger of two kinds describes a value that holds the
/// references of both.
enum class HeldClassReferenceKind
{
    None,
    Dependent,
    Optional,
    Required,
};

/// Return the kind of class reference that a value of `type` holds, which is the largest kind
/// among the parts of the value: `Required` if the value holds both optional and required
/// references, and `Optional` for `Tuple<T, Optional<Counter>>`.
HeldClassReferenceKind getHeldClassReferenceKind(ASTBuilder* astBuilder, Type* type);

/// Return the declaration of `type` if a value of the type is made of the fields of a struct,
/// and a null reference otherwise. The core module declares `Optional`, arrays and tuples as
/// structs too, but a value of one of them holds what its type arguments say, not fields.
DeclRef<StructDecl> getStructDeclOfFieldwiseType(Type* type);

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
