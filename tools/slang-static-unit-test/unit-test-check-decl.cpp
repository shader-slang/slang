// unit-test-check-decl.cpp
//
// Tests that inspect the AST produced by the semantic checker.
//
// A `.slang` end-to-end test can only observe what the compiler reports or
// emits: diagnostics, and generated target code. It cannot look at the checked
// AST itself. So a claim like "the checker resolves each struct field to a type
// and preserves declaration order" is only indirectly testable there — you have
// to find some generated output whose shape happens to depend on it.
//
// Running in-process, a unit test can compile a module with the frontend only
// (no target code generation) and then walk the resulting `ModuleDecl`
// directly.

#include "slang/ast/slang-ast-builder.h"
#include "slang/ast/slang-syntax.h"
#include "slang/semantic-checking/slang-check-impl.h"
#include "slang/slang-mangle.h"
#include "slang/slang-module.h"
#include "static-unit-test-env.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

namespace
{

/// Find the first direct member of `containerDecl` of type `T` whose name matches.
template<typename T>
T* findMemberDecl(ContainerDecl* containerDecl, const char* name)
{
    for (auto member : containerDecl->getDirectMemberDecls())
    {
        auto decl = as<T>(member);
        if (!decl || !decl->getName())
            continue;
        if (decl->getName()->text == name)
            return decl;
    }
    return nullptr;
}

/// Find the first direct inheritance declaration in `containerDecl`.
InheritanceDecl* findInheritanceDecl(ContainerDecl* containerDecl)
{
    for (auto member : containerDecl->getDirectMemberDecls())
    {
        if (auto inheritanceDecl = as<InheritanceDecl>(member))
            return inheritanceDecl;
    }
    return nullptr;
}

/// Return whether `candidate` is a direct member of `containerDecl`.
bool isDirectMember(ContainerDecl* containerDecl, Decl* candidate)
{
    for (auto member : containerDecl->getDirectMemberDecls())
    {
        if (member == candidate)
            return true;
    }
    return false;
}

} // namespace

// The checker produces a `ModuleDecl` whose direct members are the declarations
// written in the source.
SLANG_UNIT_TEST(checkedModuleExposesTopLevelDeclarations, NoRenderApi)
{
    StaticUnitTestEnv env(unitTestContext);

    String diagnostics;
    Module* module = env.checkModuleFromSource(
        "checkedModuleExposesTopLevelDeclarations",
        "struct Point { float x; float y; }\n"
        "int addOne(int value) { return value + 1; }\n",
        &diagnostics);
    SLANG_CHECK_ABORT(module != nullptr);

    ModuleDecl* moduleDecl = module->getModuleDecl();
    SLANG_CHECK_ABORT(moduleDecl != nullptr);

    SLANG_CHECK(findMemberDecl<StructDecl>(moduleDecl, "Point") != nullptr);
    SLANG_CHECK(findMemberDecl<FuncDecl>(moduleDecl, "addOne") != nullptr);
}

// Struct fields keep their source order and each is resolved to a type. Field
// order is observable in memory layout, so a checker that reordered members
// would corrupt any buffer written by a host application.
SLANG_UNIT_TEST(checkedStructPreservesFieldOrderAndTypes, NoRenderApi)
{
    StaticUnitTestEnv env(unitTestContext);

    Module* module = env.checkModuleFromSource(
        "checkedStructPreservesFieldOrderAndTypes",
        "struct Mixed { float first; int second; float third; }\n");
    SLANG_CHECK_ABORT(module != nullptr);

    StructDecl* structDecl = findMemberDecl<StructDecl>(module->getModuleDecl(), "Mixed");
    SLANG_CHECK_ABORT(structDecl != nullptr);

    ASTBuilder* astBuilder = env.getASTBuilder();
    Type* floatType = astBuilder->getFloatType();
    Type* intType = astBuilder->getIntType();

    List<String> fieldNames;
    List<Type*> fieldTypes;
    for (auto field : structDecl->getDirectMemberDeclsOfType<VarDecl>())
    {
        // Every field must have been resolved to a type by the checker; a null
        // type here means checking silently left the declaration incomplete.
        SLANG_CHECK_ABORT(field->getType() != nullptr);
        fieldTypes.add(field->getType());
        if (field->getName())
            fieldNames.add(field->getName()->text);
    }

    SLANG_CHECK_ABORT(fieldNames.getCount() == 3);
    SLANG_CHECK(fieldNames[0] == "first");
    SLANG_CHECK(fieldNames[1] == "second");
    SLANG_CHECK(fieldNames[2] == "third");

    // The declared types must survive checking in the same order. Asserting the
    // resolved types, rather than only that they are non-null, is what catches a
    // checker that pairs a field with the wrong declaration.
    SLANG_CHECK_ABORT(fieldTypes.getCount() == 3);
    SLANG_CHECK(fieldTypes[0]->equals(floatType));
    SLANG_CHECK(fieldTypes[1]->equals(intType));
    SLANG_CHECK(fieldTypes[2]->equals(floatType));
}

