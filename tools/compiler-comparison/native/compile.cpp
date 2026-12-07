// A common process/service boundary around three independently initialized compiler APIs.
// DXC requires the Windows declarations before its public header.
// clang-format off
#include <windows.h>
#include <dxcapi.h>
// clang-format on
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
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

// Only the separate profiling executable contains these clocks or accumulators.
#ifdef COMPARISON_PROFILE
#include <cstring>
#include <map>
#include <psapi.h>
// Called only after apiMs is captured, in the separate profiling executable.
// Capture what the loader actually selected, without opening another library.
static void printCompilerDependencies()
{
    HMODULE modules[1024];
    DWORD needed = 0;
    check(
        K32EnumProcessModules(GetCurrentProcess(), modules, sizeof(modules), &needed) &&
            needed <= sizeof(modules),
        "Cannot enumerate compiler dependencies");
    std::cout << ",\"compiler_dependencies\":[";
    bool first = true;
    for (DWORD i = 0; i < needed / sizeof(HMODULE); ++i)
    {
        char path[32768] = {};
        DWORD length = GetModuleFileNameA(modules[i], path, sizeof(path));
        check(length > 0 && length < sizeof(path), "Cannot identify loaded dependency");
        std::string fullPath(path);
        std::string name = fullPath.substr(fullPath.find_last_of("/\\") + 1);
        constexpr char prefix[] = "nvrtc-builtins64_";
        if (_strnicmp(name.c_str(), prefix, sizeof(prefix) - 1) != 0 &&
            _stricmp(name.c_str(), "dxil.dll") != 0)
            continue;
        std::cout << (first ? "" : ",") << std::quoted(fullPath);
        first = false;
    }
    std::cout << "]";
}

static std::map<std::string, double> phaseTimes;
struct Phase
{
    const char* name;
    Clock::time_point start = Clock::now();
    ~Phase() { phaseTimes[name] += milliseconds(start); }
};
#define TIME_PHASE(name, ...)     \
    (                             \
        [&]()                     \
        {                         \
            Phase phase{name};    \
            return (__VA_ARGS__); \
        }())
#else
#define TIME_PHASE(name, ...) (__VA_ARGS__)
#endif

struct Compiler
{
    HMODULE library = nullptr;
    ComPtr<slang::IGlobalSession> global;
    ComPtr<IDxcCompiler3> dxc;
    ComPtr<IDxcUtils> dxcUtils;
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

