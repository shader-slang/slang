// unit-test-translation-unit-import.cpp

#include "core/slang-io.h"
#include "core/slang-process.h"
#include "slang-com-ptr.h"
#include "slang.h"
#include "unit-test/slang-unit-test.h"

#include <stdio.h>
#include <stdlib.h>

using namespace Slang;

static String getTypeFullName(slang::TypeReflection* type)
{
    ComPtr<ISlangBlob> blob;
    type->getFullName(blob.writeRef());
    return String((const char*)blob->getBufferPointer());
}

// Lookup on the importing module must find static methods supplied by an imported extension.
// This uses the same findDeclFromString path as entry-name lookup, without requiring the method
// to be an entry point declared in the importing module.
SLANG_UNIT_TEST(functionReflectionImportedExtension, NoRenderApi)
{
    const char* librarySource = R"(
        namespace Pixel
        {
            public struct MyType {}

            public extension MyType
            {
                public static float4 Main(float4 color : COLOR) : SV_Target
                {
                    return color;
                }
            }
        }
        )";

    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef())));
    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_SPIRV;
    slang::SessionDesc sessionDesc = {};
    sessionDesc.targetCount = 1;
    sessionDesc.targets = &targetDesc;
    ComPtr<slang::ISession> session;
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(globalSession->createSession(sessionDesc, session.writeRef())));

    ComPtr<slang::IBlob> diagnostics;
    auto library = session->loadModuleFromSourceString(
        "extensionLibrary",
        "extensionLibrary.slang",
        librarySource,
        diagnostics.writeRef());
    SLANG_CHECK_ABORT(library != nullptr);

    auto consumer = session->loadModuleFromSourceString(
        "consumer",
        "consumer.slang",
        "import extensionLibrary;",
        diagnostics.writeRef());
    SLANG_CHECK_ABORT(consumer != nullptr);

    auto layout = consumer->getLayout();
    SLANG_CHECK_ABORT(layout != nullptr);
    auto function = layout->findFunctionByName("Pixel.MyType.Main");
    SLANG_CHECK_ABORT(function != nullptr);
    SLANG_CHECK(UnownedStringSlice(function->getName()) == "Main");
    SLANG_CHECK(function->getParameterCount() == 1);
    SLANG_CHECK(getTypeFullName(function->getReturnType()) == "vector<float,4>");
}

static const char* kLanguageVersionOverloadSource = R"(
    module reflectionVersion;

    public struct BroadResult {}
    public struct ShapedResult {}

    public BroadResult choose<T : IFloat>(T value)
    {
        return BroadResult();
    }

    __generic<T : __BuiltinFloatingPointType, let N : int>
    public ShapedResult choose(vector<T, N> value)
    {
        return ShapedResult();
    }

    public BroadResult rankedChoose<T : IFloat>(T value)
    {
        return BroadResult();
    }

    __generic<T : __BuiltinFloatingPointType, let N : int>
    [OverloadRank(1)]
    public ShapedResult rankedChoose(vector<T, N> value)
    {
        return ShapedResult();
    }
)";

// Resolves the return type selected for `functionName(float3)` in `layout`.
static String resolveFunctionReturnType(slang::ProgramLayout* layout, const char* functionName)
{
    SLANG_CHECK_ABORT(layout != nullptr);
    auto function = layout->findFunctionByName(functionName);
    SLANG_CHECK_ABORT(function != nullptr);
    auto float3Type = layout->findTypeByName("float3");
    SLANG_CHECK_ABORT(float3Type != nullptr);

    slang::TypeReflection* argTypes[] = {float3Type};
    auto resolved = function->specializeWithArgTypes(1, argTypes);
    return resolved ? getTypeFullName(resolved->getReturnType()) : String();
}

// Resolves `functionName(float3)` through reflection in a fresh session configured for
// `languageVersion`. A fresh session isolates the version policy under test from module and
// reflection caches created by the other case.
static String resolveFunctionReturnTypeForLanguageVersion(
    SlangLanguageVersion languageVersion,
    const char* functionName)
{
    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK_ABORT(
        slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef()) == SLANG_OK);

    slang::CompilerOptionEntry languageVersionEntry = {};
    languageVersionEntry.name = slang::CompilerOptionName::LanguageVersion;
    languageVersionEntry.value.kind = slang::CompilerOptionValueKind::Int;
    languageVersionEntry.value.intValue0 = languageVersion;

    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_HLSL;
    targetDesc.profile = globalSession->findProfile("sm_5_0");

    slang::SessionDesc sessionDesc = {};
    sessionDesc.targetCount = 1;
    sessionDesc.targets = &targetDesc;
    sessionDesc.compilerOptionEntryCount = 1;
    sessionDesc.compilerOptionEntries = &languageVersionEntry;
    ComPtr<slang::ISession> session;
    SLANG_CHECK_ABORT(globalSession->createSession(sessionDesc, session.writeRef()) == SLANG_OK);

    ComPtr<slang::IBlob> diagnostics;
    auto module = session->loadModuleFromSourceString(
        "reflectionVersion",
        "reflection-version.slang",
        kLanguageVersionOverloadSource,
        diagnostics.writeRef());
    SLANG_CHECK_ABORT(module != nullptr);

    return resolveFunctionReturnType(module->getLayout(), functionName);
}

// Test that the reflection API provides correct info about entry point and ordinary functions.