// Box<Counter> holds a required reference just like Direct. Reading the type
// from the field declaration alone would see T in every Box. Lowering walks
// the fields again and can still mark item correctly, so check the aggregate
// type here before relying on its IR decorations.
SLANG_UNIT_TEST(classReferenceKindUsesSubstitutedFieldTypes, NoRenderApi)
{
    StaticUnitTestEnv env(unitTestContext);
    auto module = env.checkModuleFromSource(
        "classReferenceKindUsesSubstitutedFieldTypes",
        "// A Counter field requires an initialized reference.\n"
        "class Counter { int value; __init(int n) { value = n; } }\n"
        "// Direct declares the reference without generic substitution.\n"
        "struct Direct { Counter item; }\n"
        "// The type argument determines whether item holds a reference.\n"
        "struct Box<T> { T item; }\n"
        "void inspect(Direct direct, Box<Counter> concrete, Box<int> scalar,\n"
        "             Box<Optional<Counter>> maybe) {}\n");
    SLANG_CHECK_ABORT(module != nullptr);

    auto inspect = findMemberDecl<FuncDecl>(module->getModuleDecl(), "inspect");
    SLANG_CHECK_ABORT(inspect != nullptr);
    auto direct = findMemberDecl<ParamDecl>(inspect, "direct");
    auto concrete = findMemberDecl<ParamDecl>(inspect, "concrete");
    auto scalar = findMemberDecl<ParamDecl>(inspect, "scalar");
    auto maybe = findMemberDecl<ParamDecl>(inspect, "maybe");
    SLANG_CHECK_ABORT(direct && concrete && scalar && maybe);
    SLANG_CHECK_ABORT(
        direct->getType() && concrete->getType() && scalar->getType() && maybe->getType());

    using Kind = HeldClassReferenceKind;
    auto builder = env.getASTBuilder();
    SLANG_CHECK(getHeldClassReferenceKind(builder, direct->getType()) == Kind::Required);
    SLANG_CHECK(getHeldClassReferenceKind(builder, concrete->getType()) == Kind::Required);
    SLANG_CHECK(getHeldClassReferenceKind(builder, scalar->getType()) == Kind::None);
    SLANG_CHECK(getHeldClassReferenceKind(builder, maybe->getType()) == Kind::Optional);

    // Lowering reuses a cache across the module. The kind of a concrete
    // instantiation must be independent of which one was queried first.
    HeldClassReferenceKindCache scalarFirst;
    SLANG_CHECK(getHeldClassReferenceKind(builder, scalar->getType(), &scalarFirst) == Kind::None);
    SLANG_CHECK(
        getHeldClassReferenceKind(builder, concrete->getType(), &scalarFirst) == Kind::Required);

    HeldClassReferenceKindCache classFirst;
    SLANG_CHECK(
        getHeldClassReferenceKind(builder, concrete->getType(), &classFirst) == Kind::Required);
    SLANG_CHECK(getHeldClassReferenceKind(builder, scalar->getType(), &classFirst) == Kind::None);
}

