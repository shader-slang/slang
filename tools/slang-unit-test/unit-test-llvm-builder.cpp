// unit-test-llvm-builder.cpp

#include "compiler-core/slang-artifact-associated.h"
#include "compiler-core/slang-artifact.h"
#include "compiler-core/slang-target-c-calling-convention.h"
#include "core/slang-com-object.h"
#include "core/slang-string.h"
#include "slang-com-ptr.h"
#include "slang-llvm/slang-llvm-builder.h"
#include "slang.h"
#include "unit-test-slang-llvm.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;
using SlangUnitTest::loadSlangLLVM;

// The tests in this file call the `slang-llvm` library the way the LLVM emitter of the compiler
// does: they create an `ILLVMBuilder`, build a module with its methods, and look at the LLVM IR,
// at the object code, or at what the code does after the JIT has loaded it. They cover what a
// library with `createLLVMBuilder_V4` adds to a library of version 3, and they do not depend on
// the code that the compiler emits.

namespace
{

using CreateBuilderFunc = SlangResult (*)(
    const SlangUUID& intfGuid,
    ILLVMBuilder** out,
    LLVMBuilderOptions options,
    IArtifact** outErrorArtifact);

using GetTargetCCallingConventionFunc =
    SlangResult (*)(CharSlice targetTriple, TargetCCallingConvention* out);

const char* const kWindowsX64Triple = "x86_64-pc-windows-msvc";
const char* const kLinuxX64Triple = "x86_64-unknown-linux-gnu";

// Returns the text of the diagnostics of `artifact`, which is what the library returns in place
// of its output when a call fails.
String getDiagnosticText(IArtifact* artifact)
{
    StringBuilder text;
    if (artifact)
    {
        if (auto diagnostics = findAssociatedRepresentation<IArtifactDiagnostics>(artifact))
        {
            for (Index i = 0; i < diagnostics->getCount(); ++i)
                text << diagnostics->getAt(i)->text.begin() << "\n";
        }
    }
    return text.produceString();
}

// Reports the diagnostics of `artifact` as the reason of a test failure.
void reportDiagnostics(IArtifact* artifact)
{
    const String text = getDiagnosticText(artifact);
    if (text.getLength())
        getTestReporter()->message(TestMessageType::TestFailure, text.getBuffer());
}

// Creates a builder with the function `createBuilderFuncName` of `library`, for code of `target`
// on `targetTriple`, where an empty triple stands for the host.
ComPtr<ILLVMBuilder> createBuilder(
    ISlangSharedLibrary* library,
    const char* createBuilderFuncName,
    SlangCompileTarget target,
    const char* targetTriple)
{
    auto createBuilderFunc = (CreateBuilderFunc)library->findFuncByName(createBuilderFuncName);
    SLANG_CHECK_ABORT(createBuilderFunc != nullptr);

    // The builder does not optimize the module, so the module holds the instructions as the test
    // emits them, and it fails for a module that the LLVM verifier rejects.
    LLVMBuilderOptions options = {};
    options.target = target;
    options.targetTriple = CharSlice(targetTriple);
    options.cpu = CharSlice("generic");
    options.optLevel = SLANG_OPTIMIZATION_LEVEL_NONE;
    options.debugLevel = SLANG_DEBUG_INFO_LEVEL_NONE;
    options.fp32DenormalMode = SLANG_FP_DENORM_MODE_ANY;
    options.fp64DenormalMode = SLANG_FP_DENORM_MODE_ANY;
    options.fpMode = SLANG_FLOATING_POINT_MODE_DEFAULT;
    options.verifyModule = true;

    ComPtr<ILLVMBuilder> builder;
    ComPtr<IArtifact> errorArtifact;
    const SlangResult result = createBuilderFunc(
        ILLVMBuilder::getTypeGuid(),
        builder.writeRef(),
        options,
        errorArtifact.writeRef());
    reportDiagnostics(errorArtifact);
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(result) && builder && !errorArtifact);
    return builder;
}

ComPtr<ILLVMBuilder> createBuilder(
    ISlangSharedLibrary* library,
    SlangCompileTarget target,
    const char* targetTriple)
{
    return createBuilder(library, "createLLVMBuilder_V4", target, targetTriple);
}

// Text or bytes that the library generated. A failed check reports the text once, so that the
// log of the test shows what the library generated instead.
struct GeneratedCode
{
    ComPtr<ISlangBlob> blob;
    bool isText = false;
    bool isReported = false;

    void check(bool shouldContain, const char* part, const char* file, int line)
    {
        const UnownedStringSlice code((const char*)blob->getBufferPointer(), blob->getBufferSize());
        const bool succeeded = (code.indexOf(UnownedStringSlice(part)) >= 0) == shouldContain;
        getTestReporter()->addResultWithLocation(succeeded, part, file, line);
        if (!succeeded && isText && !isReported)
        {
            isReported = true;
            getTestReporter()->message(TestMessageType::TestFailure, String(code).getBuffer());
        }
    }
};

#define CHECK_CONTAINS(code, part) (code).check(true, part, __FILE__, __LINE__)
#define CHECK_LACKS(code, part) (code).check(false, part, __FILE__, __LINE__)

// Returns the LLVM IR of the module of `builder` as text. The builder is finished afterwards.
GeneratedCode generateAssembly(ILLVMBuilder* builder)
{
    ComPtr<IArtifact> artifact;
    const SlangResult result = builder->generateAssembly(artifact.writeRef());
    if (SLANG_FAILED(result))
        reportDiagnostics(artifact);
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(result) && artifact);

    GeneratedCode code;
    code.isText = true;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(artifact->loadBlob(ArtifactKeep::No, code.blob.writeRef())));
    return code;
}

// Returns the object file of the module of `builder`. The builder is finished afterwards.
GeneratedCode generateObjectCode(ILLVMBuilder* builder)
{
    ComPtr<IArtifact> artifact;
    const SlangResult result = builder->generateObjectCode(artifact.writeRef());
    if (SLANG_FAILED(result))
        reportDiagnostics(artifact);
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(result) && artifact);

    GeneratedCode code;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(artifact->loadBlob(ArtifactKeep::No, code.blob.writeRef())));
    return code;
}