SLANG_UNIT_TEST(functionReflection, NoRenderApi)
{
    // Source for a module that contains an undecorated entrypoint.
    const char* userSourceBody = R"(
        [__AttributeUsage(_AttributeTargets.Function)]
        struct MyFuncPropertyAttribute {int v;}

        interface IAttributed
        {
            [MyFuncProperty(17)]
            int color();
            static int defaultValue()
            {
                return 1;
            }
            T echo<T>(T value);
            int readCount<let N : int>();
        }
        struct AttributedBox
        {
            dyn IAttributed value;
        }

        [MyFuncProperty(1024)]
        [Differentiable]
        float ordinaryFunc(no_diff float x, int y) { return x + y; }

        float4 fragMain(float4 pos:SV_Position) : SV_Target
        {
            return pos;
        }

        float foo(float x) { return x; }
        float foo(float x, uint i) { return x + i; }

        int bar1(IFloat a, IFloat b) { return 0; }
        int bar2<T>(T a, float3 b) { return 0; }
        int bar3(float3 b) { return 0; }
        int bar4<T:IFloat>(T a){return 0;}

        struct Foo { __init() {} }
        )";

    auto moduleName = "moduleG" + String(Process::getId());
    String userSource = "import " + moduleName + ";\n" + userSourceBody;
    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK(slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef()) == SLANG_OK);
    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_HLSL;
    targetDesc.profile = globalSession->findProfile("sm_5_0");
    slang::SessionDesc sessionDesc = {};
    sessionDesc.targetCount = 1;
    sessionDesc.targets = &targetDesc;
    ComPtr<slang::ISession> session;
    SLANG_CHECK(globalSession->createSession(sessionDesc, session.writeRef()) == SLANG_OK);

    ComPtr<slang::IBlob> diagnosticBlob;
    auto module = session->loadModuleFromSourceString(
        "m",
        "m.slang",
        userSourceBody,
        diagnosticBlob.writeRef());
    SLANG_CHECK(module != nullptr);

    ComPtr<slang::IEntryPoint> entryPoint;
    module->findAndCheckEntryPoint(
        "fragMain",
        SLANG_STAGE_FRAGMENT,
        entryPoint.writeRef(),
        diagnosticBlob.writeRef());
    SLANG_CHECK(entryPoint != nullptr);

    auto entryPointFuncReflection = entryPoint->getFunctionReflection();
    SLANG_CHECK(entryPointFuncReflection != nullptr);
    SLANG_CHECK(UnownedStringSlice(entryPointFuncReflection->getName()) == "fragMain");
    SLANG_CHECK(entryPointFuncReflection->getParameterCount() == 1);
    SLANG_CHECK(
        UnownedStringSlice(entryPointFuncReflection->getParameterByIndex(0)->getName()) == "pos");
    SLANG_CHECK(
        getTypeFullName(entryPointFuncReflection->getParameterByIndex(0)->getType()) ==
        "vector<float,4>");

    auto funcReflection = module->getLayout()->findFunctionByName("ordinaryFunc");
    SLANG_CHECK(funcReflection != nullptr);

    SLANG_CHECK(funcReflection->findModifier(slang::Modifier::Differentiable) != nullptr);
    SLANG_CHECK(getTypeFullName(funcReflection->getReturnType()) == "float");
    SLANG_CHECK(UnownedStringSlice(funcReflection->getName()) == "ordinaryFunc");
    SLANG_CHECK(funcReflection->getParameterCount() == 2);
    SLANG_CHECK(UnownedStringSlice(funcReflection->getParameterByIndex(0)->getName()) == "x");
    SLANG_CHECK(getTypeFullName(funcReflection->getParameterByIndex(0)->getType()) == "float");
    SLANG_CHECK(
        funcReflection->getParameterByIndex(0)->findModifier(slang::Modifier::NoDiff) != nullptr);

    SLANG_CHECK(UnownedStringSlice(funcReflection->getParameterByIndex(1)->getName()) == "y");
    SLANG_CHECK(getTypeFullName(funcReflection->getParameterByIndex(1)->getType()) == "int");

    SLANG_CHECK(funcReflection->getUserAttributeCount() == 1);
    auto userAttribute = funcReflection->getUserAttributeByIndex(0);
    SLANG_CHECK(UnownedStringSlice(userAttribute->getName()) == "MyFuncProperty");
    SLANG_CHECK(userAttribute->getArgumentCount() == 1);
    SLANG_CHECK(getTypeFullName(userAttribute->getArgumentType(0)) == "int");
    int val = 0;
    auto result = userAttribute->getArgumentValueInt(0, &val);
    SLANG_CHECK(result == SLANG_OK);
    SLANG_CHECK(val == 1024);
    SLANG_CHECK(
        funcReflection->findAttributeByName(globalSession.get(), "MyFuncProperty") ==
        userAttribute);

    // Declaration reflection retrieves requirements without a concrete `This`, through either
    // the interface name or a boxed field. It does not invoke the reflected requirement.
    auto layout = module->getLayout();
    auto interfaceType = layout->findTypeByName("IAttributed");
    auto holderType = layout->findTypeByName("AttributedBox");
    SLANG_CHECK_ABORT(interfaceType != nullptr);
    SLANG_CHECK_ABORT(holderType != nullptr);
    SLANG_CHECK_ABORT(holderType->getFieldCount() == 1);
    auto field = holderType->getFieldByIndex(0);
    SLANG_CHECK_ABORT(field != nullptr);
    auto boxType = field->getType();
    SLANG_CHECK_ABORT(boxType != nullptr);
    slang::TypeReflection* metadataTypes[] = {
        interfaceType,
        boxType,
    };
    for (auto metadataType : metadataTypes)
    {
        auto requirement = layout->findFunctionByNameInType(metadataType, "color");
        SLANG_CHECK_ABORT(requirement != nullptr);
        auto attribute = requirement->findAttributeByName(globalSession, "MyFuncProperty");
        SLANG_CHECK_ABORT(attribute != nullptr);
        int attributeValue = 0;
        SLANG_CHECK(SLANG_SUCCEEDED(attribute->getArgumentValueInt(0, &attributeValue)));
        SLANG_CHECK(attributeValue == 17);
        SLANG_CHECK(layout->findFunctionByNameInType(metadataType, "defaultValue") != nullptr);
        SLANG_CHECK(layout->findFunctionByNameInType(metadataType, "echo<int>") != nullptr);

        // A nested argument expression still cannot call a requirement through the interface.
        SLANG_CHECK(
            layout->findFunctionByNameInType(
                metadataType,
                "readCount<IAttributed.defaultValue()>") == nullptr);
    }

    // Qualified global queries retrieve the same metadata with either member spelling.
    // The reflection result must not allow a requirement to become an entry point. Each
    // entry-point query must explain the missing conforming receiver, including on retry.
    const char* qualifiedRequirements[] = {
        "IAttributed.color",
        "IAttributed::color",
        "IAttributed.defaultValue",
        "IAttributed::defaultValue",
        "IAttributed.echo<int>",
    };
    for (auto qualifiedName : qualifiedRequirements)
    {
        auto requirement = layout->findFunctionByName(qualifiedName);
        SLANG_CHECK_ABORT(requirement != nullptr);
        for (int attempt = 0; attempt < 2; ++attempt)
        {
            ComPtr<slang::IEntryPoint> invalidEntryPoint;
            ComPtr<slang::IBlob> lookupDiagnostics;
            SLANG_CHECK(SLANG_FAILED(module->findAndCheckEntryPoint(
                qualifiedName,
                SLANG_STAGE_COMPUTE,
                invalidEntryPoint.writeRef(),
                lookupDiagnostics.writeRef())));
            SLANG_CHECK(invalidEntryPoint == nullptr);
            SLANG_CHECK_ABORT(lookupDiagnostics != nullptr);
            SLANG_CHECK(String((const char*)lookupDiagnostics->getBufferPointer())
                            .contains("cannot reference interface requirement"));
        }
        SLANG_CHECK(layout->findFunctionByName(qualifiedName) == requirement);
    }
    SLANG_CHECK(
        layout->findFunctionByName("IAttributed.readCount<IAttributed.defaultValue()>") == nullptr);

    // Check overloaded method resolution
    auto overloadReflection = module->getLayout()->findFunctionByName("foo");
    SLANG_CHECK(overloadReflection != nullptr);
    SLANG_CHECK(overloadReflection->isOverloaded() == true);
    SLANG_CHECK(overloadReflection->getOverloadCount() == 2);

    auto firstOverload = overloadReflection->getOverload(0);
    SLANG_CHECK(firstOverload != nullptr);
    SLANG_CHECK(UnownedStringSlice(firstOverload->getName()) == "foo");
    SLANG_CHECK(firstOverload->getParameterCount() == 2);
    SLANG_CHECK(UnownedStringSlice(firstOverload->getParameterByIndex(0)->getName()) == "x");
    SLANG_CHECK(getTypeFullName(firstOverload->getParameterByIndex(0)->getType()) == "float");
    SLANG_CHECK(UnownedStringSlice(firstOverload->getParameterByIndex(1)->getName()) == "i");
    SLANG_CHECK(getTypeFullName(firstOverload->getParameterByIndex(1)->getType()) == "uint");

    auto secondOverload = overloadReflection->getOverload(1);
    SLANG_CHECK(secondOverload != nullptr);
    SLANG_CHECK(UnownedStringSlice(secondOverload->getName()) == "foo");
    SLANG_CHECK(secondOverload->getParameterCount() == 1);
    SLANG_CHECK(UnownedStringSlice(secondOverload->getParameterByIndex(0)->getName()) == "x");

    // Check overload resolution via argument types.
    slang::TypeReflection* argTypes[] = {
        module->getLayout()->findTypeByName("float"),
        module->getLayout()->findTypeByName("uint"),
    };
    auto resolvedFunctionReflection = overloadReflection->specializeWithArgTypes(2, argTypes);
    SLANG_CHECK(resolvedFunctionReflection == firstOverload);

    //
    // More testing for specializeWithArgTypes
    //

    // `bar1` takes two boxed `IFloat` values and returns `int`.
    //
    auto bar1Reflection = module->getLayout()->findFunctionByName("bar1");
    SLANG_CHECK(bar1Reflection != nullptr);
    SLANG_CHECK(bar1Reflection->isOverloaded() == false);
    SLANG_CHECK(bar1Reflection->getParameterCount() == 2);

    auto float3Type = module->getLayout()->findTypeByName("float3");
    SLANG_CHECK(float3Type != nullptr);
    argTypes[0] = float3Type;
    argTypes[1] = float3Type;

    resolvedFunctionReflection = bar1Reflection->specializeWithArgTypes(2, argTypes);

    SLANG_CHECK(resolvedFunctionReflection != nullptr);
    SLANG_CHECK(resolvedFunctionReflection->getParameterCount() == 2);
    SLANG_CHECK(
        getTypeFullName(resolvedFunctionReflection->getParameterByIndex(0)->getType()) ==
        "dyn IFloat");
    SLANG_CHECK(
        getTypeFullName(resolvedFunctionReflection->getParameterByIndex(1)->getType()) ==
        "dyn IFloat");

    // bar2 (T : IFloat, float3) -> int
    //
    auto bar2Reflection = module->getLayout()->findFunctionByName("bar2");
    SLANG_CHECK(bar2Reflection != nullptr);
    SLANG_CHECK(bar2Reflection->isOverloaded() == false);
    SLANG_CHECK(bar2Reflection->getParameterCount() == 2);

    auto floatType = module->getLayout()->findTypeByName("float");
    SLANG_CHECK(floatType != nullptr);
    argTypes[0] = floatType;
    argTypes[1] = float3Type;

    resolvedFunctionReflection = bar2Reflection->specializeWithArgTypes(2, argTypes);

    SLANG_CHECK(resolvedFunctionReflection != nullptr);
    SLANG_CHECK(resolvedFunctionReflection->getParameterCount() == 2);
    SLANG_CHECK(
        getTypeFullName(resolvedFunctionReflection->getParameterByIndex(0)->getType()) == "float");
    SLANG_CHECK(
        getTypeFullName(resolvedFunctionReflection->getParameterByIndex(1)->getType()) ==
        "vector<float,3>");


    // failure case
    argTypes[0] = floatType;
    argTypes[1] = module->getLayout()->findTypeByName("float2");
    resolvedFunctionReflection = bar2Reflection->specializeWithArgTypes(2, argTypes);
    SLANG_CHECK(resolvedFunctionReflection == nullptr); // any errors should result in a nullptr.

    // bar3 (float3) -> int
    // (trivial case)
    auto bar3Reflection = module->getLayout()->findFunctionByName("bar3");
    SLANG_CHECK(bar3Reflection != nullptr);
    SLANG_CHECK(bar3Reflection->isOverloaded() == false);
    SLANG_CHECK(bar3Reflection->getParameterCount() == 1);

    argTypes[0] = float3Type;
    resolvedFunctionReflection = bar3Reflection->specializeWithArgTypes(1, argTypes);
    SLANG_CHECK(resolvedFunctionReflection != nullptr);
    SLANG_CHECK(resolvedFunctionReflection == bar3Reflection);

    // GitHub issue #6317: bar2 is a function, not a type, so it should not be found.
    SLANG_CHECK(module->getLayout()->findTypeByName("bar4") == nullptr);

    auto fooType = module->getLayout()->findTypeByName("Foo");
    SLANG_CHECK_ABORT(fooType != nullptr);
    auto ctor = module->getLayout()->findFunctionByNameInType(fooType, "$init");
    SLANG_CHECK(ctor != nullptr);
}

