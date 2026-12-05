// unit-test-reflection-ast-builder-scope.cpp

#include "slang-com-ptr.h"
#include "slang.h"
#include "unit-test/slang-unit-test.h"

#include <thread>
#include <utility>

using namespace Slang;

// Run `fn` on a brand-new OS thread whose thread-local `gCurrentASTBuilder` starts as null so each
// query under test is isolated without relying on a prior call restoring TLS.
template<typename Fn>
static void runOnFreshThread(Fn&& fn)
{
    std::thread worker(std::forward<Fn>(fn));
    worker.join();
}

static String getReflectedTypeFullName(slang::TypeReflection* type)
{
    ComPtr<ISlangBlob> blob;
    SLANG_CHECK_ABORT(type != nullptr);
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(type->getFullName(blob.writeRef())));
    SLANG_CHECK_ABORT(blob != nullptr);
    return String((const char*)blob->getBufferPointer());
}

// `ProgramLayout::isSubType` routes into `ComponentType::isSubType`, which invokes
// `SemanticsVisitor::isSubtype`. Applying a generic extension (such as matching `Box<float>`
// against `extension<T : __BuiltinFloatingPointType> Box<T> : IMarker`) substitutes the extension's
// target type and compares it against the queried type via `Val::equals`/`Val::resolve`, which
// relies on the thread-local current AST builder. Without an active builder scope, calling
// `isSubType` from a fresh worker thread or after another global session clears the thread-local
// builder skips resolution of uncached values and witnesses during generic extension matching and
// can silently return `false` for types that satisfy the constraint.
SLANG_UNIT_TEST(reflectionIsSubTypeWithoutCurrentASTBuilder, NoRenderApi)
{
    const char* source = R"(
        interface IMarker {}

        struct Box<T>
        {
            T value;
        }

        extension<T : __BuiltinFloatingPointType> Box<T> : IMarker {}
        )";

    slang::IGlobalSession* globalSession = unitTestContext->slangGlobalSession;
    SLANG_CHECK_ABORT(globalSession != nullptr);

    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_SPIRV;
    targetDesc.profile = globalSession->findProfile("spirv_1_5");

    slang::SessionDesc sessionDesc = {};
    sessionDesc.targetCount = 1;
    sessionDesc.targets = &targetDesc;

    ComPtr<slang::ISession> session;
    SLANG_CHECK_ABORT(globalSession->createSession(sessionDesc, session.writeRef()) == SLANG_OK);

    ComPtr<slang::IBlob> diagnosticBlob;
    auto module = session->loadModuleFromSourceString(
        "reflectionIsSubTypeScope",
        "reflectionIsSubTypeScope.slang",
        source,
        diagnosticBlob.writeRef());
    SLANG_CHECK_ABORT(module != nullptr);

    auto layout = module->getLayout();
    SLANG_CHECK_ABORT(layout != nullptr);

    auto markerType = layout->findTypeByName("IMarker");
    auto boxIntType = layout->findTypeByName("Box<int>");
    auto boxFloatType = layout->findTypeByName("Box<float>");
    auto boxUintType = layout->findTypeByName("Box<uint>");
    auto boxDoubleType = layout->findTypeByName("Box<double>");
    auto boxHalfType = layout->findTypeByName("Box<half>");
    SLANG_CHECK_ABORT(markerType != nullptr);
    SLANG_CHECK_ABORT(boxIntType != nullptr);
    SLANG_CHECK_ABORT(boxFloatType != nullptr);
    SLANG_CHECK_ABORT(boxUintType != nullptr);
    SLANG_CHECK_ABORT(boxDoubleType != nullptr);
    SLANG_CHECK_ABORT(boxHalfType != nullptr);

    // Run each null-TLS query on its own fresh worker thread whose `gCurrentASTBuilder` starts
    // null.
    bool workerIntIsMarker = true;
    runOnFreshThread([&]() { workerIntIsMarker = layout->isSubType(boxIntType, markerType); });

    bool workerFloatIsMarker = false;
    runOnFreshThread([&]() { workerFloatIsMarker = layout->isSubType(boxFloatType, markerType); });

    SLANG_CHECK(!workerIntIsMarker);
    SLANG_CHECK(workerFloatIsMarker);

    // Run each stale-TLS and cleared-TLS query on its own dedicated worker thread so creating and
    // destroying an unrelated global session never mutates the test runner's main-thread TLS
    // builder and so each phase starts from a known TLS state without relying on a prior call.
    bool createdStaleUintSession = false;
    bool staleUintIsMarker = true;
    runOnFreshThread(
        [&]()
        {
            ComPtr<slang::IGlobalSession> otherGlobalSession;
            createdStaleUintSession =
                slang_createGlobalSession(SLANG_API_VERSION, otherGlobalSession.writeRef()) ==
                SLANG_OK;
            if (!createdStaleUintSession)
                return;

            staleUintIsMarker = layout->isSubType(boxUintType, markerType);
        });

    bool createdStaleDoubleSession = false;
    bool staleDoubleIsMarker = false;
    runOnFreshThread(
        [&]()
        {
            ComPtr<slang::IGlobalSession> otherGlobalSession;
            createdStaleDoubleSession =
                slang_createGlobalSession(SLANG_API_VERSION, otherGlobalSession.writeRef()) ==
                SLANG_OK;
            if (!createdStaleDoubleSession)
                return;

            staleDoubleIsMarker = layout->isSubType(boxDoubleType, markerType);
        });

    bool createdClearedSession = false;
    bool clearedHalfIsMarker = false;
    runOnFreshThread(
        [&]()
        {
            ComPtr<slang::IGlobalSession> otherGlobalSession;
            createdClearedSession =
                slang_createGlobalSession(SLANG_API_VERSION, otherGlobalSession.writeRef()) ==
                SLANG_OK;
            if (!createdClearedSession)
                return;

            // Destroy `otherGlobalSession` immediately with no intervening reflection calls so its
            // destructor is guaranteed to observe its own root builder in TLS and clear TLS to
            // null.
            otherGlobalSession = nullptr;
            clearedHalfIsMarker = layout->isSubType(boxHalfType, markerType);
        });

    SLANG_CHECK_ABORT(createdStaleUintSession);
    SLANG_CHECK_ABORT(createdStaleDoubleSession);
    SLANG_CHECK_ABORT(createdClearedSession);
    SLANG_CHECK(!staleUintIsMarker);
    SLANG_CHECK(staleDoubleIsMarker);
    SLANG_CHECK(clearedHalfIsMarker);
}