// Loads the code of the module of `builder` with the JIT, and returns the library of the loaded
// code. The builder is finished afterwards.
ComPtr<ISlangSharedLibrary> generateJITLibrary(ILLVMBuilder* builder)
{
    ComPtr<IArtifact> artifact;
    const SlangResult result = builder->generateJITLibrary(artifact.writeRef());
    if (SLANG_FAILED(result))
        reportDiagnostics(artifact);
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(result) && artifact);

    ComPtr<ISlangSharedLibrary> library;
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(artifact->loadSharedLibrary(ArtifactKeep::No, library.writeRef())));
    return library;
}

// Declares the function `name` of `funcType` with `attributes` and starts its body. Without
// other attributes, other object files of the image can refer to the function, which a function
// that the test looks up in the JIT needs.
LLVMInst* beginFunction(
    ILLVMBuilder* builder,
    LLVMType* funcType,
    const char* name,
    uint32_t attributes = SLANG_LLVM_FUNC_ATTR_EXTERNALLYVISIBLE)
{
    LLVMInst* func = builder->declareFunction(funcType, CharSlice(name), attributes);
    builder->beginFunction(func, nullptr);
    builder->insertIntoBlock(builder->emitBlock(func));
    return func;
}

// Returns argument `index` of `func` after giving it `name`, which the LLVM IR then shows.
LLVMInst* getNamedArg(ILLVMBuilder* builder, LLVMInst* func, int index, const char* name)
{
    LLVMInst* arg = builder->getFunctionArg(func, index);
    builder->setArgInfo(arg, CharSlice(name), SLANG_LLVM_ATTR_NONE);
    return arg;
}

template<typename T, size_t N>
Slice<T> sliceOf(T (&array)[N])
{
    return Slice<T>(array, Count(N));
}

// Emits a function that nothing calls, as the first function of a module for the JIT. The
// function check of UBSan reads the bytes in front of a function that is called through a
// pointer, and the JIT does not have to map memory in front of the first function of the code.
void emitLeadingFunction(ILLVMBuilder* builder)
{
    LLVMInst* func = beginFunction(
        builder,
        builder->getFunctionType(builder->getVoidType(), Slice<LLVMType*>()),
        "leadingFunction");
    builder->emitReturn();
    builder->endFunction(func);
}

// Emits `i32 <name>(i32 value) { return value; }` with `attributes`.
void emitIdentityFunction(ILLVMBuilder* builder, const char* name, uint32_t attributes)
{
    LLVMType* int32Type = builder->getIntType(32);
    LLVMType* paramTypes[] = {int32Type};
    LLVMInst* func = beginFunction(
        builder,
        builder->getFunctionType(int32Type, sliceOf(paramTypes)),
        name,
        attributes);
    builder->emitReturn(builder->getFunctionArg(func, 0));
    builder->endFunction(func);
}

// Emits a module that asks the linker for a symbol alias, and that has two functions that the
// image exports and one that it does not. `exportedOnlyFunction` has the attribute for the export
// alone, which stands for an externally visible function as well.
void emitModuleWithLinkerOptions(ILLVMBuilder* builder)
{
    builder->addSymbolAlias(CharSlice("memcpy"), CharSlice("slangRT_memcpy"));
    emitIdentityFunction(
        builder,
        "exportedFunction",
        SLANG_LLVM_FUNC_ATTR_EXTERNALLYVISIBLE | SLANG_LLVM_FUNC_ATTR_EXPORTED);
    emitIdentityFunction(builder, "exportedOnlyFunction", SLANG_LLVM_FUNC_ATTR_EXPORTED);
    emitIdentityFunction(builder, "visibleFunction", SLANG_LLVM_FUNC_ATTR_EXTERNALLYVISIBLE);
}

// A shared library that defines one symbol, and that tells when it is destroyed.
class OneSymbolLibrary : public ComBaseObject, public ISlangSharedLibrary
{
public:
    SLANG_COM_BASE_IUNKNOWN_ALL

    OneSymbolLibrary(const char* symbolName, void* symbolAddress, bool* outIsDestroyed)
        : symbolName(symbolName), symbolAddress(symbolAddress), outIsDestroyed(outIsDestroyed)
    {
    }

    ~OneSymbolLibrary() { *outIsDestroyed = true; }

    SLANG_NO_THROW void* SLANG_MCALL castAs(const SlangUUID& guid) SLANG_OVERRIDE
    {
        return getInterface(guid);
    }

    SLANG_NO_THROW void* SLANG_MCALL findSymbolAddressByName(char const* name) SLANG_OVERRIDE
    {
        return UnownedStringSlice(name) == UnownedStringSlice(symbolName) ? symbolAddress : nullptr;
    }

private:
    ISlangUnknown* getInterface(const Guid& guid)
    {
        if (guid == ISlangUnknown::getTypeGuid() || guid == ISlangCastable::getTypeGuid() ||
            guid == ISlangSharedLibrary::getTypeGuid())
            return static_cast<ISlangSharedLibrary*>(this);
        return nullptr;
    }

    const char* symbolName;
    void* symbolAddress;
    bool* outIsDestroyed;
};

// The argument of the last call of `hostRuntimeFunction`.
int32_t gHostRuntimeFunctionArg = 0;

// The function that stands for a function of `slang-rt` in the tests of the JIT.
int32_t hostRuntimeFunction(int32_t value)
{
    gHostRuntimeFunctionArg = value;
    return value + 100;
}

const char* const kRuntimeFunctionName = "slangTestRuntimeFunction";