// Reflection overload resolution has no primary source module, but it still needs an effective
// Slang language version. Verify that it uses the session option: Slang 2026 applies the deprecated
// final fallback, while Slang 202c leaves the otherwise-tied candidates ambiguous.
SLANG_UNIT_TEST(reflectionOverloadUsesSessionLanguageVersion, NoRenderApi)
{
    SLANG_CHECK(
        resolveFunctionReturnTypeForLanguageVersion(SLANG_LANGUAGE_VERSION_2026, "choose") ==
        "BroadResult");
    // The public reflection specialization API reports failure as null and does not expose its
    // diagnostic sink. First prove that 202c reflection can resolve this same pair of candidate
    // shapes when the ordinary OverloadRank rule distinguishes them. The diagnostics test proves
    // that the otherwise-identical `choose` overload set fails specifically because it is
    // ambiguous, while the final assertion verifies that reflection applies that policy.
    SLANG_CHECK(
        resolveFunctionReturnTypeForLanguageVersion(SLANG_LANGUAGE_VERSION_202C, "rankedChoose") ==
        "ShapedResult");
    SLANG_CHECK(
        resolveFunctionReturnTypeForLanguageVersion(SLANG_LANGUAGE_VERSION_202C, "choose")
            .getLength() == 0);
}

// Legacy compile requests can process command-line options after reflection has initialized its
// ad hoc semantic context. Verify that changing `-std` replaces that context instead of retaining
// overload rules from its originally cached language version.
SLANG_UNIT_TEST(reflectionRefreshesChangedLanguageVersion, NoRenderApi)
{
    auto session = spCreateSession();
    auto request = spCreateCompileRequest(session);

    spAddCodeGenTarget(request, SLANG_HLSL);
    int translationUnitIndex =
        spAddTranslationUnit(request, SLANG_SOURCE_LANGUAGE_SLANG, "reflectionVersion");
    spAddTranslationUnitSourceString(
        request,
        translationUnitIndex,
        "reflection-version.slang",
        kLanguageVersionOverloadSource);
    SLANG_CHECK_ABORT(spCompile(request) == SLANG_OK);

    auto layout = slang::ShaderReflection::get(request);
    SLANG_CHECK(resolveFunctionReturnType(layout, "choose") == "BroadResult");

    const char* slang202cArgs[] = {"-std", "202c"};
    SLANG_CHECK_ABORT(
        spProcessCommandLineArguments(request, slang202cArgs, SLANG_COUNT_OF(slang202cArgs)) ==
        SLANG_OK);
    SLANG_CHECK(resolveFunctionReturnType(layout, "choose").getLength() == 0);

    spDestroyCompileRequest(request);
    spDestroySession(session);
}