// Visiting Counter through Optional first must leave the required reference
// visible when the same walk reaches the direct Counter field.
SLANG_UNIT_TEST(requiredClassReferenceSurvivesOptionalSibling, NoRenderApi)
{
    StaticUnitTestEnv env(unitTestContext);
    auto module = env.checkModuleFromSource(
        "requiredClassReferenceSurvivesOptionalSibling",
        "// A Counter field requires an initialized reference.\n"
        "class Counter { int value; __init(int n) { value = n; } }\n"
        "// Either field order must retain the required reference beside the optional one.\n"
        "struct Pair<A, B> { A first; B second; }\n"
        "void inspect(Pair<Optional<Counter>, Counter> optionalFirst,\n"
        "             Pair<Counter, Optional<Counter>> requiredFirst) {}\n");
    SLANG_CHECK_ABORT(module != nullptr);

    auto inspect = findMemberDecl<FuncDecl>(module->getModuleDecl(), "inspect");
    SLANG_CHECK_ABORT(inspect != nullptr);
    auto optionalFirst = findMemberDecl<ParamDecl>(inspect, "optionalFirst");
    auto requiredFirst = findMemberDecl<ParamDecl>(inspect, "requiredFirst");
    SLANG_CHECK_ABORT(optionalFirst && requiredFirst);
    SLANG_CHECK_ABORT(optionalFirst->getType() && requiredFirst->getType());

    auto builder = env.getASTBuilder();
    using Kind = HeldClassReferenceKind;
    SLANG_CHECK(getHeldClassReferenceKind(builder, optionalFirst->getType()) == Kind::Required);
    SLANG_CHECK(getHeldClassReferenceKind(builder, requiredFirst->getType()) == Kind::Required);
}

// A checked declaration can be mangled, and overloads that differ only in
// parameter types receive different mangled names. Mangling is what keeps
// overloads distinct across separately-compiled modules, so a collision here
// would let one overload satisfy a reference to the other.
SLANG_UNIT_TEST(checkedOverloadsMangleDistinctly, NoRenderApi)
{
    StaticUnitTestEnv env(unitTestContext);

    Module* module = env.checkModuleFromSource(
        "checkedOverloadsMangleDistinctly",
        "int overloaded(int value) { return value; }\n"
        "float overloaded(float value) { return value; }\n");
    SLANG_CHECK_ABORT(module != nullptr);

    ModuleDecl* moduleDecl = module->getModuleDecl();
    List<String> mangledNames;
    for (auto member : moduleDecl->getDirectMemberDecls())
    {
        auto funcDecl = as<FuncDecl>(member);
        if (!funcDecl || !funcDecl->getName())
            continue;
        if (funcDecl->getName()->text != "overloaded")
            continue;
        mangledNames.add(getMangledName(env.getASTBuilder(), funcDecl));
    }

    SLANG_CHECK_ABORT(mangledNames.getCount() == 2);
    SLANG_CHECK(mangledNames[0].getLength() > 0);
    SLANG_CHECK(mangledNames[0] != mangledNames[1]);
}

// A generic forwarding witness is intentionally left out of its parent's member list so ordinary
// lookup cannot expose it. The synthesized-declaration registry is the only whole-module path that
// advances both its outer generic signature and inner function through the normal semantic phases
// to `CapabilityChecked`.
SLANG_UNIT_TEST(detachedGenericWitnessReachesFinalCheckState, NoRenderApi)
{
    StaticUnitTestEnv env(unitTestContext);

    String diagnostics;
    Module* module = env.checkModuleFromSource(
        "detachedGenericWitnessReachesFinalCheckState",
        "interface IBase {}\n"
        "interface IDerived : IBase {}\n"
        "interface IRequirement { int transform<T : IDerived>(T value); }\n"
        "struct Implementation : IRequirement\n"
        "{\n"
        "    int transform<T : IBase>(T value) { return 0; }\n"
        "}\n",
        &diagnostics);
    SLANG_CHECK_ABORT(module != nullptr);

    auto moduleDecl = module->getModuleDecl();
    auto interfaceDecl = findMemberDecl<InterfaceDecl>(moduleDecl, "IRequirement");
    auto implementationDecl = findMemberDecl<StructDecl>(moduleDecl, "Implementation");
    SLANG_CHECK_ABORT(interfaceDecl != nullptr);
    SLANG_CHECK_ABORT(implementationDecl != nullptr);

    auto requiredGenericDecl = findMemberDecl<GenericDecl>(interfaceDecl, "transform");
    auto inheritanceDecl = findInheritanceDecl(implementationDecl);
    SLANG_CHECK_ABORT(requiredGenericDecl != nullptr);
    auto requirementDecl = as<FuncDecl>(requiredGenericDecl->inner);
    SLANG_CHECK_ABORT(requirementDecl != nullptr);
    SLANG_CHECK_ABORT(inheritanceDecl != nullptr);
    SLANG_CHECK_ABORT(inheritanceDecl->witnessTable != nullptr);

    RequirementWitness witness;
    SLANG_CHECK_ABORT(inheritanceDecl->witnessTable->tryGetRequirementWitness(
        InterfaceRequirementKey(requirementDecl),
        witness));
    SLANG_CHECK_ABORT(witness.getFlavor() == RequirementWitness::Flavor::declRef);

    auto synthesizedDecl = witness.getDeclRef().getDecl();
    SLANG_CHECK_ABORT(synthesizedDecl != nullptr);
    auto synthesizedGenericDecl = as<GenericDecl>(synthesizedDecl->parentDecl);
    SLANG_CHECK_ABORT(synthesizedGenericDecl != nullptr);
    SLANG_CHECK(synthesizedGenericDecl->parentDecl == implementationDecl);
    SLANG_CHECK(!isDirectMember(implementationDecl, synthesizedGenericDecl));
    SLANG_CHECK(synthesizedGenericDecl->isChecked(DeclCheckState::CapabilityChecked));
    SLANG_CHECK(synthesizedDecl->isChecked(DeclCheckState::CapabilityChecked));
}

