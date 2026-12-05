// A common process/service boundary around three independently initialized compiler APIs.
// DXC requires the Windows declarations before its public header.
// clang-format off
#include <windows.h>
#include <dxcapi.h>
// clang-format on
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <nvrtc.h>
#include <slang-com-ptr.h>
#include <slang.h>
#include <stdexcept>
#include <string>
#include <vector>

using Clock = std::chrono::steady_clock;
using Slang::ComPtr;

static void check(bool ok, const char* message)
{
    if (!ok)
        throw std::runtime_error(message);
}

static double milliseconds(Clock::time_point start)
{
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

struct Compiler
{
    HMODULE library = nullptr;
    ComPtr<slang::IGlobalSession> global;
    ComPtr<IDxcCompiler3> dxc;
#define NVRTC_FUNCTION(name) decltype(&name) p_##name = nullptr;
    NVRTC_FUNCTION(nvrtcCreateProgram)
    NVRTC_FUNCTION(nvrtcCompileProgram)
    NVRTC_FUNCTION(nvrtcGetPTXSize)
    NVRTC_FUNCTION(nvrtcGetPTX)
    NVRTC_FUNCTION(nvrtcGetProgramLogSize)
    NVRTC_FUNCTION(nvrtcGetProgramLog)
    NVRTC_FUNCTION(nvrtcDestroyProgram)
#undef NVRTC_FUNCTION
    std::string kind;
    std::string architecture;
    std::string diagnosticsText;

    // DLL loading and compiler-context creation are inside the first API sample.
    void initialize(const std::string& path, const std::string& type, const std::string& arch)
    {
        kind = type;
        architecture = arch;
        library = LoadLibraryA(path.c_str());
        check(library != nullptr, "Cannot load compiler library");
        if (kind == "slang")
        {
            auto create = reinterpret_cast<SlangResult (*)(SlangInt, slang::IGlobalSession**)>(
                GetProcAddress(library, "slang_createGlobalSession"));
            check(
                create && SLANG_SUCCEEDED(create(SLANG_API_VERSION, global.writeRef())),
                "Slang initialization failed");
            if (const char* path = std::getenv("MATCHED_DXC"))
                global->setDownstreamCompilerPath(SLANG_PASS_THROUGH_DXC, path);
            if (const char* path = std::getenv("MATCHED_NVRTC"))
                global->setDownstreamCompilerPath(SLANG_PASS_THROUGH_NVRTC, path);
        }
        else if (kind == "dxc")
        {
            auto create = reinterpret_cast<DxcCreateInstanceProc>(
                GetProcAddress(library, "DxcCreateInstance"));
            check(
                create && SUCCEEDED(create(CLSID_DxcCompiler, IID_PPV_ARGS(dxc.writeRef()))),
                "DXC initialization failed");
        }
        else
        {
            check(kind == "nvrtc", "Unknown compiler");
#define NVRTC_FUNCTION(name)                                                      \
    p_##name = reinterpret_cast<decltype(&name)>(GetProcAddress(library, #name)); \
    check(p_##name != nullptr, #name);
            NVRTC_FUNCTION(nvrtcCreateProgram)
            NVRTC_FUNCTION(nvrtcCompileProgram)
            NVRTC_FUNCTION(nvrtcGetPTXSize)
            NVRTC_FUNCTION(nvrtcGetPTX)
            NVRTC_FUNCTION(nvrtcGetProgramLogSize)
            NVRTC_FUNCTION(nvrtcGetProgramLog)
            NVRTC_FUNCTION(nvrtcDestroyProgram)
#undef NVRTC_FUNCTION
        }
    }

    // Every call creates fresh session/program state; output caches are never reused.
    std::vector<char> compile(const std::string& source, const std::string& target)
    {
        if (kind == "slang")
        {
            slang::TargetDesc td = {};
            td.format = target == "cuda" ? SLANG_PTX : SLANG_DXIL;
            td.profile = global->findProfile("sm_6_6");
            slang::CompilerOptionEntry options[2] = {};
            options[0].name = slang::CompilerOptionName::Optimization;
            options[0].value.intValue0 = SLANG_OPTIMIZATION_LEVEL_MAXIMAL;
            options[1].name = slang::CompilerOptionName::Capability;
            options[1].value.intValue0 = global->findCapability(
                ("cuda_sm_" + architecture.substr(0, architecture.size() - 1) + "_" +
                 architecture.substr(architecture.size() - 1))
                    .c_str());
            td.compilerOptionEntries = options;
            td.compilerOptionEntryCount = target == "cuda" ? 2 : 1;
            slang::SessionDesc desc = {};
            desc.targets = &td;
            desc.targetCount = 1;
            desc.defaultMatrixLayoutMode = SLANG_MATRIX_LAYOUT_ROW_MAJOR;
            ComPtr<slang::ISession> session;
            check(
                SLANG_SUCCEEDED(global->createSession(desc, session.writeRef())),
                "Slang session failed");
            ComPtr<slang::IBlob> diagnostics;
            auto module = session->loadModuleFromSourceString(
                "benchmark",
                "benchmark.slang",
                source.c_str(),
                diagnostics.writeRef());
            if (diagnostics)
                diagnosticsText += static_cast<const char*>(diagnostics->getBufferPointer());
            check(module != nullptr, "Slang module failed");
            ComPtr<slang::IEntryPoint> entry;
            check(
                SLANG_SUCCEEDED(module->findEntryPointByName("computeMain", entry.writeRef())),
                "Slang entry failed");
            slang::IComponentType* parts[] = {module, entry};
            ComPtr<slang::IComponentType> composite, linked;
            check(
                SLANG_SUCCEEDED(session->createCompositeComponentType(
                    parts,
                    2,
                    composite.writeRef(),
                    diagnostics.writeRef())),
                "Slang composition failed");
            check(
                SLANG_SUCCEEDED(composite->link(linked.writeRef(), diagnostics.writeRef())),
                "Slang link failed");
            ComPtr<slang::IBlob> code;
            auto status = linked->getEntryPointCode(0, 0, code.writeRef(), diagnostics.writeRef());
            if (diagnostics)
                diagnosticsText += static_cast<const char*>(diagnostics->getBufferPointer());
            check(SLANG_SUCCEEDED(status) && code && code->getBufferSize(), "Slang codegen failed");
            auto data = static_cast<const char*>(code->getBufferPointer());
            return {data, data + code->getBufferSize()};
        }
        if (kind == "dxc")
        {
            DxcBuffer buffer = {source.data(), source.size(), DXC_CP_UTF8};
            const wchar_t* args[] = {L"-T", L"cs_6_6", L"-E", L"computeMain", L"-O3", L"-Zpr"};
            ComPtr<IDxcResult> result;
            check(
                SUCCEEDED(dxc->Compile(&buffer, args, 6, nullptr, IID_PPV_ARGS(result.writeRef()))),
                "DXC API failed");
            HRESULT status;
            result->GetStatus(&status);
            ComPtr<IDxcBlobUtf8> errors;
            result->GetOutput(DXC_OUT_ERRORS, IID_PPV_ARGS(errors.writeRef()), nullptr);
            if (errors && errors->GetStringLength())
                diagnosticsText += errors->GetStringPointer();
            check(SUCCEEDED(status), "DXC compile failed");
            ComPtr<IDxcBlob> code;
            check(
                SUCCEEDED(
                    result->GetOutput(DXC_OUT_OBJECT, IID_PPV_ARGS(code.writeRef()), nullptr)) &&
                    code && code->GetBufferSize(),
                "DXC output failed");
            auto data = static_cast<const char*>(code->GetBufferPointer());
            return {data, data + code->GetBufferSize()};
        }
        nvrtcProgram program = nullptr;
        check(
            p_nvrtcCreateProgram(&program, source.c_str(), "benchmark.cu", 0, nullptr, nullptr) ==
                NVRTC_SUCCESS,
            "NVRTC program failed");
        std::string arch = "--gpu-architecture=compute_" + architecture;
        const char* args[] = {arch.c_str(), "--std=c++17", "--fmad=true"};
        auto status = p_nvrtcCompileProgram(program, 3, args);
        size_t size = 0;
        p_nvrtcGetProgramLogSize(program, &size);
        std::vector<char> log(size);
        if (size)
        {
            p_nvrtcGetProgramLog(program, log.data());
            diagnosticsText += log.data();
        }
        if (status != NVRTC_SUCCESS)
        {
            p_nvrtcDestroyProgram(&program);
            throw std::runtime_error("NVRTC compile failed");
        }
        check(p_nvrtcGetPTXSize(program, &size) == NVRTC_SUCCESS && size, "NVRTC size failed");
        std::vector<char> code(size);
        check(p_nvrtcGetPTX(program, code.data()) == NVRTC_SUCCESS, "NVRTC output failed");
        p_nvrtcDestroyProgram(&program);
        return code;
    }

    ~Compiler()
    {
        dxc.setNull();
        global.setNull();
        if (library)
            FreeLibrary(library);
    }
};

// One-shot mode includes teardown in parent wall time; service mode retains only compiler context.
int main(int argc, char** argv)
{
    if (argc != 8)
    {
        std::cerr << "kind library target architecture source output once|service\n";
        return 1;
    }
    try
    {
        Compiler compiler;
        bool initialized = false;
        const bool service = std::string(argv[7]) == "service";
        std::string command;
        do
        {
            if (service && !std::getline(std::cin, command))
                break;
            std::ifstream input(argv[5], std::ios::binary);
            check(input.good(), "Cannot read source");
            std::string source(
                (std::istreambuf_iterator<char>(input)),
                std::istreambuf_iterator<char>());
            auto start = Clock::now();
            if (!initialized)
            {
                compiler.initialize(argv[2], argv[1], argv[4]);
                initialized = true;
            }
            auto code = compiler.compile(source, argv[3]);
            double apiMs = milliseconds(start);
            std::cerr << compiler.diagnosticsText;
            compiler.diagnosticsText.clear();
            std::ofstream output(argv[6], std::ios::binary);
            output.write(code.data(), code.size());
            output.close();
            check(output.good(), "Cannot write output");
            std::cout << "{\"api_ms\":" << apiMs << ",\"bytes\":" << code.size() << "}"
                      << std::endl;
        } while (service);
        return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << "\n";
        return 1;
    }
}