// Declaration lookup checks explicit generic arguments under the current session rules.
SLANG_UNIT_TEST(findFunctionByNameRefreshesChangedLanguageVersion, NoRenderApi)
{
    const char* source = R"(
        public interface IFoo {}
        public T identity<T>(T value) { return value; }
        public struct Holder
        {
            public static T identity<T>(T value) { return value; }
        };
    )";

    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef())));
    ComPtr<slang::ICompileRequest> request;
    request.attach(spCreateCompileRequest(globalSession));
    SLANG_CHECK_ABORT(request != nullptr);
    spAddCodeGenTarget(request, SLANG_HLSL);
    int unit = spAddTranslationUnit(request, SLANG_SOURCE_LANGUAGE_SLANG, "declLookupVersion");
    spAddTranslationUnitSourceString(request, unit, "decl-lookup-version.slang", source);
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(spCompile(request)));

    auto layout = slang::ShaderReflection::get(request);
    SLANG_CHECK_ABORT(layout != nullptr);
    auto boxType = layout->findTypeByName("dyn IFoo");
    auto holderType = layout->findTypeByName("Holder");
    SLANG_CHECK_ABORT(boxType != nullptr);
    SLANG_CHECK_ABORT(holderType != nullptr);

    // Before 202c, an explicit type argument written as `IFoo` forms a box.
    auto implicitFunction = layout->findFunctionByName("identity<IFoo>");
    auto implicitMethod = layout->findFunctionByNameInType(holderType, "identity<IFoo>");
    SLANG_CHECK_ABORT(implicitFunction != nullptr);
    SLANG_CHECK_ABORT(implicitMethod != nullptr);
    SLANG_CHECK(implicitFunction->getReturnType() == boxType);
    SLANG_CHECK(implicitMethod->getReturnType() == boxType);

    // After a version change the same layout must reject the cached name and the equivalent
    // spelling it has never seen. Member lookup must also reject an invalid type argument.
    const char* options[] = {"-std", "202c"};
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(spProcessCommandLineArguments(request, options, SLANG_COUNT_OF(options))));
    SLANG_CHECK(layout->findFunctionByName("identity<IFoo>") == nullptr);
    SLANG_CHECK(layout->findFunctionByName("identity< IFoo >") == nullptr);
    SLANG_CHECK(layout->findFunctionByNameInType(holderType, "identity<IFoo>") == nullptr);

    auto explicitFunction = layout->findFunctionByName("identity<dyn IFoo>");
    auto explicitMethod = layout->findFunctionByNameInType(holderType, "identity<dyn IFoo>");
    SLANG_CHECK_ABORT(explicitFunction != nullptr);
    SLANG_CHECK_ABORT(explicitMethod != nullptr);
    SLANG_CHECK(explicitFunction->getReturnType() == boxType);
    SLANG_CHECK(explicitMethod->getReturnType() == boxType);
}