// Registration is idempotent and persistent across phase drains. A root published after an early
// drain must catch up in the next drain, while a speculative candidate that is never published
// must remain untouched.
SLANG_UNIT_TEST(synthesizedDeclarationRegistryPersistsAcrossPhases, NoRenderApi)
{
    StaticUnitTestEnv env(unitTestContext);

    Module* module = env.checkModuleFromSource(
        "synthesizedDeclarationRegistryPersistsAcrossPhases",
        "int anchor() { return 0; }\n");
    SLANG_CHECK_ABORT(module != nullptr);

    SharedSemanticsContext shared(module->getLinkage(), module, nullptr);
    SemanticsVisitor visitor(&shared);
    auto astBuilder = env.getASTBuilder();
    auto moduleDecl = module->getModuleDecl();

    auto earlyRoot = astBuilder->create<EmptyDecl>();
    earlyRoot->parentDecl = moduleDecl;
    auto lateRoot = astBuilder->create<EmptyDecl>();
    lateRoot->parentDecl = moduleDecl;
    auto rejectedCandidate = astBuilder->create<EmptyDecl>();
    rejectedCandidate->parentDecl = moduleDecl;

    shared.registerSynthesizedDeclRoot(earlyRoot);
    shared.registerSynthesizedDeclRoot(earlyRoot);
    visitor.ensureRegisteredSynthesizedDecls(DeclCheckState::ReadyForLookup);

    SLANG_CHECK(earlyRoot->isChecked(DeclCheckState::ReadyForLookup));
    SLANG_CHECK(lateRoot->checkState.getState() == DeclCheckState::Unchecked);
    SLANG_CHECK(rejectedCandidate->checkState.getState() == DeclCheckState::Unchecked);

    shared.registerSynthesizedDeclRoot(lateRoot);
    shared.registerSynthesizedDeclRoot(lateRoot);
    visitor.ensureRegisteredSynthesizedDecls(DeclCheckState::DefinitionChecked);

    SLANG_CHECK(earlyRoot->isChecked(DeclCheckState::DefinitionChecked));
    SLANG_CHECK(lateRoot->isChecked(DeclCheckState::DefinitionChecked));
    SLANG_CHECK(rejectedCandidate->checkState.getState() == DeclCheckState::Unchecked);

    visitor.ensureRegisteredSynthesizedDecls(DeclCheckState::CapabilityChecked);

    SLANG_CHECK(earlyRoot->isChecked(DeclCheckState::CapabilityChecked));
    SLANG_CHECK(lateRoot->isChecked(DeclCheckState::CapabilityChecked));
    SLANG_CHECK(rejectedCandidate->checkState.getState() == DeclCheckState::Unchecked);
    SLANG_CHECK(shared.getSynthesizedDeclRootCount() == 2);
    SLANG_CHECK(shared.getSynthesizedDeclRoot(0) == earlyRoot);
    SLANG_CHECK(shared.getSynthesizedDeclRoot(1) == lateRoot);
}