// Emits a module whose code needs the function `kRuntimeFunctionName`, which the module does
// not define: an initializer of the module calls it with 41, and `callRuntimeFunction` passes
// its argument on to it.
void emitModuleThatNeedsRuntimeFunction(ILLVMBuilder* builder)
{
    emitLeadingFunction(builder);

    LLVMType* int32Type = builder->getIntType(32);
    LLVMType* paramTypes[] = {int32Type};
    LLVMType* funcType = builder->getFunctionType(int32Type, sliceOf(paramTypes));
    LLVMInst* runtimeFunction = builder->declareFunction(
        funcType,
        CharSlice(kRuntimeFunctionName),
        SLANG_LLVM_FUNC_ATTR_EXTERNALLYVISIBLE);

    LLVMInst* initializer = builder->declareGlobalConstructor();
    builder->beginFunction(initializer, nullptr);
    builder->insertIntoBlock(builder->emitBlock(initializer));
    LLVMInst* initializerArgs[] = {builder->getConstantInt(int32Type, 41)};
    builder->emitCall(runtimeFunction, sliceOf(initializerArgs));
    builder->emitReturn();
    builder->endFunction(initializer);

    LLVMInst* caller = beginFunction(builder, funcType, "callRuntimeFunction");
    LLVMInst* callerArgs[] = {builder->getFunctionArg(caller, 0)};
    builder->emitReturn(builder->emitCall(runtimeFunction, sliceOf(callerArgs)));
    builder->endFunction(caller);
}

int32_t addSeven(int32_t value)
{
    return value + 7;
}

} // namespace

// The compiler of a release before `createLLVMBuilder_V4` asks the library for
// `createLLVMBuilder_V3`, and a later compiler falls back to that function for code that needs
// no method of version 4, so the library keeps both functions, and both create a builder.
SLANG_UNIT_TEST(llvmBuilderVersions, NoRenderApi)
{
    ComPtr<ISlangSharedLibrary> library = loadSlangLLVM(unitTestContext->slangGlobalSession);

    for (const char* createBuilderFuncName : {"createLLVMBuilder_V3", "createLLVMBuilder_V4"})
    {
        ComPtr<ILLVMBuilder> builder =
            createBuilder(library, createBuilderFuncName, SLANG_HOST_LLVM_IR, kLinuxX64Triple);
        emitIdentityFunction(builder, "identity", SLANG_LLVM_FUNC_ATTR_EXTERNALLYVISIBLE);

        GeneratedCode ir = generateAssembly(builder);
        CHECK_CONTAINS(ir, "define i32 @identity(i32 %0)");
        CHECK_CONTAINS(ir, "ret i32 %0");
    }
}

// An image that does not link the C runtime library gets the C library functions that the object
// code refers to, such as `memcpy`, from `slang-rt` under another name, and `addSymbolAlias`
// records that for the linker. `SLANG_LLVM_FUNC_ATTR_EXPORTED` makes the image export a function.
// Only the COFF format carries either in the object file.
SLANG_UNIT_TEST(llvmBuilderLinkerOptions, NoRenderApi)
{
    ComPtr<ISlangSharedLibrary> library = loadSlangLLVM(unitTestContext->slangGlobalSession);

    // In the LLVM IR of a COFF target, the alias is an option for the linker, and an exported
    // function has the storage class that makes the object file ask for its export. LLVM allows
    // that storage class only on a function with external linkage.
    {
        ComPtr<ILLVMBuilder> builder =
            createBuilder(library, SLANG_HOST_LLVM_IR, kWindowsX64Triple);
        emitModuleWithLinkerOptions(builder);

        GeneratedCode ir = generateAssembly(builder);
        CHECK_CONTAINS(ir, "!llvm.linker.options = !{!0}");
        CHECK_CONTAINS(ir, "!0 = !{!\"/alternatename:memcpy=slangRT_memcpy\"}");
        CHECK_CONTAINS(ir, "define dllexport i32 @exportedFunction(");
        CHECK_CONTAINS(ir, "define dllexport i32 @exportedOnlyFunction(");
        CHECK_CONTAINS(ir, "define i32 @visibleFunction(");
    }

    // The object file carries both as directives for the linker.
    {
        ComPtr<ILLVMBuilder> builder =
            createBuilder(library, SLANG_HOST_OBJECT_CODE, kWindowsX64Triple);
        emitModuleWithLinkerOptions(builder);

        GeneratedCode object = generateObjectCode(builder);
        CHECK_CONTAINS(object, "/alternatename:memcpy=slangRT_memcpy");
        CHECK_CONTAINS(object, "/EXPORT:exportedFunction");
        CHECK_CONTAINS(object, "/EXPORT:exportedOnlyFunction");
        CHECK_LACKS(object, "/EXPORT:visibleFunction");
    }

    // An ELF target has neither: the link decides which of the externally visible symbols a
    // shared library or an executable exports, and the builder adds no alias.
    {
        ComPtr<ILLVMBuilder> builder = createBuilder(library, SLANG_HOST_LLVM_IR, kLinuxX64Triple);
        emitModuleWithLinkerOptions(builder);

        GeneratedCode ir = generateAssembly(builder);
        CHECK_LACKS(ir, "llvm.linker.options");
        CHECK_LACKS(ir, "alternatename");
        CHECK_LACKS(ir, "dllexport");
        CHECK_CONTAINS(ir, "define i32 @exportedFunction(");
        CHECK_CONTAINS(ir, "define i32 @exportedOnlyFunction(");
        CHECK_CONTAINS(ir, "define i32 @visibleFunction(");
    }
}

// A global variable without a constant initializer is zero until code stores a value, as an
// object with static storage is in C++, because code that runs during global initialization can
// read the variable before its own initializer has run.
SLANG_UNIT_TEST(llvmBuilderGlobalVariableIsZero, NoRenderApi)
{
    ComPtr<ISlangSharedLibrary> library = loadSlangLLVM(unitTestContext->slangGlobalSession);

    // Emits a global variable of four bytes and `i32 readGlobal()`, which returns its value.
    auto emitModule = [](ILLVMBuilder* builder)
    {
        emitLeadingFunction(builder);

        LLVMInst* global = builder->declareGlobalVariable(int64_t(4), int64_t(4), true);
        builder->setName(global, CharSlice("globalVariable"));

        LLVMType* int32Type = builder->getIntType(32);
        LLVMInst* func = beginFunction(
            builder,
            builder->getFunctionType(int32Type, Slice<LLVMType*>()),
            "readGlobal");
        builder->emitReturn(builder->emitLoad(int32Type, global, 4));
        builder->endFunction(func);
    };

    {
        ComPtr<ILLVMBuilder> builder = createBuilder(library, SLANG_HOST_LLVM_IR, kLinuxX64Triple);
        emitModule(builder);

        GeneratedCode ir = generateAssembly(builder);
        CHECK_CONTAINS(ir, "@globalVariable = global [4 x i8] zeroinitializer, align 4");
        CHECK_LACKS(ir, "poison");
    }

    {
        ComPtr<ILLVMBuilder> builder = createBuilder(library, SLANG_HOST_HOST_CALLABLE, "");
        emitModule(builder);

        ComPtr<ISlangSharedLibrary> jitLibrary = generateJITLibrary(builder);
        auto readGlobal = (int32_t(*)())jitLibrary->findFuncByName("readGlobal");
        SLANG_CHECK_ABORT(readGlobal != nullptr);
        SLANG_CHECK(readGlobal() == 0);
    }
}