// Regression test for shader-slang/slang#11277. `ModifiedType` wrappers
// (e.g. the auto-`no_diff` synthesized on a `[Differentiable]` generic's
// signature, or an explicit `no_diff` on a struct field) used to leak out
// of the reflection API, causing `getKind()` to return `None`, layout to
// be zero-sized, and downstream consumers like slangpy to treat the type
// as unknown. The reflection boundary now unwraps `ModifiedType` so all
// structural queries see the inner type, regardless of whether they reach
// the boundary via a function return, a function parameter, or a struct
// field — every accessor flows through the same `convert(Type*)` helper.
SLANG_UNIT_TEST(functionReflectionNoDiffSpecializedReturn, NoRenderApi)
{
    const char* source = R"(
        [Differentiable]
        public T multiply<T : IArithmetic>(T x, T y) { return x * y; }

        public struct S {
            public no_diff float a;
            public float b;
            public unorm float c;
            public snorm float d;
        }
        )";

    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK(slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef()) == SLANG_OK);
    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_HLSL;
    targetDesc.profile = globalSession->findProfile("sm_5_0");
    slang::SessionDesc sessionDesc = {};
    sessionDesc.targetCount = 1;
    sessionDesc.targets = &targetDesc;
    ComPtr<slang::ISession> session;
    SLANG_CHECK(globalSession->createSession(sessionDesc, session.writeRef()) == SLANG_OK);

    ComPtr<slang::IBlob> diag;
    auto module = session->loadModuleFromSourceString("m", "m.slang", source, diag.writeRef());
    SLANG_CHECK_ABORT(module != nullptr);

    auto layout = module->getLayout();
    auto func = layout->findFunctionByName("multiply");
    SLANG_CHECK_ABORT(func != nullptr);

    auto float4Type = layout->findTypeByName("float4");
    SLANG_CHECK_ABORT(float4Type != nullptr);

    slang::TypeReflection* argTypes[2] = {float4Type, float4Type};
    auto specFunc = func->specializeWithArgTypes(2, argTypes);
    SLANG_CHECK_ABORT(specFunc != nullptr);

    // Return type is the original symptom from #11277.
    auto retType = specFunc->getReturnType();
    SLANG_CHECK_ABORT(retType != nullptr);
    SLANG_CHECK(retType->getKind() == slang::TypeReflection::Kind::Vector);
    SLANG_CHECK(retType->getElementCount() == 4);
    SLANG_CHECK(getTypeFullName(retType) == "vector<float,4>");

    auto elementType = retType->getElementType();
    SLANG_CHECK_ABORT(elementType != nullptr);
    SLANG_CHECK(elementType->getKind() == slang::TypeReflection::Kind::Scalar);
    SLANG_CHECK(elementType->getScalarType() == slang::TypeReflection::ScalarType::Float32);

    // Parameter types are reached through a different accessor
    // (`spReflectionVariable_GetType`) but share the same convert path, so
    // lock them in too — a regression that scopes the unwrap to the return
    // type only would otherwise not be caught.
    SLANG_CHECK_ABORT(specFunc->getParameterCount() == 2);
    for (unsigned i = 0; i < 2; ++i)
    {
        auto paramType = specFunc->getParameterByIndex(i)->getType();
        SLANG_CHECK_ABORT(paramType != nullptr);
        SLANG_CHECK(paramType->getKind() == slang::TypeReflection::Kind::Vector);
        SLANG_CHECK(paramType->getElementCount() == 4);
        SLANG_CHECK(getTypeFullName(paramType) == "vector<float,4>");
    }

    // Layout queries: the original slangpy symptom was `uniform_layout.size`
    // returning 0 because `convert()` handed back the `ModifiedType` to
    // `getTypeLayout`, which then refused to lay it out.
    auto retLayout = layout->getTypeLayout(retType);
    SLANG_CHECK_ABORT(retLayout != nullptr);
    SLANG_CHECK(retLayout->getKind() == slang::TypeReflection::Kind::Vector);
    SLANG_CHECK(retLayout->getSize() == 16);

    // Struct fields hit the same convert path via
    // `spReflectionType_GetFieldByIndex` → `spReflectionVariable_GetType`.
    // `unorm` / `snorm` use the same `ModifiedType` representation as
    // `no_diff` (different `TypeModifierVal` subclass, same wrapper), so
    // pin them too to document the cross-modifier contract.
    auto sType = layout->findTypeByName("S");
    SLANG_CHECK_ABORT(sType != nullptr);
    SLANG_CHECK_ABORT(sType->getFieldCount() == 4);
    auto noDiffField = sType->getFieldByIndex(0)->getType();
    SLANG_CHECK_ABORT(noDiffField != nullptr);
    SLANG_CHECK(noDiffField->getKind() == slang::TypeReflection::Kind::Scalar);
    SLANG_CHECK(noDiffField->getScalarType() == slang::TypeReflection::ScalarType::Float32);
    SLANG_CHECK(getTypeFullName(noDiffField) == "float");

    auto unormField = sType->getFieldByIndex(2)->getType();
    SLANG_CHECK_ABORT(unormField != nullptr);
    SLANG_CHECK(unormField->getKind() == slang::TypeReflection::Kind::Scalar);
    SLANG_CHECK(unormField->getScalarType() == slang::TypeReflection::ScalarType::Float32);
    SLANG_CHECK(getTypeFullName(unormField) == "float");

    auto snormField = sType->getFieldByIndex(3)->getType();
    SLANG_CHECK_ABORT(snormField != nullptr);
    SLANG_CHECK(snormField->getKind() == slang::TypeReflection::Kind::Scalar);
    SLANG_CHECK(snormField->getScalarType() == slang::TypeReflection::ScalarType::Float32);
    SLANG_CHECK(getTypeFullName(snormField) == "float");
}

