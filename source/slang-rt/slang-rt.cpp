#include "slang-rt.h"

#include "core/slang-basic.h"
#include "core/slang-shared-library.h"

#if SLANG_WINDOWS_FAMILY
#include <windows.h>
#endif

using namespace Slang;
Dictionary<String, ComPtr<ISlangSharedLibrary>> slangRT_loadedLibraries;

// Makes the runtime forget the libraries that `_slang_rt_load_dll` loaded without unloading
// them, so that they stay loaded until the process is gone.
void slangRT_keepLibrariesLoaded()
{
    for (auto& entry : slangRT_loadedLibraries)
        entry.second.detach();
    slangRT_loadedLibraries.clear();
}

extern "C"
{
    SLANG_RT_API void SLANG_MCALL _slang_rt_abort(const char* errorMessage)
    {
        fprintf(stderr, "%s", errorMessage);
#if SLANG_WINDOWS_FAMILY
        MessageBoxW(0, String(errorMessage).toWString(), L"Slang Runtime Error", MB_ICONERROR);
#endif
        abort();
    }

    SLANG_RT_API void* SLANG_MCALL _slang_rt_load_dll(const char* modulePath)
    {
        String modulePathString(modulePath);
        ComPtr<ISlangSharedLibrary> lib;
        if (!slangRT_loadedLibraries.tryGetValue(modulePathString, lib))
        {
            if (DefaultSharedLibraryLoader::getSingleton()->loadSharedLibrary(
                    modulePath,
                    lib.writeRef()) != SLANG_OK)
            {
                String errorMessage = "Failed to load DLL \"" + modulePathString + "\"";
                _slang_rt_abort(errorMessage.getBuffer());
            }
            slangRT_loadedLibraries[modulePathString] = lib;
        }
        return lib.get();
    }

    SLANG_RT_API void* SLANG_MCALL
    _slang_rt_load_dll_func(void* moduleHandle, const char* funcName, uint32_t argSize)
    {
        if (moduleHandle == nullptr)
        {
            moduleHandle = _slang_rt_load_dll("");
        }
        auto lib = static_cast<ISlangSharedLibrary*>(moduleHandle);
        auto funcPtr = lib->findFuncByName(funcName);
        if (!funcPtr)
        {
            // If failed, try stdcall mangled name.
            StringBuilder sb;
            sb << "_" << funcName << "@" << argSize;
            funcPtr = lib->findFuncByName(sb.toString().getBuffer());
        }
        if (!funcPtr)
        {
            String errorMessage =
                "Cannot find function \"" + String(funcName) + "\" in loaded library.";
            _slang_rt_abort(errorMessage.getBuffer());
        }
        return (void*)funcPtr;
    }
}