// A registry drain must keep consuming roots appended by declarations it checks. This fixture
// registers a detached struct whose property conformance resolves storage through a transparent
// member and synthesizes another detached declaration. One drain must complete both roots.
SLANG_UNIT_TEST(synthesizedDeclarationRegistryDrainsNewRoots, NoRenderApi)
{
    StaticUnitTestEnv env(unitTestContext);

    Module* module = env.checkModuleFromSource(
        "synthesizedDeclarationRegistryDrainsNewRoots",
        "interface IStoredValue { property int value { get; set; } }\n"
        "struct StoredValue { int value; }\n");
    SLANG_CHECK_ABORT(module != nullptr);

    auto astBuilder = env.getASTBuilder();
    auto moduleDecl = module->getModuleDecl();
    auto interfaceDecl = findMemberDecl<InterfaceDecl>(moduleDecl, "IStoredValue");
    auto storedValueDecl = findMemberDecl<StructDecl>(moduleDecl, "StoredValue");
    SLANG_CHECK_ABORT(interfaceDecl != nullptr);
    SLANG_CHECK_ABORT(storedValueDecl != nullptr);

    auto synthesizedStruct = astBuilder->create<StructDecl>();
    synthesizedStruct->nameAndLoc.name = astBuilder->getNamePool()->getName("SynthesizedStorage");
    synthesizedStruct->parentDecl = moduleDecl;
    synthesizedStruct->ownedScope = astBuilder->create<Scope>();
    synthesizedStruct->ownedScope->containerDecl = synthesizedStruct;
    synthesizedStruct->ownedScope->parent = moduleDecl->ownedScope;

    auto inheritanceDecl = astBuilder->create<InheritanceDecl>();
    inheritanceDecl->base.type = DeclRefType::create(astBuilder, makeDeclRef(interfaceDecl));
    synthesizedStruct->addMember(inheritanceDecl);

    auto storageDecl = astBuilder->create<VarDecl>();
    storageDecl->nameAndLoc.name = astBuilder->getNamePool()->getName("storage");
    storageDecl->type.type = DeclRefType::create(astBuilder, makeDeclRef(storedValueDecl));
    addModifier(storageDecl, astBuilder->create<TransparentModifier>());
    synthesizedStruct->addMember(storageDecl);

    DiagnosticSink sink(module->getLinkage()->getSourceManager(), nullptr);
    SharedSemanticsContext shared(module->getLinkage(), module, &sink);
    SemanticsVisitor visitor(&shared);
    shared.registerSynthesizedDeclRoot(synthesizedStruct);
    SLANG_CHECK_ABORT(shared.getSynthesizedDeclRootCount() == 1);

    // This is the exact phase that synthesizes and registers the property. Stopping here excludes
    // later conformance-table traversal as a second path that could advance the new root.
    visitor.ensureRegisteredSynthesizedDecls(DeclCheckState::ReadyForConformances);

    SLANG_CHECK_ABORT(shared.getSynthesizedDeclRootCount() == 2);
    auto synthesizedProperty = shared.getSynthesizedDeclRoot(1);
    SLANG_CHECK_ABORT(as<PropertyDecl>(synthesizedProperty) != nullptr);
    SLANG_CHECK(synthesizedProperty->parentDecl == synthesizedStruct);
    SLANG_CHECK(!isDirectMember(synthesizedStruct, synthesizedProperty));
    SLANG_CHECK(synthesizedStruct->checkState.getState() == DeclCheckState::ReadyForConformances);
    SLANG_CHECK(synthesizedProperty->checkState.getState() == DeclCheckState::ReadyForConformances);
    SLANG_CHECK(sink.getErrorCount() == 0);
}