SLANG_UNIT_TEST(functionReflectionSpecializeGroupSharedAndOutParams, NoRenderApi)
{
    const char* source = R"(
        public T readShared<T>(groupshared T x) { return x; }
        public T readSharedConst<T>(const groupshared T x) { return x; }
        public T writeBack<T>(T x, out T y) { y = x; return x; }
        )";

    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK(slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef()) == SLANG_OK);
    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_HLSL;
    targetDesc.profile = globalSession->findProfile("sm_5_0");
    slang::SessionDesc sessionDesc = {};
    sessionDesc.targetCount = 1;
    sessionDesc.targets = &targetDesc;
    ComPtr<slang::ISession> session;
    SLANG_CHECK(globalSession->createSession(sessionDesc, session.writeRef()) == SLANG_OK);

    ComPtr<slang::IBlob> diag;
    auto module = session->loadModuleFromSourceString("m", "m.slang", source, diag.writeRef());
    SLANG_CHECK_ABORT(module != nullptr);

    auto layout = module->getLayout();
    auto floatType = layout->findTypeByName("float");
    SLANG_CHECK_ABORT(floatType != nullptr);
    slang::TypeReflection* argTypes[2] = {floatType, floatType};

    const char* groupSharedFuncNames[] = {"readShared", "readSharedConst"};
    for (auto name : groupSharedFuncNames)
    {
        auto func = layout->findFunctionByName(name);
        SLANG_CHECK_ABORT(func != nullptr);
        auto specFunc = func->specializeWithArgTypes(1, argTypes);
        SLANG_CHECK_ABORT(specFunc != nullptr);
        SLANG_CHECK(getTypeFullName(specFunc->getReturnType()) == "float");
    }

    auto writeBack = layout->findFunctionByName("writeBack");
    SLANG_CHECK_ABORT(writeBack != nullptr);
    auto specWriteBack = writeBack->specializeWithArgTypes(2, argTypes);
    SLANG_CHECK_ABORT(specWriteBack != nullptr);
    SLANG_CHECK(getTypeFullName(specWriteBack->getReturnType()) == "float");
}

