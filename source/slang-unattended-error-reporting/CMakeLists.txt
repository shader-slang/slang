#
# With SLANG_IGNORE_ABORT_MSG, slang_add_target links this object into every
# executable and shared library, so that each module's statically linked CRT
# reports runtime failures on stderr instead of in a modal dialog. See
# slang-unattended-error-reporting.cpp for the details.
#
# The object carries no sanitizer instrumentation, because it is also linked
# into modules built with SKIP_SANITIZERS, such as slang-glslang.
#
if(SLANG_IGNORE_ABORT_MSG AND MSVC)
    slang_add_target(
        .
        OBJECT
        USE_EXTRA_WARNINGS
        SKIP_SANITIZERS
        EXCLUDE_FROM_ALL
    )
    # The source repeats the option as an explicit `#if`, so only this object
    # needs the macro; toggling the option still recompiles nothing else.
    target_compile_definitions(
        slang-unattended-error-reporting
        PRIVATE SLANG_IGNORE_ABORT_MSG=1
    )
endif()
