slang_add_target(
    .
    STATIC
    EXPORT_MACRO_PREFIX SLANG
    EXCLUDE_FROM_ALL
    USE_EXTRA_WARNINGS
    LINK_WITH_PRIVATE miniz lz4_static Threads::Threads ${CMAKE_DL_LIBS}
    LINK_WITH_PUBLIC unordered_dense::unordered_dense
    INCLUDE_DIRECTORIES_PUBLIC
        ${slang_SOURCE_DIR}/source
        ${slang_SOURCE_DIR}/generated/source
        ${slang_SOURCE_DIR}/include
    PRECOMPILE_HEADERS
        ${CMAKE_CURRENT_SOURCE_DIR}/slang-basic.h
)

# The crash report of an internal error names the function of each stack frame. Windows reads
# the names through DbgHelp, which is part of the operating system.
if(SLANG_CRASH_REPORT_SYMBOLS)
    target_compile_definitions(core PUBLIC SLANG_CRASH_REPORT_SYMBOLS=1)
    if(WIN32)
        target_link_libraries(core PUBLIC dbghelp)
    endif()
endif()

if(SLANG_ENABLE_MIMALLOC)
    if(NOT TARGET mimalloc-static)
        message(
            FATAL_ERROR
            "SLANG_ENABLE_MIMALLOC requires the mimalloc-static target"
        )
    endif()
    target_compile_definitions(core PUBLIC SLANG_ENABLE_MIMALLOC=1)
    target_link_libraries(core PUBLIC mimalloc-static)
endif()