// Moving mangling to the checked effective `this` parameter information must not change the
// established names. In particular, only explicitly `[mutating]` and `[__ref]` ordinary methods
// had mode suffixes; a borrowed method, a setter's writable default, and a direct function-type
// declaration did not.
SLANG_UNIT_TEST(checkedEffectiveThisManglingPreservesLegacySuffixes, NoRenderApi)
{
    StaticUnitTestEnv env(unitTestContext);

    String diagnostics;
    Module* module = env.checkModuleFromSource(
        "checkedEffectiveThisManglingPreservesLegacySuffixes",
        "struct Receiver\n"
        "{\n"
        "    [constref] int ordinaryBorrow(int value) { return value; }\n"
        "    [mutating] int ordinaryMutating(int value) { return value; }\n"
        "    [__ref] int ordinaryRef(int value) { return value; }\n"
        "    [NoDiffThis] static int staticNoDiffThis(int value) { return value; }\n"
        "    property int item { get { return 0; } set {} }\n"
        "}\n"
        "[__NonCopyableType]\n"
        "struct NonCopyableReceiver\n"
        "{\n"
        "    int defaultBorrow() { return 0; }\n"
        "}\n"
        "interface DirectRequirement\n"
        "{\n"
        "    [constref] __associatedfunc functype(int) -> int directBorrow;\n"
        "    [mutating] __associatedfunc functype(int) -> int directMutating;\n"
        "    [__ref] __associatedfunc functype(int) -> int directRef;\n"
        "}\n"
        "[NoDiffThis] int freeNoDiffThis(int value) { return value; }\n",
        &diagnostics);
    SLANG_CHECK_ABORT(module != nullptr);

    auto moduleDecl = module->getModuleDecl();
    auto receiverDecl = findMemberDecl<StructDecl>(moduleDecl, "Receiver");
    auto nonCopyableReceiverDecl = findMemberDecl<StructDecl>(moduleDecl, "NonCopyableReceiver");
    auto interfaceDecl = findMemberDecl<InterfaceDecl>(moduleDecl, "DirectRequirement");
    auto freeNoDiffThis = findMemberDecl<FuncDecl>(moduleDecl, "freeNoDiffThis");
    SLANG_CHECK_ABORT(receiverDecl != nullptr);
    SLANG_CHECK_ABORT(nonCopyableReceiverDecl != nullptr);
    SLANG_CHECK_ABORT(interfaceDecl != nullptr);
    SLANG_CHECK_ABORT(freeNoDiffThis != nullptr);

    auto ordinaryBorrow = findMemberDecl<FuncDecl>(receiverDecl, "ordinaryBorrow");
    auto ordinaryMutating = findMemberDecl<FuncDecl>(receiverDecl, "ordinaryMutating");
    auto ordinaryRef = findMemberDecl<FuncDecl>(receiverDecl, "ordinaryRef");
    auto staticNoDiffThis = findMemberDecl<FuncDecl>(receiverDecl, "staticNoDiffThis");
    auto propertyDecl = findMemberDecl<PropertyDecl>(receiverDecl, "item");
    auto defaultBorrow = findMemberDecl<FuncDecl>(nonCopyableReceiverDecl, "defaultBorrow");
    auto directBorrow = findMemberDecl<FuncDecl>(interfaceDecl, "directBorrow");
    auto directMutating = findMemberDecl<FuncDecl>(interfaceDecl, "directMutating");
    auto directRef = findMemberDecl<FuncDecl>(interfaceDecl, "directRef");
    SLANG_CHECK_ABORT(ordinaryBorrow != nullptr);
    SLANG_CHECK_ABORT(ordinaryMutating != nullptr);
    SLANG_CHECK_ABORT(ordinaryRef != nullptr);
    SLANG_CHECK_ABORT(staticNoDiffThis != nullptr);
    SLANG_CHECK_ABORT(propertyDecl != nullptr);
    SLANG_CHECK_ABORT(defaultBorrow != nullptr);
    SLANG_CHECK_ABORT(directBorrow != nullptr);
    SLANG_CHECK_ABORT(directMutating != nullptr);
    SLANG_CHECK_ABORT(directRef != nullptr);

    SetterDecl* setterDecl = nullptr;
    for (auto member : propertyDecl->getDirectMemberDecls())
    {
        if (auto setter = as<SetterDecl>(member))
        {
            setterDecl = setter;
            break;
        }
    }
    SLANG_CHECK_ABORT(setterDecl != nullptr);

    auto astBuilder = env.getASTBuilder();
    SLANG_CHECK(getMangledName(astBuilder, freeNoDiffThis).endsWith("n"));
    SLANG_CHECK(getMangledName(astBuilder, ordinaryBorrow).endsWith("ii"));
    SLANG_CHECK(getMangledName(astBuilder, ordinaryMutating).endsWith("m"));
    SLANG_CHECK(getMangledName(astBuilder, ordinaryRef).endsWith("r"));
    SLANG_CHECK(getMangledName(astBuilder, staticNoDiffThis).endsWith("n"));
    SLANG_CHECK(!getMangledName(astBuilder, setterDecl).endsWith("m"));
    SLANG_CHECK(!getMangledName(astBuilder, defaultBorrow).endsWith("c"));
    SLANG_CHECK(getMangledName(astBuilder, directBorrow).endsWith("B"));
    SLANG_CHECK(getMangledName(astBuilder, directMutating).endsWith("B"));
    SLANG_CHECK(getMangledName(astBuilder, directRef).endsWith("B"));
}