// The atomic operations of Slang, and the reference count of an object, become the atomic
// instructions of LLVM.
SLANG_UNIT_TEST(llvmBuilderAtomicOperations, NoRenderApi)
{
    ComPtr<ISlangSharedLibrary> library = loadSlangLLVM(unitTestContext->slangGlobalSession);

    // Every operation and every memory order has its instruction in the LLVM IR.
    {
        ComPtr<ILLVMBuilder> builder = createBuilder(library, SLANG_HOST_LLVM_IR, kLinuxX64Triple);

        LLVMType* int32Type = builder->getIntType(32);
        LLVMType* floatType = builder->getFloatType(32);
        LLVMType* paramTypes[] = {builder->getPointerType(), int32Type, floatType};
        LLVMInst* func = beginFunction(
            builder,
            builder->getFunctionType(builder->getVoidType(), sliceOf(paramTypes)),
            "atomicOperations");
        LLVMInst* p = getNamedArg(builder, func, 0, "p");
        LLVMInst* v = getNamedArg(builder, func, 1, "v");
        LLVMInst* f = getNamedArg(builder, func, 2, "f");

        builder->emitAtomicLoad(int32Type, p, 4, LLVMAtomicOrdering::Relaxed);
        builder->emitAtomicLoad(int32Type, p, 4, LLVMAtomicOrdering::Acquire);
        builder->emitAtomicLoad(int32Type, p, 4, LLVMAtomicOrdering::SequentiallyConsistent);
        builder->emitAtomicStore(v, p, 4, LLVMAtomicOrdering::Relaxed);
        builder->emitAtomicStore(v, p, 4, LLVMAtomicOrdering::Release);
        builder->emitAtomicStore(v, p, 4, LLVMAtomicOrdering::SequentiallyConsistent);

        const auto relaxed = LLVMAtomicOrdering::Relaxed;
        typedef LLVMAtomicReadModifyWriteOp Op;
        builder->emitAtomicReadModifyWrite(Op::Add, p, v, 4, LLVMAtomicOrdering::AcquireRelease);
        builder->emitAtomicReadModifyWrite(Op::Sub, p, v, 4, relaxed);
        builder->emitAtomicReadModifyWrite(Op::Exchange, p, v, 4, relaxed);
        builder->emitAtomicReadModifyWrite(Op::And, p, v, 4, relaxed);
        builder->emitAtomicReadModifyWrite(Op::Or, p, v, 4, relaxed);
        builder->emitAtomicReadModifyWrite(Op::Xor, p, v, 4, relaxed);
        builder->emitAtomicReadModifyWrite(Op::Min, p, v, 4, relaxed, true);
        builder->emitAtomicReadModifyWrite(Op::Min, p, v, 4, relaxed, false);
        builder->emitAtomicReadModifyWrite(Op::Max, p, v, 4, relaxed, true);
        builder->emitAtomicReadModifyWrite(Op::Max, p, v, 4, relaxed, false);
        builder->emitAtomicReadModifyWrite(Op::Add, p, f, 4, relaxed);
        builder->emitAtomicReadModifyWrite(Op::Sub, p, f, 4, relaxed);
        builder->emitAtomicReadModifyWrite(Op::Exchange, p, f, 4, relaxed);
        builder->emitAtomicReadModifyWrite(Op::Min, p, f, 4, relaxed);
        builder->emitAtomicReadModifyWrite(Op::Max, p, f, 4, relaxed);

        builder->emitAtomicCompareExchange(
            p,
            v,
            builder->getConstantInt(int32Type, 7),
            4,
            LLVMAtomicOrdering::AcquireRelease,
            LLVMAtomicOrdering::Acquire);
        builder->emitAtomicCompareExchange(
            p,
            f,
            builder->getConstantFloat(floatType, 2.0),
            4,
            LLVMAtomicOrdering::SequentiallyConsistent,
            LLVMAtomicOrdering::Relaxed);
        builder->emitReturn();
        builder->endFunction(func);

        GeneratedCode ir = generateAssembly(builder);
        CHECK_CONTAINS(ir, "load atomic i32, ptr %p monotonic, align 4");
        CHECK_CONTAINS(ir, "load atomic i32, ptr %p acquire, align 4");
        CHECK_CONTAINS(ir, "load atomic i32, ptr %p seq_cst, align 4");
        CHECK_CONTAINS(ir, "store atomic i32 %v, ptr %p monotonic, align 4");
        CHECK_CONTAINS(ir, "store atomic i32 %v, ptr %p release, align 4");
        CHECK_CONTAINS(ir, "store atomic i32 %v, ptr %p seq_cst, align 4");
        CHECK_CONTAINS(ir, "atomicrmw add ptr %p, i32 %v acq_rel, align 4");
        CHECK_CONTAINS(ir, "atomicrmw sub ptr %p, i32 %v monotonic, align 4");
        CHECK_CONTAINS(ir, "atomicrmw xchg ptr %p, i32 %v monotonic, align 4");
        CHECK_CONTAINS(ir, "atomicrmw and ptr %p, i32 %v monotonic, align 4");
        CHECK_CONTAINS(ir, "atomicrmw or ptr %p, i32 %v monotonic, align 4");
        CHECK_CONTAINS(ir, "atomicrmw xor ptr %p, i32 %v monotonic, align 4");
        CHECK_CONTAINS(ir, "atomicrmw min ptr %p, i32 %v monotonic, align 4");
        CHECK_CONTAINS(ir, "atomicrmw umin ptr %p, i32 %v monotonic, align 4");
        CHECK_CONTAINS(ir, "atomicrmw max ptr %p, i32 %v monotonic, align 4");
        CHECK_CONTAINS(ir, "atomicrmw umax ptr %p, i32 %v monotonic, align 4");
        CHECK_CONTAINS(ir, "atomicrmw fadd ptr %p, float %f monotonic, align 4");
        CHECK_CONTAINS(ir, "atomicrmw fsub ptr %p, float %f monotonic, align 4");
        CHECK_CONTAINS(ir, "atomicrmw xchg ptr %p, float %f monotonic, align 4");
        CHECK_CONTAINS(ir, "atomicrmw fmin ptr %p, float %f monotonic, align 4");
        CHECK_CONTAINS(ir, "atomicrmw fmax ptr %p, float %f monotonic, align 4");
        CHECK_CONTAINS(ir, "cmpxchg ptr %p, i32 %v, i32 7 acq_rel acquire, align 4");

        // LLVM compares and exchanges the integer that has the bits of a floating-point number.
        CHECK_CONTAINS(ir, "bitcast float %f to i32");
        CHECK_CONTAINS(ir, "seq_cst monotonic, align 4");
        CHECK_CONTAINS(ir, "to float");
    }

    // The code does what the operations say, and gives the value from before.
    {
        ComPtr<ILLVMBuilder> builder = createBuilder(library, SLANG_HOST_HOST_CALLABLE, "");
        emitLeadingFunction(builder);

        LLVMType* ptrType = builder->getPointerType();
        LLVMType* int32Type = builder->getIntType(32);
        LLVMType* floatType = builder->getFloatType(32);
        const auto order = LLVMAtomicOrdering::SequentiallyConsistent;
        typedef LLVMAtomicReadModifyWriteOp Op;

        // Emits `i32 <name>(ptr p, i32 v)`, which applies `op` to `*p` and `v`.
        auto emitReadModifyWrite = [&](const char* name, Op op, bool valueIsSigned)
        {
            LLVMType* paramTypes[] = {ptrType, int32Type};
            LLVMInst* func = beginFunction(
                builder,
                builder->getFunctionType(int32Type, sliceOf(paramTypes)),
                name);
            builder->emitReturn(builder->emitAtomicReadModifyWrite(
                op,
                builder->getFunctionArg(func, 0),
                builder->getFunctionArg(func, 1),
                4,
                order,
                valueIsSigned));
            builder->endFunction(func);
        };
        emitReadModifyWrite("atomicAdd", Op::Add, false);
        emitReadModifyWrite("atomicExchange", Op::Exchange, false);
        emitReadModifyWrite("atomicMinSigned", Op::Min, true);
        emitReadModifyWrite("atomicMinUnsigned", Op::Min, false);

        // Emits `<type> <name>(ptr p, <type> expected, <type> desired)`.
        auto emitCompareExchange = [&](const char* name, LLVMType* type)
        {
            LLVMType* paramTypes[] = {ptrType, type, type};
            LLVMInst* func =
                beginFunction(builder, builder->getFunctionType(type, sliceOf(paramTypes)), name);
            builder->emitReturn(builder->emitAtomicCompareExchange(
                builder->getFunctionArg(func, 0),
                builder->getFunctionArg(func, 1),
                builder->getFunctionArg(func, 2),
                4,
                order,
                order));
            builder->endFunction(func);
        };
        emitCompareExchange("atomicCompareExchange", int32Type);
        emitCompareExchange("atomicCompareExchangeFloat", floatType);

        {
            LLVMType* paramTypes[] = {ptrType, floatType};
            LLVMInst* func = beginFunction(
                builder,
                builder->getFunctionType(floatType, sliceOf(paramTypes)),
                "atomicAddFloat");
            builder->emitReturn(builder->emitAtomicReadModifyWrite(
                Op::Add,
                builder->getFunctionArg(func, 0),
                builder->getFunctionArg(func, 1),
                4,
                order));
            builder->endFunction(func);
        }

        // `i32 atomicLoadThenStore(ptr p, i32 v)` returns `*p` and then stores `v` there.
        {
            LLVMType* paramTypes[] = {ptrType, int32Type};
            LLVMInst* func = beginFunction(
                builder,
                builder->getFunctionType(int32Type, sliceOf(paramTypes)),
                "atomicLoadThenStore");
            LLVMInst* p = builder->getFunctionArg(func, 0);
            LLVMInst* previous = builder->emitAtomicLoad(int32Type, p, 4, order);
            builder->emitAtomicStore(builder->getFunctionArg(func, 1), p, 4, order);
            builder->emitReturn(previous);
            builder->endFunction(func);
        }

        ComPtr<ISlangSharedLibrary> jitLibrary = generateJITLibrary(builder);

        typedef int32_t (*IntFunc)(int32_t*, int32_t);
        typedef int32_t (*IntCompareExchangeFunc)(int32_t*, int32_t, int32_t);
        typedef float (*FloatFunc)(float*, float);
        typedef float (*FloatCompareExchangeFunc)(float*, float, float);
        auto atomicAdd = (IntFunc)jitLibrary->findFuncByName("atomicAdd");
        auto atomicExchange = (IntFunc)jitLibrary->findFuncByName("atomicExchange");
        auto atomicMinSigned = (IntFunc)jitLibrary->findFuncByName("atomicMinSigned");
        auto atomicMinUnsigned = (IntFunc)jitLibrary->findFuncByName("atomicMinUnsigned");
        auto atomicCompareExchange =
            (IntCompareExchangeFunc)jitLibrary->findFuncByName("atomicCompareExchange");
        auto atomicCompareExchangeFloat =
            (FloatCompareExchangeFunc)jitLibrary->findFuncByName("atomicCompareExchangeFloat");
        auto atomicAddFloat = (FloatFunc)jitLibrary->findFuncByName("atomicAddFloat");
        auto atomicLoadThenStore = (IntFunc)jitLibrary->findFuncByName("atomicLoadThenStore");
        SLANG_CHECK_ABORT(
            atomicAdd && atomicExchange && atomicMinSigned && atomicMinUnsigned &&
            atomicCompareExchange && atomicCompareExchangeFloat && atomicAddFloat &&
            atomicLoadThenStore);

        int32_t value = 5;
        SLANG_CHECK(atomicAdd(&value, 3) == 5 && value == 8);
        SLANG_CHECK(atomicExchange(&value, 2) == 8 && value == 2);

        // -1 is the smallest of the two as a signed number, and the largest as an unsigned one.
        value = -1;
        SLANG_CHECK(atomicMinSigned(&value, 1) == -1 && value == -1);
        SLANG_CHECK(atomicMinUnsigned(&value, 1) == -1 && value == 1);

        // The exchange happens only when the memory holds the expected value.
        value = 8;
        SLANG_CHECK(atomicCompareExchange(&value, 8, 9) == 8 && value == 9);
        SLANG_CHECK(atomicCompareExchange(&value, 8, 10) == 9 && value == 9);

        float floatValue = 1.5f;
        SLANG_CHECK(atomicCompareExchangeFloat(&floatValue, 1.5f, 2.5f) == 1.5f);
        SLANG_CHECK(floatValue == 2.5f);
        SLANG_CHECK(atomicCompareExchangeFloat(&floatValue, 1.5f, 3.5f) == 2.5f);
        SLANG_CHECK(floatValue == 2.5f);
        SLANG_CHECK(atomicAddFloat(&floatValue, 2.0f) == 2.5f && floatValue == 4.5f);

        value = 4;
        SLANG_CHECK(atomicLoadThenStore(&value, 6) == 4 && value == 6);
    }
}

