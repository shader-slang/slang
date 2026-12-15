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
/// - `IShape`, an interface type, and an aggregate of it such as `Optional<IShape>` or
///   `IShape[2]`, are of an unknown kind: a value of the type can wrap an object of a class that
///   implements `IShape`, and neither the type nor a type argument says whether it does.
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
/// reported for each specialization in which the storage holds a class reference. Storage of an
/// unknown kind may stay uninitialized as well, and is not checked, because no specialization
/// decides what it holds.
///
/// The enumerators are ordered so that the larger of two kinds describes a value that holds the
/// references of both. `Dependent` is the larger kind of `Tuple<IShape, T>`, because the part
/// of type `T` is the one that a specialization decides.
enum class HeldClassReferenceKind
{
    None,
    Unknown,
    Dependent,
    Optional,
    Required,
};

/// Return whether a value of a type of `kind` is known to hold a class reference, whether or not
/// the reference is wrapped in `Optional<>`, whatever the type arguments are and whatever objects
/// its interface types wrap.
inline bool isKnownToHoldClassReference(HeldClassReferenceKind kind)
{
    return kind >= HeldClassReferenceKind::Optional;
}

/// Remembers the kinds that `getHeldClassReferenceKind` has computed, for a caller that asks
/// about the same types many times.
struct HeldClassReferenceKindCache
{
    // The kind of a type depends on the fields of the structs that the type is made of, so a
    // cache is valid only when those declarations are checked. Lowering keeps a cache, because
    // it runs on a checked module. Semantic checking keeps none, because it can ask about a
    // struct while a field of the struct is still without its type.
    Dictionary<Type*, HeldClassReferenceKind> kinds;
};

/// Return the kind of class reference that a value of `type` holds, which is the largest kind
/// among the parts of the value: `Required` if the value holds both optional and required
/// references, and `Optional` for `Tuple<T, Optional<Counter>>`. The answer is looked up in
/// `cache`, and recorded there, if the caller passes one.
HeldClassReferenceKind getHeldClassReferenceKind(
    ASTBuilder* astBuilder,
    Type* type,
    HeldClassReferenceKindCache* cache = nullptr);

/// Return the struct declaration of `type` if a value of the type is a composite of the fields
/// of that struct, and a null reference otherwise. `Optional`, arrays and tuples are excluded:
/// the core module declares them as structs too, but a value of one of them holds what its type
/// arguments say, not fields.
DeclRef<StructDecl> getActualCompositeStructDecl(Type* type);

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