// Verify reflection specialization for parameter modes that can use the caller's storage.
// Inference selects the opened payload type. An explicit `dyn IFoo` argument fixes the parameter
// type to the box. We exercise both paths with `IFoo` from name lookup and `dyn IFoo` from a field.
SLANG_UNIT_TEST(functionReflectionSpecializeInterfaceArgumentsAcrossParameterModes, NoRenderApi)
{
    const char* source = R"(
        interface IFoo { int get(); }
        struct Holder { dyn IFoo value; }

        public int readShared<T>(int value, groupshared T x) { return value; }
        public int readSharedConst<T>(int value, const groupshared T x) { return value; }

        // The test only inspects function metadata, so the body leaves `x` uninitialized.
        #pragma warning(disable: 41018)
        public int passOut<T>(int value, out T x) { return value; }
        #pragma warning(default: 41018)

        public int passInOut<T>(int value, inout T x) { return value; }
        public int passRef<T>(int value, __ref T x) { return value; }
        public int passRefReadOnly<T>(int value, __ref_readonly T x) { return value; }
        public int passRefWriteOnly<T>(int value, __ref_writeonly T x) { return value; }
        public int passConstRef<T>(int value, __constref T x) { return value; }

        public int readSharedConstrained<T : IFoo>(int value, groupshared T x) { return value; }
        )";

    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK_ABORT(
        slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef()) == SLANG_OK);
    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_HLSL;
    targetDesc.profile = globalSession->findProfile("sm_5_0");

    // The read-only and write-only reference modifiers are experimental. Under Slang 2026,
    // reflection can form a box from bare interface metadata when resolving a call.
    const slang::CompilerOptionEntry options[] = {
        {.name = slang::CompilerOptionName::ExperimentalFeature, .value = {.intValue0 = 1}},
        {.name = slang::CompilerOptionName::LanguageVersion,
         .value = {.intValue0 = SLANG_LANGUAGE_VERSION_2026}},
    };
    slang::SessionDesc sessionDesc = {};
    sessionDesc.targetCount = 1;
    sessionDesc.targets = &targetDesc;
    sessionDesc.compilerOptionEntryCount = SLANG_COUNT_OF(options);
    sessionDesc.compilerOptionEntries = options;
    ComPtr<slang::ISession> session;
    SLANG_CHECK_ABORT(globalSession->createSession(sessionDesc, session.writeRef()) == SLANG_OK);

    auto module = session->loadModuleFromSourceString(
        "groupsharedInterface",
        "groupshared-interface.slang",
        source);
    SLANG_CHECK_ABORT(module != nullptr);
    auto layout = module->getLayout();
    SLANG_CHECK_ABORT(layout != nullptr);

    auto interfaceType = layout->findTypeByName("IFoo");
    SLANG_CHECK_ABORT(interfaceType != nullptr);
    auto boxType = layout->findTypeByName("dyn IFoo");
    SLANG_CHECK_ABORT(boxType != nullptr);
    auto holderType = layout->findTypeByName("Holder");
    SLANG_CHECK_ABORT(holderType != nullptr);
    auto valueField = holderType->getFieldByIndex(0);
    SLANG_CHECK_ABORT(valueField != nullptr);
    auto fieldType = valueField->getType();
    SLANG_CHECK_ABORT(fieldType == boxType);
    auto intType = layout->findTypeByName("int");
    SLANG_CHECK_ABORT(intType != nullptr);

    slang::TypeReflection* reflectedTypes[] = {interfaceType, fieldType};
    // Each function is tested with an inferred type and an explicit box type argument.
    struct FunctionCase
    {
        const char* name;
        bool requiresConformanceToIFoo = false;
    };
    const FunctionCase functionCases[] = {
        {"readShared"},
        {"readSharedConst"},
        {"passOut"},
        {"passInOut"},
        {"passRef"},
        {"passRefReadOnly"},
        {"passRefWriteOnly"},
        {"passConstRef"},
        {.name = "readSharedConstrained", .requiresConformanceToIFoo = true},
    };
    for (const auto& functionCase : functionCases)
    {
        for (bool specifyBoxType : {true, false})
        {
            String lookupName = functionCase.name;
            if (specifyBoxType)
                lookupName.append("<dyn IFoo>");
            auto function = layout->findFunctionByName(lookupName.getBuffer());
            if (specifyBoxType && functionCase.requiresConformanceToIFoo)
            {
                // The box stores the payload's conformance. The constraint applies to `T` itself.
                SLANG_CHECK(function == nullptr);
                continue;
            }
            SLANG_CHECK_ABORT(function != nullptr);

            for (auto reflectedType : reflectedTypes)
            {
                slang::TypeReflection* argTypes[] = {intType, reflectedType};
                auto specializedFunction = function->specializeWithArgTypes(2, argTypes);
                SLANG_CHECK_ABORT(specializedFunction != nullptr);
                auto returnType = specializedFunction->getReturnType();
                SLANG_CHECK_ABORT(returnType != nullptr);
                SLANG_CHECK(getTypeFullName(returnType) == "int");

                auto parameter = specializedFunction->getParameterByIndex(1);
                SLANG_CHECK_ABORT(parameter != nullptr);
                auto parameterType = parameter->getType();
                SLANG_CHECK_ABORT(parameterType != nullptr);
                if (specifyBoxType)
                {
                    SLANG_CHECK(parameterType == boxType);
                }
                else
                {
                    // Inference selects the opened payload type, a strict subtype of `IFoo`.
                    SLANG_CHECK(layout->isSubType(parameterType, interfaceType));
                    SLANG_CHECK(!layout->isSubType(interfaceType, parameterType));
                }
            }
        }
    }
}