// The compiler gives a function that follows the C calling convention of the target a signature
// that holds an aggregate as a value in registers, for which it needs the types of an array and
// of a struct, or as a pointer that it marks for LLVM, on the function and on every call.
SLANG_UNIT_TEST(llvmBuilderCCallingConvention, NoRenderApi)
{
    ComPtr<ISlangSharedLibrary> library = loadSlangLLVM(unitTestContext->slangGlobalSession);

    {
        ComPtr<ILLVMBuilder> builder = createBuilder(library, SLANG_HOST_LLVM_IR, kLinuxX64Triple);

        LLVMType* voidType = builder->getVoidType();
        LLVMType* ptrType = builder->getPointerType();
        LLVMType* int8Type = builder->getIntType(8);
        LLVMType* int16Type = builder->getIntType(16);
        LLVMType* int64Type = builder->getIntType(64);
        const uint32_t visible = SLANG_LLVM_FUNC_ATTR_EXTERNALLYVISIBLE;

        // An aggregate in registers: a struct as the result and an array as a parameter.
        LLVMType* fieldTypes[] = {int64Type, builder->getFloatType(64)};
        LLVMType* registerParamTypes[] = {builder->getArrayType(int64Type, 2)};
        builder->declareFunction(
            builder->getFunctionType(
                builder->getStructType(sliceOf(fieldTypes)),
                sliceOf(registerParamTypes)),
            CharSlice("passInRegisters"),
            visible);

        // An aggregate in memory: the result through a pointer, and a parameter by value.
        LLVMType* memoryParamTypes[] = {ptrType, ptrType};
        LLVMInst* passInMemory = builder->declareFunction(
            builder->getFunctionType(voidType, sliceOf(memoryParamTypes)),
            CharSlice("passInMemory"),
            visible);
        builder->setArgStructReturn(passInMemory, 0, 24, 8);
        builder->setArgByValue(passInMemory, 1, 24, 8);

        // Integers that are narrower than a register.
        LLVMType* narrowParamTypes[] = {int8Type, int16Type};
        LLVMType* narrowFuncType = builder->getFunctionType(int8Type, sliceOf(narrowParamTypes));
        LLVMInst* passSigned =
            builder->declareFunction(narrowFuncType, CharSlice("passSigned"), visible);
        builder->setArgExtension(passSigned, 0, true);
        builder->setArgExtension(passSigned, 1, true);
        builder->setResultExtension(passSigned, true);
        LLVMInst* passUnsigned =
            builder->declareFunction(narrowFuncType, CharSlice("passUnsigned"), visible);
        builder->setArgExtension(passUnsigned, 0, false);
        builder->setArgExtension(passUnsigned, 1, false);
        builder->setResultExtension(passUnsigned, false);

        // The calls carry the same marks as the functions.
        LLVMType* callerParamTypes[] = {ptrType, ptrType, int8Type, int16Type};
        LLVMInst* caller = beginFunction(
            builder,
            builder->getFunctionType(voidType, sliceOf(callerParamTypes)),
            "caller");
        LLVMInst* memoryArgs[] = {
            getNamedArg(builder, caller, 0, "result"),
            getNamedArg(builder, caller, 1, "value")};
        LLVMInst* narrowArgs[] = {
            getNamedArg(builder, caller, 2, "a"),
            getNamedArg(builder, caller, 3, "b")};

        LLVMInst* memoryCall = builder->emitCall(passInMemory, sliceOf(memoryArgs));
        builder->setArgStructReturn(memoryCall, 0, 24, 8);
        builder->setArgByValue(memoryCall, 1, 24, 8);

        LLVMInst* signedCall = builder->emitCall(passSigned, sliceOf(narrowArgs));
        builder->setArgExtension(signedCall, 0, true);
        builder->setArgExtension(signedCall, 1, true);
        builder->setResultExtension(signedCall, true);

        LLVMInst* unsignedCall = builder->emitCall(passUnsigned, sliceOf(narrowArgs));
        builder->setArgExtension(unsignedCall, 0, false);
        builder->setArgExtension(unsignedCall, 1, false);
        builder->setResultExtension(unsignedCall, false);

        builder->emitReturn();
        builder->endFunction(caller);

        GeneratedCode ir = generateAssembly(builder);
        CHECK_CONTAINS(ir, "declare { i64, double } @passInRegisters([2 x i64])");
        CHECK_CONTAINS(
            ir,
            "declare void @passInMemory(ptr sret([24 x i8]) align 8, ptr byval([24 x i8]) align "
            "8)");
        CHECK_CONTAINS(ir, "declare signext i8 @passSigned(i8 signext, i16 signext)");
        CHECK_CONTAINS(ir, "declare zeroext i8 @passUnsigned(i8 zeroext, i16 zeroext)");
        CHECK_CONTAINS(
            ir,
            "call void @passInMemory(ptr sret([24 x i8]) align 8 %result, "
            "ptr byval([24 x i8]) align 8 %value)");
        CHECK_CONTAINS(ir, "call signext i8 @passSigned(i8 signext %a, i16 signext %b)");
        CHECK_CONTAINS(ir, "call zeroext i8 @passUnsigned(i8 zeroext %a, i16 zeroext %b)");
    }

    // A callee owns an aggregate that it gets by value: it can write to it, and the caller
    // does not see that. Here `incrementCopy` adds one to the 64-bit integer that it gets, and
    // stores the sum both in the integer that it got and in its result.
    {
        ComPtr<ILLVMBuilder> builder = createBuilder(library, SLANG_HOST_HOST_CALLABLE, "");
        emitLeadingFunction(builder);

        LLVMType* ptrType = builder->getPointerType();
        LLVMType* int64Type = builder->getIntType(64);

        LLVMType* calleeParamTypes[] = {ptrType, ptrType};
        LLVMInst* callee = beginFunction(
            builder,
            builder->getFunctionType(builder->getVoidType(), sliceOf(calleeParamTypes)),
            "incrementCopy");
        builder->setArgStructReturn(callee, 0, 8, 8);
        builder->setArgByValue(callee, 1, 8, 8);
        {
            LLVMInst* result = builder->getFunctionArg(callee, 0);
            LLVMInst* value = builder->getFunctionArg(callee, 1);
            LLVMInst* sum = builder->emitBinaryOp(
                LLVMBinaryOp::Add,
                builder->emitLoad(int64Type, value, 8),
                builder->getConstantInt(int64Type, 1));
            builder->emitStore(sum, value, 8);
            builder->emitStore(sum, result, 8);
            builder->emitReturn();
        }
        builder->endFunction(callee);

        // `i64 callIncrementCopy(ptr value)` passes `*value` by value and returns the result.
        LLVMType* callerParamTypes[] = {ptrType};
        LLVMInst* caller = beginFunction(
            builder,
            builder->getFunctionType(int64Type, sliceOf(callerParamTypes)),
            "callIncrementCopy");
        {
            LLVMInst* result = builder->emitAlloca(8, 8);
            LLVMInst* args[] = {result, builder->getFunctionArg(caller, 0)};
            LLVMInst* call = builder->emitCall(callee, sliceOf(args));
            builder->setArgStructReturn(call, 0, 8, 8);
            builder->setArgByValue(call, 1, 8, 8);
            builder->emitReturn(builder->emitLoad(int64Type, result, 8));
        }
        builder->endFunction(caller);

        ComPtr<ISlangSharedLibrary> jitLibrary = generateJITLibrary(builder);
        auto callIncrementCopy =
            (int64_t(*)(int64_t*))jitLibrary->findFuncByName("callIncrementCopy");
        SLANG_CHECK_ABORT(callIncrementCopy != nullptr);

        int64_t value = 41;
        SLANG_CHECK(callIncrementCopy(&value) == 42);
        SLANG_CHECK(value == 41);
    }
}