    // DLL loading and compiler-context creation are inside the first API sample.
    void initialize(const std::string& path, const std::string& type, const std::string& arch)
    {
        kind = type;
        architecture = arch;
        library = TIME_PHASE("dll_load", LoadLibraryA(path.c_str()));
        check(library != nullptr, "Cannot load compiler library");
        if (kind == "slang")
        {
            auto create = reinterpret_cast<SlangResult (*)(SlangInt, slang::IGlobalSession**)>(
                GetProcAddress(library, "slang_createGlobalSession"));
            check(
                create &&
                    SLANG_SUCCEEDED(
                        TIME_PHASE("global_session", create(SLANG_API_VERSION, global.writeRef()))),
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
                create && SUCCEEDED(TIME_PHASE(
                              "compiler_context",
                              create(CLSID_DxcCompiler, IID_PPV_ARGS(dxc.writeRef())))),
                "DXC initialization failed");
            check(
                SUCCEEDED(TIME_PHASE(
                    "compiler_context",
                    create(CLSID_DxcUtils, IID_PPV_ARGS(dxcUtils.writeRef())))),
                "DXC utilities initialization failed");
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

    std::string cudaCapabilityName()
    {
        std::string name = "cuda_sm_" + architecture.substr(0, architecture.size() - 1) + "_" +
                           architecture.substr(architecture.size() - 1);
        return global->findCapability(name.c_str()) == SLANG_CAPABILITY_UNKNOWN ? "" : name;
    }

    // Every call creates fresh session/program state; output caches are never reused.
    std::vector<char> compile(
        const std::string& source,
        const std::string& target,
        const std::filesystem::path& sourcePath,
        bool serializeModule)
    {
        const std::string directory = sourcePath.parent_path().string();
        if (kind == "slang")
        {
            slang::TargetDesc td = {};
            td.format = target == "cuda" ? SLANG_PTX : SLANG_DXIL;
            td.profile = global->findProfile("sm_6_6");
            slang::CompilerOptionEntry options[2] = {};
            options[0].name = slang::CompilerOptionName::Optimization;
            options[0].value.intValue0 = SLANG_OPTIMIZATION_LEVEL_MAXIMAL;
            // Slang can use newer NVRTC targets before it names their capabilities.
            // Never pass UNKNOWN as a capability: that silently selects NVRTC's default.
            std::string archArgument = "--gpu-architecture=compute_" + architecture;
            if (target == "cuda")
            {
                auto capability = cudaCapabilityName();
                if (!capability.empty())
                {
                    options[1].name = slang::CompilerOptionName::Capability;
                    options[1].value.intValue0 = global->findCapability(capability.c_str());
                }
                else
                {
                    options[1].name = slang::CompilerOptionName::DownstreamArgs;
                    options[1].value.kind = slang::CompilerOptionValueKind::String;
                    options[1].value.stringValue0 = "nvrtc";
                    options[1].value.stringValue1 = archArgument.c_str();
                }
            }
            td.compilerOptionEntries = options;
            td.compilerOptionEntryCount = target == "cuda" ? 2 : 1;
            slang::SessionDesc desc = {};
            desc.targets = &td;
            desc.targetCount = 1;
            desc.defaultMatrixLayoutMode = SLANG_MATRIX_LAYOUT_ROW_MAJOR;
            const char* searchPath = directory.c_str();
            desc.searchPaths = &searchPath;
            desc.searchPathCount = 1;
            ComPtr<slang::ISession> session;
            check(
                SLANG_SUCCEEDED(
                    TIME_PHASE("session_create", global->createSession(desc, session.writeRef()))),
                "Slang session failed");
            ComPtr<slang::IBlob> diagnostics;
            const std::string moduleName =
                serializeModule ? sourcePath.stem().string() : "benchmark";
            const std::string sourceName = sourcePath.string();
            auto module = TIME_PHASE(
                "module_load",
                session->loadModuleFromSourceString(
                    moduleName.c_str(),
                    sourceName.c_str(),
                    source.c_str(),
                    diagnostics.writeRef()));
            if (!module && diagnostics)
                throw std::runtime_error(static_cast<const char*>(diagnostics->getBufferPointer()));
            check(module != nullptr, "Slang module failed");
            if (serializeModule)
            {
                ComPtr<slang::IBlob> serialized;
                check(
                    SLANG_SUCCEEDED(
                        TIME_PHASE("module_serialize", module->serialize(serialized.writeRef()))) &&
                        serialized && serialized->getBufferSize(),
                    "Slang module serialization failed");
                auto data = static_cast<const char*>(serialized->getBufferPointer());
                auto output = TIME_PHASE(
                    "output_copy",
                    std::vector<char>(data, data + serialized->getBufferSize()));
                TIME_PHASE(
                    "request_cleanup",
                    (
                        [&]()
                        {
                            serialized.setNull();
                            diagnostics.setNull();
                            session.setNull();
                        })());
                return output;
            }
            ComPtr<slang::IEntryPoint> entry;
            check(
                SLANG_SUCCEEDED(TIME_PHASE(
                    "entry_point",
                    module->findEntryPointByName("computeMain", entry.writeRef()))),
                "Slang entry failed");
            slang::IComponentType* parts[] = {module, entry};
            ComPtr<slang::IComponentType> composite, linked;
            check(
                SLANG_SUCCEEDED(TIME_PHASE(
                    "composition",
                    session->createCompositeComponentType(
                        parts,
                        2,
                        composite.writeRef(),
                        diagnostics.writeRef()))),
                "Slang composition failed");
            check(
                SLANG_SUCCEEDED(
                    TIME_PHASE("link", composite->link(linked.writeRef(), diagnostics.writeRef()))),
                "Slang link failed");
            ComPtr<slang::IBlob> code;
            auto status = TIME_PHASE(
                "code_generation",
                linked->getEntryPointCode(0, 0, code.writeRef(), diagnostics.writeRef()));
            if (SLANG_FAILED(status) && diagnostics)
                throw std::runtime_error(static_cast<const char*>(diagnostics->getBufferPointer()));
            check(SLANG_SUCCEEDED(status) && code && code->getBufferSize(), "Slang codegen failed");
            auto data = static_cast<const char*>(code->getBufferPointer());
#ifdef COMPARISON_PROFILE
            auto output =
                TIME_PHASE("output_copy", std::vector<char>(data, data + code->getBufferSize()));
            TIME_PHASE(
                "request_cleanup",
                (
                    [&]()
                    {
                        code.setNull();
                        linked.setNull();
                        composite.setNull();
                        entry.setNull();
                        diagnostics.setNull();
                        session.setNull();
                    })());
            return output;
#else
            return {data, data + code->getBufferSize()};
#endif
        }
        if (kind == "dxc")
        {
            // A fresh include handler avoids retaining source-file caches between requests.
            ComPtr<IDxcIncludeHandler> includes;
            check(
                SUCCEEDED(TIME_PHASE(
                    "request_create",
                    dxcUtils->CreateDefaultIncludeHandler(includes.writeRef()))),
                "DXC include handler failed");
            const std::wstring includeDirectory = sourcePath.parent_path().wstring();
            DxcBuffer buffer = {source.data(), source.size(), DXC_CP_UTF8};
            const wchar_t* args[] = {
                L"-T",
                L"cs_6_6",
                L"-E",
                L"computeMain",
                L"-O3",
                L"-Zpr",
                L"-no-warnings",
                L"-enable-16bit-types",
                L"-HV",
                L"2021",
                L"-I",
                includeDirectory.c_str()};
            ComPtr<IDxcResult> result;
            check(
                SUCCEEDED(TIME_PHASE(
                    "code_generation",
                    dxc->Compile(&buffer, args, 12, includes, IID_PPV_ARGS(result.writeRef())))),
                "DXC API failed");
            HRESULT status;
            result->GetStatus(&status);
            if (FAILED(status))
            {
                ComPtr<IDxcBlobUtf8> errors;
                result->GetOutput(DXC_OUT_ERRORS, IID_PPV_ARGS(errors.writeRef()), nullptr);
                throw std::runtime_error(
                    errors && errors->GetStringLength() ? errors->GetStringPointer()
                                                        : "DXC compile failed");
            }
            ComPtr<IDxcBlob> code;
            check(
                SUCCEEDED(
                    result->GetOutput(DXC_OUT_OBJECT, IID_PPV_ARGS(code.writeRef()), nullptr)) &&
                    code && code->GetBufferSize(),
                "DXC output failed");
            auto data = static_cast<const char*>(code->GetBufferPointer());
#ifdef COMPARISON_PROFILE
            auto output =
                TIME_PHASE("output_copy", std::vector<char>(data, data + code->GetBufferSize()));
            TIME_PHASE(
                "request_cleanup",
                (
                    [&]()
                    {
                        code.setNull();
                        result.setNull();
                        includes.setNull();
                    })());
            return output;
#else
            return {data, data + code->GetBufferSize()};
#endif
        }
        nvrtcProgram program = nullptr;
        const std::string sourceName = sourcePath.string();
        check(
            TIME_PHASE(
                "program_create",
                p_nvrtcCreateProgram(
                    &program,
                    source.c_str(),
                    sourceName.c_str(),
                    0,
                    nullptr,
                    nullptr)) == NVRTC_SUCCESS,
            "NVRTC program failed");
        std::string arch = "--gpu-architecture=compute_" + architecture;
        const std::string includeDirectory = "--include-path=" + directory;
        const char* args[] =
            {arch.c_str(), "--std=c++17", "--fmad=true", "-w", includeDirectory.c_str()};
        auto status = TIME_PHASE("code_generation", p_nvrtcCompileProgram(program, 5, args));
        size_t size = 0;
        if (status != NVRTC_SUCCESS)
        {
            p_nvrtcGetProgramLogSize(program, &size);
            std::vector<char> log(size);
            if (size)
                p_nvrtcGetProgramLog(program, log.data());
            TIME_PHASE("request_cleanup", p_nvrtcDestroyProgram(&program));
            throw std::runtime_error(size ? log.data() : "NVRTC compile failed");
        }
        check(p_nvrtcGetPTXSize(program, &size) == NVRTC_SUCCESS && size, "NVRTC size failed");
        std::vector<char> code(size);
        check(
            TIME_PHASE("output_copy", p_nvrtcGetPTX(program, code.data())) == NVRTC_SUCCESS,
            "NVRTC output failed");
        TIME_PHASE("request_cleanup", p_nvrtcDestroyProgram(&program));
        return code;
    }

    ~Compiler()
    {
        dxc.setNull();
        dxcUtils.setNull();
        global.setNull();
        if (library)
            FreeLibrary(library);
    }
};

// One-shot mode includes teardown in parent wall time; service mode retains only compiler context.
int main(int argc, char** argv)
{
    // Untimed discovery runs in its own process, outside cold/warm measurements.
    if (argc == 6 && std::string(argv[1]) == "slang" && std::string(argv[3]) == "cuda" &&
        std::string(argv[5]) == "architecture")
    {
        try
        {
            Compiler compiler;
            compiler.initialize(argv[2], argv[1], argv[4]);
            std::cout << "{\"architecture\":" << std::quoted(compiler.architecture)
                      << ",\"capability\":" << std::quoted(compiler.cudaCapabilityName()) << "}\n";
            return 0;
        }
        catch (const std::exception& e)
        {
            std::cerr << e.what() << "\n";
            return 1;
        }
    }
    if (argc != 8 && argc != 9)
    {
        std::cerr << "kind library target architecture source output once|service [module]\n";
        return 1;
    }
    try
    {
        Compiler compiler;
        const bool serializeModule = argc == 9;
        check(
            !serializeModule ||
                (std::string(argv[8]) == "module" && std::string(argv[1]) == "slang"),
            "Module serialization requires Slang and the module operation");
        check(
            std::string(argv[7]) == "once" || std::string(argv[7]) == "service",
            "Expected once or service mode");
        const auto sourcePath = std::filesystem::absolute(argv[5]);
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
#ifdef COMPARISON_PROFILE
            phaseTimes.clear();
#endif
            auto start = Clock::now();
            if (!initialized)
            {
                compiler.initialize(argv[2], argv[1], argv[4]);
                initialized = true;
            }
            auto code = compiler.compile(source, argv[3], sourcePath, serializeModule);
            double apiMs = milliseconds(start);
            std::ofstream output(argv[6], std::ios::binary);
            output.write(code.data(), code.size());
            output.close();
            check(output.good(), "Cannot write output");
#ifdef COMPARISON_PROFILE
            double named = 0;
            for (const auto& pair : phaseTimes)
                named += pair.second;
            phaseTimes["other"] = apiMs - named;
            std::cout << std::setprecision(12)
                      << "{\"mode\":\"compiler_lifecycle\",\"phases_ms\":{";
            bool first = true;
            for (const auto& pair : phaseTimes)
            {
                std::cout << (first ? "" : ",") << "\"" << pair.first << "\":" << pair.second;
                first = false;
            }
            char loaded[32768] = {};
            check(
                GetModuleFileNameA(compiler.library, loaded, sizeof(loaded)) != 0,
                "Cannot identify compiler library");
            std::cout << "},\"compiler_kind\":" << std::quoted(compiler.kind)
                      << ",\"compiler_library\":" << std::quoted(std::string(loaded));
            if (compiler.kind == "slang" && !serializeModule)
            {
                std::string downstream =
                    std::string(argv[3]) == "cuda"
                        ? std::string(std::getenv("MATCHED_NVRTC")) + ".dll"
                        : std::string(std::getenv("MATCHED_DXC")) + "/dxcompiler.dll";
                auto name = downstream.substr(downstream.find_last_of("/\\") + 1);
                auto handle = GetModuleHandleA(name.c_str());
                check(
                    handle && GetModuleFileNameA(handle, loaded, sizeof(loaded)),
                    "Cannot identify downstream library");
                std::cout << ",\"downstream_library\":" << std::quoted(std::string(loaded));
            }
            printCompilerDependencies();
            std::cout << ",\"api_ms\":" << apiMs << ",\"bytes\":" << code.size() << "}"
                      << std::endl;
#else
            std::cout << "{\"api_ms\":" << apiMs << ",\"bytes\":" << code.size() << "}"
                      << std::endl;
#endif
        } while (service);
        return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << "\n";
        return 1;
    }
}