// `TypeReflection::applySpecializations` routes into `spReflectionType_applySpecializations`, which
// runs `substituteType`. Substituting into the `ConcreteTypePack` inside `Tuple<T, int>`, resolving
// an associated-type lookup (`T.Item`), or specializing a core-module generic (`Optional<T>`) with
// a user-defined struct argument exercises the thread-local current AST builder. Calling
// `applySpecializations` from a fresh worker thread (null current builder) or from a worker thread
// whose builder was replaced or cleared by another global session must establish the type's builder
// scope and return nodes owned by the original session.
SLANG_UNIT_TEST(reflectionTypeApplySpecializationsWithoutCurrentASTBuilder, NoRenderApi)
{
    const char* source = R"(
        interface IProvider
        {
            associatedtype Item;
        }

        struct FloatProvider : IProvider
        {
            typedef float Item;
        }

        struct IntProvider : IProvider
        {
            typedef int Item;
        }

        struct UserPayload
        {
            int id;
        }

        struct PackHolder<T>
        {
            Tuple<T, int> pair;
        }

        struct Consumer<T : IProvider>
        {
            T.Item item;
        }
        )";

    slang::IGlobalSession* globalSession = unitTestContext->slangGlobalSession;
    SLANG_CHECK_ABORT(globalSession != nullptr);

    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_SPIRV;
    targetDesc.profile = globalSession->findProfile("spirv_1_5");

    slang::SessionDesc sessionDesc = {};
    sessionDesc.targetCount = 1;
    sessionDesc.targets = &targetDesc;

    ComPtr<slang::ISession> session;
    SLANG_CHECK_ABORT(globalSession->createSession(sessionDesc, session.writeRef()) == SLANG_OK);

    ComPtr<slang::IBlob> diagnosticBlob;
    auto module = session->loadModuleFromSourceString(
        "reflectionApplySpecScope",
        "reflectionApplySpecScope.slang",
        source,
        diagnosticBlob.writeRef());
    SLANG_CHECK_ABORT(module != nullptr);

    auto layout = module->getLayout();
    SLANG_CHECK_ABORT(layout != nullptr);

    auto packHolderType = layout->findTypeByName("PackHolder");
    auto consumerType = layout->findTypeByName("Consumer");
    auto optionalType = layout->findTypeByName("Optional");
    auto halfType = layout->findTypeByName("half");
    auto doubleType = layout->findTypeByName("double");
    auto floatProviderType = layout->findTypeByName("FloatProvider");
    auto intProviderType = layout->findTypeByName("IntProvider");
    auto userPayloadType = layout->findTypeByName("UserPayload");
    SLANG_CHECK_ABORT(packHolderType != nullptr);
    SLANG_CHECK_ABORT(consumerType != nullptr);
    SLANG_CHECK_ABORT(optionalType != nullptr);
    SLANG_CHECK_ABORT(halfType != nullptr);
    SLANG_CHECK_ABORT(doubleType != nullptr);
    SLANG_CHECK_ABORT(floatProviderType != nullptr);
    SLANG_CHECK_ABORT(intProviderType != nullptr);
    SLANG_CHECK_ABORT(userPayloadType != nullptr);

    SLANG_CHECK_ABORT(packHolderType->getFieldCount() == 1);
    auto unspecializedPairType = packHolderType->getFieldByIndex(0)->getType();
    SLANG_CHECK_ABORT(unspecializedPairType != nullptr);

    SLANG_CHECK_ABORT(consumerType->getFieldCount() == 1);
    auto unspecializedItemType = consumerType->getFieldByIndex(0)->getType();
    SLANG_CHECK_ABORT(unspecializedItemType != nullptr);

    auto packGeneric = packHolderType->getGenericContainer();
    auto consumerGeneric = consumerType->getGenericContainer();
    auto optionalGeneric = optionalType->getGenericContainer();
    SLANG_CHECK_ABORT(packGeneric != nullptr);
    SLANG_CHECK_ABORT(consumerGeneric != nullptr);
    SLANG_CHECK_ABORT(optionalGeneric != nullptr);

    auto specializeWithType = [&](slang::GenericReflection* generic, slang::TypeReflection* argType)
    {
        slang::GenericArgType argKind = slang::GenericArgType::SLANG_GENERIC_ARG_TYPE;
        slang::GenericArgReflection argVal;
        argVal.typeVal = argType;
        auto specialized = layout->specializeGeneric(generic, 1, &argKind, &argVal, nullptr);
        SLANG_CHECK_ABORT(specialized != nullptr);
        return specialized;
    };

    auto specializedPackHalf = specializeWithType(packGeneric, halfType);
    auto specializedPackDouble = specializeWithType(packGeneric, doubleType);
    auto specializedConsumerFloat = specializeWithType(consumerGeneric, floatProviderType);
    auto specializedConsumerInt = specializeWithType(consumerGeneric, intProviderType);
    auto specializedOptionalUser = specializeWithType(optionalGeneric, userPayloadType);

    // Run each null-TLS specialization on its own fresh worker thread whose `gCurrentASTBuilder`
    // starts as null. `optionalType` belongs to the core module's `RootASTBuilder` while
    // `userPayloadType` belongs to the session's child linkage builder, exercising root-receiver +
    // child-arg specialization without an active TLS builder.
    slang::TypeReflection* workerHolder = nullptr;
    runOnFreshThread([&]()
                     { workerHolder = packHolderType->applySpecializations(specializedPackHalf); });

    slang::TypeReflection* workerPair = nullptr;
    runOnFreshThread(
        [&]() { workerPair = unspecializedPairType->applySpecializations(specializedPackHalf); });

    slang::TypeReflection* workerItem = nullptr;
    runOnFreshThread(
        [&]()
        { workerItem = unspecializedItemType->applySpecializations(specializedConsumerFloat); });

    slang::TypeReflection* workerOptionalUser = nullptr;
    runOnFreshThread(
        [&]()
        { workerOptionalUser = optionalType->applySpecializations(specializedOptionalUser); });

    SLANG_CHECK(getReflectedTypeFullName(workerHolder) == "PackHolder<half>");
    SLANG_CHECK(getReflectedTypeFullName(workerPair) == "Tuple<half, int>");
    SLANG_CHECK_ABORT(workerItem != nullptr);
    SLANG_CHECK(workerItem->getKind() == slang::TypeReflection::Kind::Scalar);
    SLANG_CHECK(workerItem->getScalarType() == slang::TypeReflection::ScalarType::Float32);

    SLANG_CHECK_ABORT(workerOptionalUser != nullptr);
    auto expectedOptionalUser = layout->findTypeByName("Optional<UserPayload>");
    SLANG_CHECK_ABORT(expectedOptionalUser != nullptr);
    SLANG_CHECK_ABORT(workerOptionalUser == expectedOptionalUser);
    SLANG_CHECK(getReflectedTypeFullName(workerOptionalUser) == "Optional<UserPayload>");

    // Obtain the field reflection handle for `PackHolder<double>.pair` before entering the worker,
    // but defer `doublePairField->getType()` until after `applySpecializations` runs under
    // `otherGlobalSession`'s TLS builder. Pointer identity is checked while both sessions are still
    // alive, and `stalePair` is then inspected after `otherGlobalSession` has been destroyed.
    auto doublePackHolderType = layout->findTypeByName("PackHolder<double>");
    SLANG_CHECK_ABORT(doublePackHolderType != nullptr);
    SLANG_CHECK_ABORT(doublePackHolderType->getFieldCount() == 1);
    auto doublePairField = doublePackHolderType->getFieldByIndex(0);
    SLANG_CHECK_ABORT(doublePairField != nullptr);

    // Run stale-TLS and cleared-TLS queries on separate dedicated worker threads so neither mutates
    // the test runner's main-thread TLS builder and the cleared-TLS check does not rely on a prior
    // reflection call having restored TLS.
    bool createdStaleSession = false;
    bool stalePairMatchesExpected = false;
    slang::TypeReflection* stalePair = nullptr;
    runOnFreshThread(
        [&]()
        {
            ComPtr<slang::IGlobalSession> otherGlobalSession;
            createdStaleSession =
                slang_createGlobalSession(SLANG_API_VERSION, otherGlobalSession.writeRef()) ==
                SLANG_OK;
            if (!createdStaleSession)
                return;

            stalePair = unspecializedPairType->applySpecializations(specializedPackDouble);
            auto expectedPair = doublePairField->getType();
            stalePairMatchesExpected = (stalePair != nullptr && stalePair == expectedPair);
        });

    bool createdClearedSession = false;
    slang::TypeReflection* clearedItem = nullptr;
    runOnFreshThread(
        [&]()
        {
            ComPtr<slang::IGlobalSession> otherGlobalSession;
            createdClearedSession =
                slang_createGlobalSession(SLANG_API_VERSION, otherGlobalSession.writeRef()) ==
                SLANG_OK;
            if (!createdClearedSession)
                return;

            // Destroy `otherGlobalSession` immediately with no intervening reflection calls so its
            // destructor is guaranteed to observe its own root builder in TLS and clear TLS to
            // null.
            otherGlobalSession = nullptr;
            clearedItem = unspecializedItemType->applySpecializations(specializedConsumerInt);
        });

    SLANG_CHECK_ABORT(createdStaleSession);
    SLANG_CHECK_ABORT(createdClearedSession);
    SLANG_CHECK_ABORT(stalePairMatchesExpected);
    SLANG_CHECK(getReflectedTypeFullName(stalePair) == "Tuple<double, int>");

    SLANG_CHECK_ABORT(clearedItem != nullptr);
    SLANG_CHECK(clearedItem->getKind() == slang::TypeReflection::Kind::Scalar);
    SLANG_CHECK(clearedItem->getScalarType() == slang::TypeReflection::ScalarType::Int32);
}