// A `[DllImport]` function is known by its address, which the code gets from `slang-rt` when it
// runs, so the call goes through a value instead of a function of the module.
SLANG_UNIT_TEST(llvmBuilderIndirectCall, NoRenderApi)
{
    ComPtr<ISlangSharedLibrary> library = loadSlangLLVM(unitTestContext->slangGlobalSession);

    // Emits `i32 callThrough(ptr target, i32 x)`, which returns `target(x)`.
    auto emitModule = [](ILLVMBuilder* builder)
    {
        emitLeadingFunction(builder);

        LLVMType* int32Type = builder->getIntType(32);
        LLVMType* targetParamTypes[] = {int32Type};
        LLVMType* targetType = builder->getFunctionType(int32Type, sliceOf(targetParamTypes));

        LLVMType* paramTypes[] = {builder->getPointerType(), int32Type};
        LLVMInst* func = beginFunction(
            builder,
            builder->getFunctionType(int32Type, sliceOf(paramTypes)),
            "callThrough");
        LLVMInst* target = getNamedArg(builder, func, 0, "target");
        LLVMInst* args[] = {getNamedArg(builder, func, 1, "x")};
        builder->emitReturn(builder->emitIndirectCall(targetType, target, sliceOf(args)));
        builder->endFunction(func);
    };

    {
        ComPtr<ILLVMBuilder> builder = createBuilder(library, SLANG_HOST_LLVM_IR, kLinuxX64Triple);
        emitModule(builder);

        GeneratedCode ir = generateAssembly(builder);
        CHECK_CONTAINS(ir, "call i32 %target(i32 %x)");
    }

    {
        ComPtr<ILLVMBuilder> builder = createBuilder(library, SLANG_HOST_HOST_CALLABLE, "");
        emitModule(builder);

        ComPtr<ISlangSharedLibrary> jitLibrary = generateJITLibrary(builder);
        typedef int32_t (*TargetFunc)(int32_t);
        auto callThrough =
            (int32_t(*)(TargetFunc, int32_t))jitLibrary->findFuncByName("callThrough");
        SLANG_CHECK_ABORT(callThrough != nullptr);
        SLANG_CHECK(callThrough(&addSeven, 5) == 12);
    }
}

