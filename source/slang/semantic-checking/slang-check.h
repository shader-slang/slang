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
/// - `T`, `T.Element`, `IShape` and `This` stand for a type that only specialization determines,
///   and a class can take its place. Such a type, and an aggregate such as `Optional<T>` or
///   `T[2]`, holds no class reference that is known here, but can hold one after specialization.
/// - `Optional<Counter>` and `Optional<Counter>[2]` hold only optional references. `none` is a
///   value of an optional reference, so such a type has a default value.
/// - `Counter`, `Counter[2]` and `struct Holder { Counter counter; }` hold a required reference:
///   one that always refers to an object. Only `new` creates that object, so such a type has no
///   zero or synthesized default value; storage of the type is initialized by an initializer or
///   by an explicit constructor, such as a default constructor of `Holder` that assigns
///   `counter`.
///
/// Storage of a type that holds either kind is never left uninitialized, because uninitialized
/// storage is neither `none` nor a reference to an object: `Counter counters[2];` and
/// `Optional<Counter> counters[2];` both need an initializer.
///
/// The enumerators are ordered so that the larger of two kinds describes a value that holds the
/// references of both.
enum class HeldClassReferenceKind
{
    None,
    PossibleAfterSpecialization,
    Optional,
    Required,
};

/// Return whether a value of a type of `kind` is known to hold a class reference, optional or
/// required, without regard to what specialization puts in the place of a generic parameter.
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

/// Return the kind of class reference that a value of `type` holds, which is `Required` if the
/// value holds both optional and required references. The answer is looked up in `cache`, and
/// recorded there, if the caller passes one.
HeldClassReferenceKind getHeldClassReferenceKind(
    ASTBuilder* astBuilder,
    Type* type,
    HeldClassReferenceKindCache* cache = nullptr);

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
