#
# Build neural.slang shaders into a slang module and copy to build output
#

glob_append(neural_shader_sources "*.slang")

# Unit test sources (not copied to build output, resolved via -I at compile time)
glob_append(neural_unittest_sources "unit-test/*.slang")

# Set output directories for build tree
# Files go under a "slang/" subdirectory so that `import slang.neural;` resolves
# to <standard-module-dir>/slang/neural.slang-module at runtime.
set(neural_output_dir
    "${slang_BINARY_DIR}/$<CONFIG>/${slang_library_dir}/${SLANG_STANDARD_MODULE_DIR_NAME}/slang"
)
set(neural_module_file "${neural_output_dir}/${SLANG_NEURAL_MODULE_FILE_NAME}")

# Copy neural shader files to output directory
set(neural_copied_files)
foreach(shader_file ${neural_shader_sources})
    get_filename_component(shader_name ${shader_file} NAME)
    set(dest_file "${neural_output_dir}/${shader_name}")
    add_custom_command(
        OUTPUT ${dest_file}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${neural_output_dir}
        COMMAND ${CMAKE_COMMAND} -E copy ${shader_file} ${dest_file}
        DEPENDS ${shader_file}
        VERBATIM
    )
    list(APPEND neural_copied_files ${dest_file})
endforeach()

# Determine which bootstrap compiler to use for building the module.
# For cross-compilation, use slang-bootstrap from SLANG_GENERATORS_PATH
# (slang-bootstrap is a standalone tool with no external dependencies)
# Otherwise, use the slang-bootstrap target built as part of this build.
if(SLANG_GENERATORS_PATH)
    if(CMAKE_HOST_WIN32)
        set(CMAKE_HOST_EXECUTABLE_SUFFIX ".exe")
    else()
        set(CMAKE_HOST_EXECUTABLE_SUFFIX "")
    endif()
    set(SLANG_COMPILER
        "${SLANG_GENERATORS_PATH}/slang-bootstrap${CMAKE_HOST_EXECUTABLE_SUFFIX}"
    )
    set(SLANG_COMPILER_DEPENDENCY)
else()
    # Build standard modules with slang-bootstrap so this target never requires
    # slangc.exe. Load the generated core module so this step does not recompile it.
    set(SLANG_COMPILER slang-bootstrap)
    # The compiler implementation lives in this library. Its rebuild may leave the
    # bootstrap executable unchanged, but still invalidates the serialized module.
    set(SLANG_COMPILER_DEPENDENCY
        slang-bootstrap
        slang-without-embedded-core-module
    )
endif()
set(SLANG_COMPILER_CORE_MODULE_ARGS
    -load-core-module
    ${core_module_archive_without_timestamp}
)
set(SLANG_COMPILER_EXTRA_DEPS generate_core_module)

# Determine compiler flags based on build type
if(SLANG_STANDARD_MODULE_DEVELOP_BUILD)
    set(NEURAL_MODULE_DEFINES "-DUNIT_TEST")
else()
    set(NEURAL_MODULE_DEFINES "")
endif()

# Build neural.slang-module and output to the output directory
# Pass -I to source dir so that __include "unit-test/..." resolves without copying.
add_custom_command(
    OUTPUT ${neural_module_file}
    COMMAND
        ${SLANG_COMPILER} ${SLANG_COMPILER_CORE_MODULE_ARGS}
        ${NEURAL_MODULE_DEFINES} -experimental-feature -I
        ${CMAKE_CURRENT_SOURCE_DIR} neural.slang -o
        ${SLANG_NEURAL_MODULE_FILE_NAME}
    DEPENDS
        ${neural_copied_files}
        ${neural_unittest_sources}
        ${SLANG_COMPILER_DEPENDENCY}
        ${SLANG_COMPILER_EXTRA_DEPS}
    WORKING_DIRECTORY ${neural_output_dir}
    VERBATIM
)

# Create a target to ensure the neural module is built.
# The prelinkIR crashes that previously blocked SLANG_EMBED_CORE_MODULE=OFF builds
# are fixed (PRs #10835, #10847). Build the neural module unconditionally.
add_custom_target(slang-neural-module ALL DEPENDS ${neural_module_file})
set_target_properties(slang-neural-module PROPERTIES FOLDER generated)

# `slangc` and `slangi` discover this precompiled module beside their Slang library at runtime.
# A targeted build of either executable does not include `ALL`, so without these edges it can leave
# an older module next to a newly built compiler. The module already depends on `slang-bootstrap`
# and the generated core module above; pulling its target into these builds keeps that complete
# compiler/module artifact set in sync.
foreach(neural_module_consumer slangc slangi)
    if(TARGET ${neural_module_consumer})
        add_dependencies(${neural_module_consumer} slang-neural-module)
    endif()
endforeach()

# Record this module's serialized output in the shared manifest consumed by the
# optional slang-standard-modules monolithic library.
list(APPEND SLANG_STANDARD_MODULE_FILES ${neural_module_file})
set(SLANG_STANDARD_MODULE_FILES
    "${SLANG_STANDARD_MODULE_FILES}"
    CACHE INTERNAL
    "Built standard .slang-module files"
)
list(APPEND SLANG_STANDARD_MODULE_TARGETS slang-neural-module)
set(SLANG_STANDARD_MODULE_TARGETS
    "${SLANG_STANDARD_MODULE_TARGETS}"
    CACHE INTERNAL
    "Producer targets for standard .slang-module files"
)

# Install the neural directory to the configured location in the release package
# Installs into <install-dir>/slang/ to match the `import slang.neural;` convention.
if(NOT SLANG_BUILD_MONOLITHIC_STANDARD_MODULE_LIBRARY)
    install(
        DIRECTORY ${neural_output_dir}/
        DESTINATION ${SLANG_STANDARD_MODULE_INSTALL_DIR}/slang
        FILES_MATCHING
        PATTERN "*.slang"
        PATTERN "*.slang-module"
    )
endif()
