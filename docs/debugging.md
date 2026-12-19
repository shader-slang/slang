# Debugging Slang

This document collects Slang's debugging guidance: examples showing how to run
debuggers in the codebase, and reference material for controlling assertion
behavior.
Follow the [Building Slang From Source](/docs/building.md) instructions first.

## Visual Studio

This repo includes multiple `*.natvis` files which Visual Studio picks up
automatically; no extra configuration is required.

## LLDB

If you use [LLDB][], we provide a `.lldbinit` file which enables data formatters
for types in the Slang codebase. You can use this with LLDB in your terminal via
the [`--local-lldbinit`][] flag; for example:

```
$ cmake --build --preset debug
$ lldb --local-lldbinit build/Debug/bin/slangc -- tests/byte-code/hello.slang -dump-ir
(lldb) breakpoint set --name dumpIR
(lldb) run
```

LLDB can be used with either GCC or Clang, but Clang seems to behave better
about respecting breakpoint locations and not having missing variables.

### VS Code

If instead you prefer to debug within VS Code, you can run LLDB via the
[CodeLLDB][] extension. For example, to recreate the same debugging session as
above, create a `.vscode/tasks.json` file with these contents:

```json
{
  "version": "2.0.0",
  "tasks": [
    {
      "label": "Debug build",
      "type": "shell",
      "command": "cmake",
      "args": ["--build", "--preset", "debug"]
    }
  ]
}
```

Then create a `.vscode/launch.json` file with these contents:

```json
{
  "version": "0.2.0",
  "configurations": [
    {
      "name": "LLDB",
      "preLaunchTask": "Debug build",
      "type": "lldb",
      "request": "launch",
      "initCommands": ["command source .lldbinit"],
      "program": "build/Debug/bin/slangc",
      "args": ["tests/byte-code/hello.slang", "-dump-ir"]
    }
  ]
}
```

Finally, place any breakpoints you want, and hit F5.

## Controlling assertion behavior (the `SLANG_ASSERT` environment variable)

Slang's internal consistency checks (`SLANG_ASSERT`, `SLANG_ASSERT_FAILURE`,
`SLANG_RELEASE_ASSERT`) normally throw a C++ exception, so an application
embedding Slang can catch the failure at its API boundary instead of crashing.
This is the default behavior, and it needs no configuration: in the
repository's own builds, which always enable exceptions, an assert that fires
throws a catchable `Slang::InternalError`. The `SLANG_ASSERT` environment
variable shares its name with the macro; it selects how a tripped assert is
handled, and setting it changes this behavior. The variable is read each time
an assert fires, on every platform, and mode names are case-insensitive. Each
recognized value selects a mode of assert handling; the table below lists the
modes.

| Mode                                   | Behavior                                                                                                                                         |
| -------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------ |
| _(unset)_                              | Throw a catchable `Slang::InternalError` (the default)                                                                                           |
| `release-asserts-only`                 | Skip the `SLANG_ASSERT` and `SLANG_ASSERT_FAILURE` asserts and continue; `SLANG_RELEASE_ASSERT` still fires (also spelled `release-assert-only`) |
| `system` (Windows, MSVC toolchain)     | Use the system `assert()`, which shows a modal dialog and allows attaching a debugger (with `SLANG_IGNORE_ABORT_MSG=OFF`; see below)             |
| `debugbreak` (Windows, MSVC toolchain) | Hit a debug-break when a debugger is attached; fall back to `system` behavior when a debugger is not attached                                    |

The Windows-only `system` and `debugbreak` modes interact with the platform
in two ways the table cannot show: `system` and the no-debugger `debugbreak`
fallback go through the CRT `assert()`, which compiles away under `NDEBUG` —
there both modes fall through to the default throw; with a debugger attached,
`debugbreak` hits its breakpoint in any build, and continuing past the
breakpoint or the `system` dialog likewise falls through to the default throw.

A build compiled with exceptions disabled — a configuration embedders
produce by compiling Slang's sources with `SLANG_DISABLE_EXCEPTIONS` —
cannot throw: an assert that fires still prints the failure, attempts a
debugger breakpoint, and exits the process (`release-asserts-only` still
skips `SLANG_ASSERT` and `SLANG_ASSERT_FAILURE` before that point).

A value that matches no mode falls through to the default throw path. Prefer
the plural `release-asserts-only` in new code and documentation; the singular
`release-assert-only` is an accepted alias.

In a release build the `SLANG_ASSERT` macro itself compiles away to an
optimizer hint, so there the variable governs only the asserts that still
reach the handler: `SLANG_ASSERT_FAILURE` and `SLANG_RELEASE_ASSERT`.

A verbatim copy of this reference lives in the repository's `CLAUDE.md` for
agent-facing use; the two are updated together.

On Windows, the `SLANG_IGNORE_ABORT_MSG` CMake option, which is ON by
default, makes CRT assertions and `abort()` print a message to stderr and
exit, and makes crashes (such as access violations) exit with their
exception code, instead of opening modal dialogs that block unattended
runs (see [building.md](/docs/building.md)).

[`--local-lldbinit`]: https://lldb.llvm.org/man/lldb.html#cmdoption-lldb-local-lldbinit
[codelldb]: https://marketplace.visualstudio.com/items?itemName=vadimcn.vscode-lldb
[lldb]: https://lldb.llvm.org/index.html