// An executable or a shared library gets `slang-rt` from the link that produces the image. The
// JIT links its code when it loads it, so the compiler gives the builder the library, and the
// JIT takes from it the functions that neither the code nor the process defines.
SLANG_UNIT_TEST(llvmBuilderJITRuntimeLibrary, NoRenderApi)
{
    ComPtr<ISlangSharedLibrary> library = loadSlangLLVM(unitTestContext->slangGlobalSession);

    // With the library, the code loads: the initializer of the module has called the function
    // of the library, and so does the function of the module.
    {
        bool isRuntimeLibraryDestroyed = false;
        ComPtr<ISlangSharedLibrary> runtimeLibrary(new OneSymbolLibrary(
            kRuntimeFunctionName,
            reinterpret_cast<void*>(&hostRuntimeFunction),
            &isRuntimeLibraryDestroyed));

        ComPtr<ILLVMBuilder> builder = createBuilder(library, SLANG_HOST_HOST_CALLABLE, "");
        emitModuleThatNeedsRuntimeFunction(builder);
        builder->setJITRuntimeLibrary(runtimeLibrary);

        gHostRuntimeFunctionArg = 0;
        ComPtr<ISlangSharedLibrary> jitLibrary = generateJITLibrary(builder);
        SLANG_CHECK(gHostRuntimeFunctionArg == 41);

        auto callRuntimeFunction =
            (int32_t(*)(int32_t))jitLibrary->findFuncByName("callRuntimeFunction");
        SLANG_CHECK_ABORT(callRuntimeFunction != nullptr);
        SLANG_CHECK(callRuntimeFunction(5) == 105 && gHostRuntimeFunctionArg == 5);

        // A name that the code does not define is an answer to the lookup, and not an error.
        SLANG_CHECK(jitLibrary->findFuncByName("functionThatTheCodeDoesNotDefine") == nullptr);

        // The loaded code keeps the library, because it holds addresses in it.
        builder.setNull();
        runtimeLibrary.setNull();
        SLANG_CHECK(!isRuntimeLibraryDestroyed);
        SLANG_CHECK(callRuntimeFunction(6) == 106);

        jitLibrary.setNull();
        SLANG_CHECK(isRuntimeLibraryDestroyed);
    }

    // Without the library, the load fails, and the diagnostic says which step failed, which
    // function nothing defines, and that the JIT had no `slang-rt` to look for it.
    {
        ComPtr<ILLVMBuilder> builder = createBuilder(library, SLANG_HOST_HOST_CALLABLE, "");
        emitModuleThatNeedsRuntimeFunction(builder);

        ComPtr<IArtifact> artifact;
        SLANG_CHECK(SLANG_FAILED(builder->generateJITLibrary(artifact.writeRef())));
        SLANG_CHECK_ABORT(artifact != nullptr);

        const String diagnosticText = getDiagnosticText(artifact);
        const bool hasExpectedText =
            diagnosticText.indexOf("Unable to initialize the JIT compiled code") >= 0 &&
            diagnosticText.indexOf(kRuntimeFunctionName) >= 0 &&
            diagnosticText.indexOf("did not load `slang-rt`") >= 0;
        if (!hasExpectedText)
            getTestReporter()->message(TestMessageType::TestFailure, diagnosticText.getBuffer());
        SLANG_CHECK(hasExpectedText);
    }
}

