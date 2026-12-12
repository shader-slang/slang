slang_add_target(
    .
    STATIC
    EXPORT_MACRO_PREFIX SLANG
    EXCLUDE_FROM_ALL
    USE_EXTRA_WARNINGS
    LINK_WITH_PRIVATE core fast_float
    INCLUDE_FROM_PUBLIC SPIRV-Headers::SPIRV-Headers
    INCLUDE_DIRECTORIES_PRIVATE
        ${CMAKE_CURRENT_BINARY_DIR}/../slang/slang-version-header
        ${slang_SOURCE_DIR}/external
    PRECOMPILE_HEADERS
        ${slang_SOURCE_DIR}/source/core/slang-basic.h
)
if(NOT MSVC)
    # This is necessary to compile the DXC headers.
    # Also skip PCH for this file since -fms-extensions conflicts with PCH.
    set_source_files_properties(
        slang-dxc-compiler.cpp
        PROPERTIES COMPILE_OPTIONS "-fms-extensions" SKIP_PRECOMPILE_HEADERS ON
        DIRECTORY ${slang_SOURCE_DIR}
    )
endif()

# `slang-fiddle` uses the lexer in `compiler-core`. We check in the generated
# definitions so `compiler-core` can build before `slang-fiddle`.
add_custom_target(
    regenerate-lexeme-definitions
    COMMAND
        slang-fiddle -i "${slang_SOURCE_DIR}/source/" -o
        "${slang_SOURCE_DIR}/generated/source/" compiler-core/slang-lexeme-defs.h
        compiler-core/slang-raw-lexeme-types.h compiler-core/slang-token-types.h
    WORKING_DIRECTORY "${slang_SOURCE_DIR}"
    VERBATIM
)
set_target_properties(regenerate-lexeme-definitions PROPERTIES FOLDER generated)