// Synthesized witness wrappers use the checked effective `this` parameter mode as part of their
// internal symbol identity. This keeps wrappers with different calling conventions distinct when
// linking coalesces declarations with the same mangled name.
SLANG_UNIT_TEST(synthesizedEffectiveThisManglingEncodesMode, NoRenderApi)
{
    StaticUnitTestEnv env(unitTestContext);

    String diagnostics;
    Module* module = env.checkModuleFromSource(
        "synthesizedEffectiveThisManglingEncodesMode",
        "struct Receiver { int method() { return 0; } }\n",
        &diagnostics);
    SLANG_CHECK_ABORT(module != nullptr);

    auto receiverDecl = findMemberDecl<StructDecl>(module->getModuleDecl(), "Receiver");
    SLANG_CHECK_ABORT(receiverDecl != nullptr);
    auto methodDecl = findMemberDecl<FuncDecl>(receiverDecl, "method");
    SLANG_CHECK_ABORT(methodDecl != nullptr);
    auto thisParamInfo = methodDecl->findModifier<ThisParamInfoAttribute>();
    SLANG_CHECK_ABORT(thisParamInfo != nullptr);

    auto astBuilder = env.getASTBuilder();
    auto legacyName = getMangledName(astBuilder, methodDecl);
    auto synthesizedMode = astBuilder->create<SynthesizedParamPassingModeModifier>();
    addModifier(methodDecl, synthesizedMode);

    struct ModeCase
    {
        ParamPassingMode mode;
        char const* suffix;
    };
    ModeCase cases[] = {
        {ParamPassingMode::In, "ti_"},
        {ParamPassingMode::Out, "to_"},
        {ParamPassingMode::BorrowInOut, "tio_"},
        {ParamPassingMode::BorrowIn, "tc_"},
        {ParamPassingMode::RefReadWrite, "tr_"},
    };

    List<String> mangledNames;
    for (auto modeCase : cases)
    {
        synthesizedMode->mode = modeCase.mode;
        thisParamInfo->info.mode = modeCase.mode;
        auto mangledName = getMangledName(astBuilder, methodDecl);
        SLANG_CHECK(mangledName.endsWith(modeCase.suffix));
        SLANG_CHECK(mangledName != legacyName);
        for (auto previousName : mangledNames)
            SLANG_CHECK(mangledName != previousName);
        mangledNames.add(mangledName);
    }
}

// `ParamInfo` and a type carrying a parameter-passing-mode wrapper are two encodings of the same
// information. The wrapper represents only the mode; semantic modifiers such as `no_diff` remain
// part of the value type in both directions.
SLANG_UNIT_TEST(paramInfoWrappedTypeRoundTrips, NoRenderApi)
{
    StaticUnitTestEnv env(unitTestContext);
    auto astBuilder = env.getASTBuilder();
    auto noDiffIntType =
        astBuilder->getModifiedType(astBuilder->getIntType(), astBuilder->getNoDiffModifierVal());

    ParamPassingMode modes[] = {
        ParamPassingMode::In,
        ParamPassingMode::Out,
        ParamPassingMode::BorrowInOut,
        ParamPassingMode::BorrowIn,
        ParamPassingMode::RefReadWrite,
        ParamPassingMode::RefReadOnly,
        ParamPassingMode::RefWriteOnly,
    };
    for (auto mode : modes)
    {
        ParamInfo original;
        original.type = noDiffIntType;
        original.mode = mode;

        auto wrappedType = getParamTypeWithModeWrapper(astBuilder, original);
        auto decoded = getParamInfoFromTypeWithModeWrapper(wrappedType);

        SLANG_CHECK(decoded.mode == original.mode);
        SLANG_CHECK(decoded.type->equals(original.type));
        SLANG_CHECK(doesTypeHaveNoDiffModifier(decoded.type));
    }
}

// Source that fails to check reports a diagnostic rather than returning a
// module. This pins the contract the other tests here depend on: a non-null
// module means checking actually succeeded.
SLANG_UNIT_TEST(checkedModuleReportsDiagnosticOnInvalidSource, NoRenderApi)
{
    StaticUnitTestEnv env(unitTestContext);

    String diagnostics;
    Module* module = env.checkModuleFromSource(
        "checkedModuleReportsDiagnosticOnInvalidSource",
        "int broken() { return undefinedIdentifier; }\n",
        &diagnostics);

    SLANG_CHECK(module == nullptr);
    SLANG_CHECK(diagnostics.getLength() > 0);
}