// LLVM passes a scalar as the convention of the target requires, and leaves the rules for an
// aggregate to the front end. The compiler asks the library which convention a target triple has,
// because LLVM knows the architectures and the operating systems that a triple can name.
SLANG_UNIT_TEST(llvmTargetCCallingConvention, NoRenderApi)
{
    ComPtr<ISlangSharedLibrary> library = loadSlangLLVM(unitTestContext->slangGlobalSession);

    auto getTargetCCallingConvention = (GetTargetCCallingConventionFunc)library->findFuncByName(
        "getLLVMTargetCCallingConvention_V1");
    SLANG_CHECK_ABORT(getTargetCCallingConvention != nullptr);

    typedef TargetCCallingConvention Convention;
    const struct
    {
        const char* targetTriple;
        Convention convention;
    } cases[] = {
        {"x86_64-unknown-linux-gnu", Convention::X86_64SystemV},
        {"x86_64-apple-macosx", Convention::X86_64SystemV},
        {"x86_64-unknown-freebsd", Convention::X86_64SystemV},
        {"x86_64-pc-windows-msvc", Convention::X86_64Windows},
        {"x86_64-w64-windows-gnu", Convention::X86_64Windows},
        {"x86_64-unknown-uefi", Convention::X86_64Windows},
        {"aarch64-unknown-linux-gnu", Convention::AArch64},
        {"arm64-apple-macosx", Convention::AArch64Darwin},
        {"aarch64-apple-ios", Convention::AArch64Darwin},
        {"aarch64-pc-windows-msvc", Convention::AArch64Windows},

        // ARM64EC code follows the x64 convention, and the big-endian AArch64 and the AArch64
        // with 32-bit pointers are architectures of their own.
        {"arm64ec-pc-windows-msvc", Convention::Unknown},
        {"aarch64_be-unknown-linux-gnu", Convention::Unknown},
        {"arm64_32-apple-watchos", Convention::Unknown},

        {"i686-pc-windows-msvc", Convention::Unknown},
        {"armv7-unknown-linux-gnueabihf", Convention::Unknown},
        {"riscv64-unknown-linux-gnu", Convention::Unknown},
        {"wasm32-unknown-unknown", Convention::Unknown},
    };
    for (const auto& testCase : cases)
    {
        Convention convention = Convention(~0u);
        const SlangResult result =
            getTargetCCallingConvention(CharSlice(testCase.targetTriple), &convention);
        getTestReporter()->addResultWithLocation(
            SLANG_SUCCEEDED(result) && convention == testCase.convention,
            testCase.targetTriple,
            __FILE__,
            __LINE__);
    }

    // An empty triple stands for the host, which is the target of the JIT.
#if SLANG_PROCESSOR_X86_64 && SLANG_WINDOWS_FAMILY
    const Convention hostConvention = Convention::X86_64Windows;
#elif SLANG_PROCESSOR_X86_64
    const Convention hostConvention = Convention::X86_64SystemV;
#elif SLANG_PROCESSOR_ARM_64 && SLANG_APPLE_FAMILY
    const Convention hostConvention = Convention::AArch64Darwin;
#elif SLANG_PROCESSOR_ARM_64 && SLANG_WINDOWS_FAMILY
    const Convention hostConvention = Convention::AArch64Windows;
#elif SLANG_PROCESSOR_ARM_64
    const Convention hostConvention = Convention::AArch64;
#else
    const Convention hostConvention = Convention::Unknown;
#endif
    Convention convention = Convention(~0u);
    SLANG_CHECK(SLANG_SUCCEEDED(getTargetCCallingConvention(CharSlice(), &convention)));
    SLANG_CHECK(convention == hostConvention);
}
