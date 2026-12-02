// slang-tint: a thin C wrapper around Tint, the WGSL compiler of Dawn.
//
// Slang uses this library only to check the WGSL that it emits: the wrapper reads WGSL
// source, lowers it through Tint's IR, and writes SPIR-V. The C interface (see
// `slang-tint.h`) lets Slang load the library at run time without any C++ ABI coupling
// to Tint, so the Tint version can change without a change to the Slang binaries.

#include "slang-tint-headers/slang-tint.h"

#include "tint/tint.h"

#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#if defined(_MSC_VER)
#define SLANG_TINT_EXPORT __declspec(dllexport)
#else
#define SLANG_TINT_EXPORT __attribute__((__visibility__("default")))
#endif

// Parses and validates WGSL source into Tint IR. Returns false and sets `error` when Tint
// rejects the input.
static bool readWgsl(
    std::string const& wgslCode,
    tint::core::ir::Module& outModule,
    std::string& error)
{
    using namespace tint;

    wgsl::reader::Options wgslReadOptions{};
    wgslReadOptions.allowed_features = wgsl::AllowedFeatures::Everything();
    Source::File wgslFile("" /* path */, wgslCode);
    tint::Result<core::ir::Module> irModuleResult{
        wgsl::reader::WgslToIR(&wgslFile, wgslReadOptions)};
    if (irModuleResult != Success)
    {
        error = irModuleResult.Failure().reason;
        return false;
    }
    outModule = irModuleResult.Move();
    return true;
}

// Writes the SPIR-V words of one entry point of `irModule`. The SPIR-V writer takes the
// module by mutable reference and lowers it in place, so the module is consumed.
static bool writeSpirv(
    tint::core::ir::Module& irModule,
    std::string const& entryPointName,
    std::vector<uint32_t>& output,
    std::string& error)
{
    using namespace tint;

    spirv::writer::Options spirvWriteOptions{};
    spirvWriteOptions.entry_point_name = entryPointName;
    Result<spirv::writer::Output> spirvOutputResult{
        spirv::writer::Generate(irModule, spirvWriteOptions)};
    if (spirvOutputResult != Success)
    {
        error = spirvOutputResult.Failure().reason;
        return false;
    }
    output = std::move(spirvOutputResult.Get().spirv);
    return true;
}

// Compiles WGSL source to SPIR-V words. Returns false and sets `error` when Tint rejects
// the input or fails to write the output.
//
// The SPIR-V writer of Tint emits one entry point per run, so we run it once for each
// entry point of the module, to validate all of them. The result is the SPIR-V of the first
// entry point. Slang emits WGSL with a single entry point for the target `wgsl-spirv`.
static bool compile(std::string const& wgslCode, std::vector<uint32_t>& output, std::string& error)
{
    tint::core::ir::Module firstModule;
    if (!readWgsl(wgslCode, firstModule, error))
        return false;

    std::vector<std::string> entryPointNames;
    for (auto* function : firstModule.functions)
    {
        if (function->IsEntryPoint())
            entryPointNames.push_back(firstModule.NameOf(function).Name());
    }
    if (entryPointNames.empty())
    {
        error = "no entry point found in the WGSL source";
        return false;
    }

    for (size_t i = 0; i < entryPointNames.size(); ++i)
    {
        std::vector<uint32_t> entryPointOutput;
        if (i == 0)
        {
            if (!writeSpirv(firstModule, entryPointNames[i], entryPointOutput, error))
                return false;
            output = std::move(entryPointOutput);
            continue;
        }

        tint::core::ir::Module module;
        if (!readWgsl(wgslCode, module, error) ||
            !writeSpirv(module, entryPointNames[i], entryPointOutput, error))
            return false;
    }
    return true;
}

extern "C" SLANG_TINT_EXPORT int tint_compile(
    tint_CompileRequest* request,
    tint_CompileResult* result)
{
    if (result == nullptr)
        return 1;
    ::memset(result, 0, sizeof(tint_CompileResult));

    if (request == nullptr)
        return 1;

    std::string const wgslCode(request->wgslCode, request->wgslCode + request->wgslCodeLength);
    std::vector<uint32_t> spirvCode;
    std::string error;
    if (!compile(wgslCode, spirvCode, error))
    {
        char* const errorBuffer = (char*)::malloc(error.size() + size_t{1});
        if (errorBuffer == nullptr)
            return 1;
        ::memcpy((void*)errorBuffer, error.c_str(), error.size());
        errorBuffer[error.size()] = '\0';
        result->error = errorBuffer;
        return 1;
    }

    size_t const resultBufferSize{sizeof(uint32_t) * spirvCode.size()};
    uint8_t* const resultBuffer{static_cast<uint8_t*>(::malloc(resultBufferSize))};
    if (resultBuffer == nullptr)
        return 1;
    ::memcpy(resultBuffer, spirvCode.data(), resultBufferSize);

    result->buffer = resultBuffer;
    result->bufferSize = resultBufferSize;
    return 0;
}

extern "C" SLANG_TINT_EXPORT void tint_free_result(tint_CompileResult* result)
{
    ::free((void*)result->buffer);
    ::free((void*)result->error);
}