// Test that findFunctionByNameInType finds all functions with the same name but different
// signatures
SLANG_UNIT_TEST(findFunctionByNameInType, NoRenderApi)
{
    // Test shader with extensions that have functions with same name but different signatures
    const char* userSourceBody = R"(
        public interface IModel<float:IDifferentiable>
        {
            public float forward(float x);
        }

        interface IScalarActivation<float:IDifferentiable> {}

        public extension<float:IDifferentiable, Act:IScalarActivation<float>> Act: IModel<float>
        {
            public float forward(float x) { return x;}
        }

        public struct MyStruct<float:IDifferentiable>: IScalarActivation<float> {}

        public extension<float:IDifferentiable> MyStruct<float>: IModel<float[2]>
        {
            public float[2] forward(float[2] x) { return x;}
        }

        [shader("compute")]
        void computeMain(uint3 tid: SV_DispatchThreadID)
        {
        }
        )";

    auto moduleName = "moduleH" + String(Process::getId());
    String userSource = "import " + moduleName + ";\n" + userSourceBody;
    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK(slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef()) == SLANG_OK);
    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_HLSL;
    targetDesc.profile = globalSession->findProfile("sm_5_0");
    slang::SessionDesc sessionDesc = {};
    sessionDesc.targetCount = 1;
    sessionDesc.targets = &targetDesc;
    ComPtr<slang::ISession> session;
    SLANG_CHECK(globalSession->createSession(sessionDesc, session.writeRef()) == SLANG_OK);

    ComPtr<slang::IBlob> diagnosticBlob;
    auto module = session->loadModuleFromSourceString(
        "test_module",
        "test_module.slang",
        userSourceBody,
        diagnosticBlob.writeRef());
    SLANG_CHECK(module != nullptr);

    auto myStructType = module->getLayout()->findTypeByName("MyStruct<float>");
    SLANG_CHECK_ABORT(myStructType != nullptr);

    // Try to find the "forward" function in MyStruct<float>
    // This should find functions with different signatures from both extensions:
    // 1. float forward(float x) from the generic extension Act: IModel<float>
    // 2. float[2] forward(float[2] x) from the MyStruct-specific extension MyStruct<float>:
    // IModel<float[2]>
    auto forwardFunc = module->getLayout()->findFunctionByNameInType(myStructType, "forward");

    // With the fix, this should find functions with different signatures
    SLANG_CHECK(forwardFunc != nullptr);

    // The function should be overloaded since there are multiple functions with different
    // signatures
    if (forwardFunc->isOverloaded())
    {
        // If it's overloaded, verify we can access both variants
        SLANG_CHECK(forwardFunc->getOverloadCount() >= 2);

        // We should be able to find both:
        // - One with float parameter type (from generic extension)
        // - One with float[2] parameter type (from MyStruct-specific extension)
        bool foundFloatParam = false;
        bool foundFloatArrayParam = false;

        for (int i = 0; i < forwardFunc->getOverloadCount(); i++)
        {
            auto overload = forwardFunc->getOverload(i);
            // Check that each overload has the correct name
            SLANG_CHECK(UnownedStringSlice(overload->getName()) == "forward");
            if (overload->getParameterCount() > 0)
            {
                auto paramTypeName = overload->getParameterByIndex(0)->getType()->getName();
                if (strstr(paramTypeName, "Array"))
                {
                    foundFloatArrayParam = true;
                }
                else if (strstr(paramTypeName, "float"))
                {
                    foundFloatParam = true;
                }
            }
        }

        // Both variants should be found
        SLANG_CHECK(foundFloatParam);
        SLANG_CHECK(foundFloatArrayParam);
    }
    else
    {
        // The function should be overloaded since there are multiple functions with different
        // signatures. If it's not overloaded, the fix didn't work properly.
        SLANG_CHECK_ABORT(false && "Expected function to be overloaded with multiple signatures");
    }
}


SLANG_UNIT_TEST(findFunctionByNameGenericOverload, NoRenderApi)
{
    // Test shader with extensions that have functions with same name but different signatures
    const char* userSourceBody = R"(

        void myFunc<T>(T value)
        {}

        void myFunc<T>(T value, T value1)
        {}

        struct MyType<U>
        {
            void myFunc<T>(T value)
            {}

            void myFunc<T>(T value, T value1)
            {}
        }

        [shader("compute")]
        void computeMain(uint3 tid: SV_DispatchThreadID)
        {
        }
        )";

    auto moduleName = "moduleH" + String(Process::getId());
    String userSource = "import " + moduleName + ";\n" + userSourceBody;
    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK(slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef()) == SLANG_OK);
    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_HLSL;
    targetDesc.profile = globalSession->findProfile("sm_5_0");
    slang::SessionDesc sessionDesc = {};
    sessionDesc.targetCount = 1;
    sessionDesc.targets = &targetDesc;
    ComPtr<slang::ISession> session;
    SLANG_CHECK(globalSession->createSession(sessionDesc, session.writeRef()) == SLANG_OK);

    ComPtr<slang::IBlob> diagnosticBlob;
    auto module = session->loadModuleFromSourceString(
        "test_module",
        "test_module.slang",
        userSourceBody,
        diagnosticBlob.writeRef());
    SLANG_CHECK(module != nullptr);

    int testCount = 2;
    for (int i = 0; i < testCount; i++)
    {
        slang::FunctionReflection* myFunctionType = nullptr;
        if (i == 0)
        {
            // test the global generic function overloads
            myFunctionType = module->getLayout()->findFunctionByName("myFunc<int>");
            SLANG_CHECK_ABORT(myFunctionType != nullptr);
        }
        else
        {

            // test the generic function overloads inside a generic struct
            auto myStructType = module->getLayout()->findTypeByName("MyType<float>");
            SLANG_CHECK_ABORT(myStructType != nullptr);

            myFunctionType =
                module->getLayout()->findFunctionByNameInType(myStructType, "myFunc<int>");
            SLANG_CHECK_ABORT(myFunctionType != nullptr);
        }

        // The function should be overloaded since there are multiple functions with different
        // signatures
        if (myFunctionType->isOverloaded())
        {
            // If it's overloaded, verify we can access both variants
            SLANG_CHECK(myFunctionType->getOverloadCount() >= 2);

            for (int i = 0; i < myFunctionType->getOverloadCount(); i++)
            {
                auto overload = myFunctionType->getOverload(i);

                for (int j = 0; j < overload->getParameterCount(); j++)
                {
                    auto paramTypeName = overload->getParameterByIndex(j)->getType()->getName();
                    if (strcmp(paramTypeName, "int") != 0)
                    {
                        SLANG_CHECK(false && "Expected different parameter signatures");
                    }
                }
            }
        }
        else
        {
            // The function should be overloaded since there are multiple functions with different
            // signatures. If it's not overloaded, the fix didn't work properly.
            SLANG_CHECK_ABORT(
                false && "Expected function to be overloaded with multiple signatures");
        }
    }
}
