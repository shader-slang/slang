<!--
SPDX-FileCopyrightText: The Khronos Group, Inc.
SPDX-License-Identifier: CC-BY-4.0
-->

# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

**Repository**: shader-slang/slang - A shading language for GPU programming
**Primary Language**: C++ with custom Slang language
**MCP Tool Available**: `mcp__deepwiki__ask_question` with repoName: "shader-slang/slang"

Reference other instruction files as well:

- @.github/copilot-instructions.md (shares formatting/testing/debugging info; this CLAUDE.md is the canonical source)

User-specific instructions for Slang (optional, may not exist):

- @~/.claude/slang-instructions.md

## Build System and Common Commands

### Building the Project

If you are running in a Windows sandbox, run extras\win-sandbox-build.bat to produce a build in
debug configuration. This script discovers Visual Studio, runs vcvarsall.bat, configures with the
`vs2022-dev` preset, prefers locally cached dependencies instead of fetching them over the network,
and defaults to building `slangc`, `slang-test`, and `slangi`. Pass extra target names if you need
something other than that default target set.

On non-Windows platforms (Linux/macOS), run cmake directly to build:

```bash
# Configure with default settings (Ninja Multi-Config)
cmake --preset default

# Configure with visual studio 2022 settings (Preferred on Windows)
# On Windows, SLANG_IGNORE_ABORT_MSG is ON by default, so CRT assertions,
# abort() and crashes print to stderr and exit instead of opening modal
# dialogs during unattended/LLM-driven builds and test runs. Pass
# -DSLANG_IGNORE_ABORT_MSG=OFF to get the dialogs back, for example to attach
# a debugger.
# Use -DSLANG_EMBED_CORE_MODULE=OFF to keep core module compilation separate
# from C++ source compilation. This way errors in *.meta.slang files (e.g.
# hlsl.meta.slang) do not break the C++ compile — slangc and slang-test still
# compile successfully, and the module errors are reported by the separate
# `slang-bootstrap -compile-core-module` step instead.
# Those errors still fail the build, though: generate_core_module_cache is an
# ALL target that depends on generate_core_module (source/slang/CMakeLists.txt),
# generate_core_module runs the bootstrap compile
# (source/slang-core-module/CMakeLists.txt), and slangc itself takes
# `REQUIRES generate_core_module_cache`, so even `--target slangc` runs it.
# What OFF buys you is a clean separation of meta-source errors from C++
# compilation errors, not a build that ignores meta-source errors.
cmake.exe --preset vs2022 -DSLANG_EMBED_CORE_MODULE=OFF

# Build Release/Debug binaries.
# It can take from 5 minutes to 20 minutes depending on the machine.
cmake --build --preset debug # Debug binary
cmake --build --preset release # Release binary

# Alternative: use workflow preset (configure + build in one step)
cmake --workflow --preset debug

# Build specific targets
cmake --build --preset debug --target slangc
cmake --build --preset debug --target slang-test
```

**sccache**: Pass `-DSLANG_USE_SCCACHE=ON` at configure time (or set `SLANG_USE_SCCACHE=1` env var) to use sccache as the compiler launcher for faster rebuilds. This automatically disables precompiled headers due to a known incompatibility. Requires `sccache` in PATH.

When building with `cmake --build`, redirect all of outputs to null-device.
When the build failed, then, re-run the same command without the redirections.
It is to avoid wasting the token usage of LLM.

Example,

```
# Print the build logs only when the initial attempt failed.
cmake --build --preset debug >/dev/null 2>&1 || cmake --build --preset debug
```

### Formatting

**Run `./extras/formatting.sh` before committing changes.** PRs must conform to the project's coding style. Use `./extras/formatting.sh --check-only` to verify without modifying files.

### Suppressing Unused Variable Warnings

When a variable declared in an `if` condition is unused inside the body (the condition exists only for its type-check side-effect), use the **C++17 if-init-statement** pattern instead of `SLANG_UNUSED`:

```cpp
// Preferred: C++17 if-init pattern
if (auto foo = as<IRFoo>(inst); foo)
{
    // foo not needed in body — the type check is the point
}

// Avoid: SLANG_UNUSED inside the body
if (auto foo = as<IRFoo>(inst))
{
    SLANG_UNUSED(foo);
}
```

For variables that are set but never read outside an `if` (e.g., a plain local variable), use `SLANG_UNUSED(var)` with a comment explaining why.

### Code craft

These rules apply to every change, by people and agents, and reviewers check them. The C++ subset,
file layout and naming conventions are in `docs/design/coding-conventions.md`.

Design follows the principled path, not the minimal-edit-distance path: the goal is a correct
representation that is robust by construction, even when that means a larger rework.

- **Fix the cause where it starts.** When a later phase meets a wrong shape, fix the phase that made
  it. A bug that shows up in emit usually starts upstream, in an IR pass, legalization,
  specialization, lowering or the AST/IR representation. Handle the whole class of inputs and their
  siblings, not only the case that failed. The front end decides semantic validity, target support
  and layout. An IR pass diagnoses only a target limit that appears after lowering, such as a
  resource local that a lowering pass creates, and emitters only print the IR. Of the correct
  designs, choose the simplest.
- **Assert what cannot happen.** If the design says a shape cannot occur, assert it: `SLANG_ASSERT`
  where the shape is built, `SLANG_RELEASE_ASSERT` for out-of-contract input to a helper. Do not
  return a default or write a branch for it. A guard that correct input never reaches is dead code.
  A shape that a user can write gets a diagnostic. Code that runs only after a reported error keeps
  a quiet guard, because an assert there turns the reported error into a crash.
- **Weigh each addition by its real risk and cost.** Do not add a guard, test hardening or comment
  for a failure that an earlier diagnostic, the test harness or CI already catches. Code on a hot
  path, such as name lookup, does no work that only rare cases need. Verify an automated reviewer's
  claim before you act on it, and stop when its suggestions do not converge.
- **Write each piece of logic once.** Repeated logic moves into one documented routine. Before you
  write a helper, look for one in `slang-ast-type.h`, `slang-ir-util.h` and the other `*-util.h`
  headers. A new kind of construct gets the same infrastructure as its peers. A routine has one
  purpose: a parameter that the routine tests to choose its path means two routines. Map or
  classify a thing in one place, and delete the code that a change makes unreachable.
  New code follows the conventions of the code around it. A fact is documented once, in its home,
  and other text links to it. A generated file changes only through its generator.
- **Put meaning in types.** Distinct cases are distinct types, enums or optionals, not flags,
  sentinel values or names. IR facts are attributes or decorations, not extra positional operands.
  A value has one representation: two spellings that mean the same thing are built the same way,
  and a key→value set is read by key, not by position.
- **Names say exactly what the thing is.** Use the project's established term. `get` cannot fail;
  `find` and `tryGet` can.
- **Keep control flow flat.** Put the early-outs first. One condition goes in each `if`. Give a
  value a name once and test the name; do not repeat a sub-expression inside and around a
  condition. Write the common case as the straight path. Each early-out asserts its precondition or
  has a comment that says when the case occurs and why the handling is correct.
- **Change only what was asked.** One PR solves one problem: a fix, a new restriction and an
  extension go in separate PRs, and a breaking change waits for a maintainer decision. Code that you
  move or rewrite meets the current standards. Do what a reviewer asked and what your reply
  promised. Keep a behavior change only if you can name the test that fails without it. Before you
  keep a change, ask whether the problem says that the representation is wrong.

**Unprincipled-fix check.** A fix is unprincipled when it repairs a shape after the fact instead of
fixing the producer. Before you finish a compiler change, list each new helper, fallback and special
case in the diff, and the existing mechanism it overlaps with. For each one, name the input shape,
the function that produces it, and the test that fails without it. Each of these patterns is
unprincipled until you show that the shape is valid input and that this layer owns the logic: a
custom equivalence check over `DeclRef`, `Val`, `Type` or witness values; syntax rebuilt from
checked semantic values; a helper that redoes substitution, lookup, generic solving or lowering for
one case; a walk over operands, substitutions or IR users to recover context; a consumer that
patches the output of an earlier phase; a special case for one subclass, magic name, argument index
or entry order.

Fix the producer so that `substitute`, `resolve` and the canonical builders make the values
identical. When practical, remove the change and run the smallest failing test to find the real
break. Passing tests alone do not justify the change. If it stays, the Process report says why the
shape is valid and why this layer owns it, with a code trace from producer to consumer.

Comments and text:

- **A doc comment states the contract.** It says what the declaration is or does and what it
  promises, in complete sentences, with an example when the behavior is not obvious. It does not
  say how it is implemented, who calls it, or which pass makes its input: if a change in a caller
  can make the comment wrong, the comment is wrong. Write a one-line brief, a blank line, then the
  details. Implementation notes go inside the body; the comment directly above a declaration is
  its doc comment.

  ```cpp
  /// Find the loop that encloses `stmt`.
  ///
  /// Returns null when `stmt` is not inside a loop.
  ```

- **An implementation comment explains the why.** It states the problem, the strategy, and why the
  strategy is better than the reasonable alternatives. It describes the code as it is now, with no
  issue numbers, PR numbers, dates or history of the change. It is descriptive and in the present
  tense, with "we" or a named thing as the subject ("We split X into Y because Z"), not a bare
  "This". It finishes the thought. If one line needs several paragraphs of justification, change
  the code instead: extract a named helper, assert the invariant, or simplify the condition.
  It does not repeat what the code, an assert or a name says, or describe code that lives elsewhere.
- **Every statement is precise and true.** Do not justify a behavior with "as in C++" or "as DXC
  does". Only an actor can act: write "the compiler rejects", not "the language rejects". Do not put
  an untested claim in a reply or a document: cite compiler output, a CI log or the normative
  specification. User-facing prose is plain: short sentences, each term defined before use.
- **A diagnostic says what is wrong.** Its message names the construct that caused the problem. A
  note can show related code or why the check failed, and a help line can suggest a fix. No part
  gives commands, design rationale, references to other languages, or flags and file extensions
  that are not part of the problem or its fix. It states the current status, such as "(allowed for
  compatibility)", not the history. Each conflicting part gets its own span, and a diagnostic about
  where a construct appears does not hide the errors inside it. A new restriction on code that
  compiled before starts as a warning. The parser diagnoses only syntax.

Review comments and PR text are descriptive too. The command form is only for procedures, such as
build steps.

Language changes:

- **Follow the language evolution process.** The spec's
  `specification/introduction-language-evolution.md` says which changes need a proposal, and such a
  change waits until its proposal is approved. A change that rejects code that compiled before, or
  changes what it means, takes effect only from an unreleased language version. Under released
  versions the compiler keeps the old behavior and warns, and
  `docs/user-guide/11-language-version.md` lists the change. The reference text is settled first,
  in a linked spec PR, and the code and tests implement it.
- **Design for the long term.** A feature exposes only what its targets can implement, shows a
  hidden runtime cost in its spelling, and can grow into the general mechanism without a breaking
  change. A declaration requires exactly the capability atoms it uses. New syntax accepts only the
  forms it lists: loosening a rule later is compatible, tightening it is not. Code with a sensible
  meaning gets support, not a new diagnostic.
- **Each concept has one definition.** Every construct and API uses it, and paired constructs behave
  alike. The compiler does not fold, and tests do not pin, a result that a target may define
  differently, such as an oversized shift. No result depends on the host toolchain, C library or
  locale. A command-line option only fills a default that the source leaves open.
- **Tests pin the semantics.** A test checks the observable result at the layer that implements it,
  not only that the code compiles. It compares equivalent spellings value by value and covers each
  variant, such as each language version. A check that a downstream compiler or driver makes
  unreliable is removed with a comment that says why, not weakened.
- **The reference describes the language as it is.** A page true to the current compiler lands now
  and is refined later. It covers every accepted construct, shows a deprecated form only in a remark
  that names its replacement, and states no accidental behavior as a rule. It is target-independent
  and states a few orthogonal rules, with examples in their own section.

### PR Workflow

1. **Format your code**: Run `./extras/formatting.sh` before committing
2. **Label your PR**: Use "pr: non-breaking" (default) or "pr: breaking change" when existing code can stop compiling or change what it does (see `CONTRIBUTING.md`); the PR description names each silent change of behavior
3. **Include tests**: Add regression tests as `.slang` files under `tests/`
4. **Write the PR description in this required five-part format:**

   1. **Motivation** — the problem, with a concrete example or motivating test case.
   2. **Proposed solution** — the approach, and why it is the principled one.
   3. **Change summary** — a table or list of the files or areas touched and what each does.
   4. **Concepts and vocabulary** — a short glossary between the change summary and the process
      report. It restates only the codebase-specific or subtle terms that the report uses (for
      example witness / `getSub`, facet / `getInheritanceInfo`, the fixpoint solver, or a
      distinction the fix depends on). It does not explain well-known concepts such as interface or
      associated type.
   5. **Process report** — a logical reason for _every_ change, and why it is necessary and
      principled rather than a workaround. For a **cascading** issue, it gives the motivating test
      case and a **code trace** (the exact functions or instructions involved). For each change
      that handles, guards or special-cases an input shape, it says whether that shape is correct
      or whether its producer should have been fixed, so a reviewer can confirm the layer.

   Write for a reviewer who learns the scenario for the first time. Start with "Consider this
   example:" and the full relevant input, not only a type or function name: the user code, command
   or other input that triggers a compiler change, or the affected text or command for a
   documentation or tooling change. For a compiler change, then explain in prose, step by step, what
   the compiler builds, how it flows through named functions or IR instructions, and why the fix
   keeps the invariant. Do not use terse labels such as "AST trace". This worked-example style is
   for PR descriptions only; source comments follow the comment rules above.

   Keep a scratch log while you work: the problem and an example, blockers, how one fix exposes the
   next, the fix for each issue and why it is principled, and the alternatives you rejected.
   Distill it into the PR description, and do not commit it.

### Testing

slang-test must run from repository root

```bash
# Run all tests with multiple servers (takes from 10 to 30 minutes)
./build/Release/bin/slang-test -use-test-server -server-count 8

# Run specific test
# The test file must be placed under "tests/" directory
./build/Release/bin/slang-test tests/path/to/test.slang

# Run unit tests
./build/Release/bin/slang-test slang-unit-test-tool/
```

**Writing Tests Without GPU**:

- Use CPU compute: `//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=CHECK):-output-using-type`
- Use interpreter: `//TEST:INTERPRET(filecheck=CHECK):`
- Choose the target of a `COMPARE_COMPUTE` line with the `targets=` option (for example `targets=cpu`, `targets=vk`, `targets=cuda`, `targets=all`). Do not use the arguments `-cpu`, `-vk`, `-cuda`, `-metal`, `-wgpu`, `-llvm` or `-emit-spirv-via-glsl`; `slang-test` gives a warning for them.
- Example test structure in `tests/language-feature/lambda/lambda-0.slang`

**Diagnostic Tests** (see `docs/diagnostics.md` for full details):

Use `//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):` as the test directive to verify that the compiler emits expected diagnostics. Annotations in comments match against compiler output by message text, severity, or error code. Carets align to columns on the preceding source line:

```slang
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target spirv
int foo = undefined;
//CHECK: E01234
//CHECK:  ^^^^^^^^^ error
```

**SPIRV Validation**:

- Set `SLANG_RUN_SPIRV_VALIDATION=1` when using `slangc -target spirv`
- Don't use system's `spirv-val` tool (may be outdated)

### Slang Command Line Usage

**IMPORTANT:** Slang uses single dashes for multi-character options (not double dashes like most tools):

- Use `-help` (not `--help`)
- Use `-target spirv` (not `--target spirv`)
- Use `-dump-ir` (not `--dump-ir`)
- Use `-stage compute` (not `--stage compute`)

### AVOID These Debugging Options

**DO NOT USE** these options as they are unmaintained, unreliable or unnecessary:

- slangc with `-dump-ast`, `-dump-intermediate-prefix`, `-dump-intermediates`,
  `-dump-ir-ids`, `-serial-ir`, and `-dump-repro`.
- slang-test with `-api`

### Repro Tooling

`-load-repro` and `-extract-repro` are specialized repro tools; use them when
working on repro handling. Inputs are validated before use.

## Architecture Overview

### Core Components

**Compiler Pipeline**:

- **Lexer** (`source/compiler-core/slang-lexer.cpp`): Tokenizes source code
- **Preprocessor** (`source/slang/preprocessor/slang-preprocessor.cpp`): Handles #include, macros, conditionals
- **Parser** (`source/slang/parser/slang-parser.cpp`): Recursive descent parser producing AST
- **Semantic Checker** (`source/slang/slang-check.cpp`, `source/slang/semantic-checking/slang-check-*.cpp`): Type checking, name resolution, validation
- **IR Generation** (`source/slang/lower-to-ir/slang-lower-to-ir.cpp`): Converts AST to Slang IR
- **IR Passes** (`source/slang/ir-passes/slang-ir-*.cpp`): Optimization and lowering passes
- **Code Emission** (`source/slang/emission/slang-emit-*.cpp`): Target-specific code generation

**Key Directories**:

- `source/core/`: Core utilities (strings, containers, file system, platform abstractions)
- `source/compiler-core/`: Compiler infrastructure (diagnostics, downstream compilers)
- `source/slang/`: Main compiler implementation (frontend, IR, backend)
- `source/slangc/`: Command-line compiler tool
- `source/slang-core-module/`, `source/slang-glsl-module/`, `source/standard-modules/`: Standard library modules
- `source/slang-wasm/`: WebAssembly bindings
- `source/slang-record-replay/`: API call record/replay
- `source/slang-rt/`: Runtime library
- `tools/`: Development and testing tools
- `include/`: Public API headers (`slang.h`)
- `external/`: Third-party dependencies and submodules
- `prelude/`: Built-in language definitions and standard library
- `tests/`: Comprehensive test suite
- `docs/`: Project documentation (user guide in `docs/user-guide/`)
- `build/source/slang/fiddle/`: Generated code from FIDDLE macros (created during build)

### Compilation Model

**Key Concepts**:

- **CompileRequest**: Bundles options, input files, and code generation requests
- **TranslationUnit**: Collection of source files (HLSL: one per file, Slang: all files together)
- **EntryPoint**: Function name + pipeline stage to compile
- **Target**: Output format (DXIL, SPIR-V, etc.) + capability profile

**Supported Targets**:

- Direct3D 11/12 (HLSL output)
- Vulkan (SPIR-V, GLSL output)
- Metal (MSL output) - experimental
- WebGPU (WGSL output) - experimental
- CUDA/OptiX (C++ output)
- CPU (C++ output, executables, libraries)

## Development Workflow

### Adding New Language Features

1. Update lexer for new tokens (`source/compiler-core/slang-lexer.cpp`)
2. Extend parser for new syntax (`source/slang/parser/slang-parser.cpp`)
3. Add semantic analysis (`source/slang/semantic-checking/slang-check-*.cpp`)
4. Implement IR generation (`source/slang/lower-to-ir/slang-lower-to-ir.cpp`)
5. Add code generation for each target backend (`source/slang/emission/slang-emit-*.cpp`)
6. Write comprehensive tests under `tests/`

### Common Development Tasks

- **Adding an IR instruction**: Update the Lua definition files in `source/slang/ir/slang-ir-insts.lua`, then regenerate
- **Adding a built-in function**: Add to appropriate module in `prelude/`
- **Adding a new target**: Implement new emitter in `source/slang/emission/slang-emit-*.cpp`

### Capability Atoms Documentation

**`docs/user-guide/a4-02-reference-capability-atoms.md` is auto-generated — never edit it directly.**

It is produced by `slang-capability-generator` from `source/slang/slang-capabilities.capdef`. To add or update a capability atom's description:

1. Add or update the `///` doc comment immediately before the `def` or `alias` in `slang-capabilities.capdef`:
   ```
   /// My description here.
   alias myatom = ...;
   ```
2. Regenerate the doc:
   ```bash
   cmake --build --preset debug --target slang-capability-generator
   mkdir -p build/capgen-out
   ./build/generators/Debug/bin/slang-capability-generator \
       source/slang/slang-capabilities.capdef \
       --target-directory build/capgen-out \
       --doc docs/user-guide/a4-02-reference-capability-atoms.md
   ```
3. Commit the updated `slang-capabilities.capdef` and the regenerated `.md` together.

Note: the `///` comment must be on the **public alias** (e.g. `alias node = _node;`), not on the internal `def _node : stage;` atom, for the description to appear under the public name.

### Modifying Public Headers (`include/`)

All files under `include/` are public API. Changes must preserve binary (ABI) and source
compatibility for callers compiled against older versions of the header.

#### Enums

- **Never insert a new enumerator in the middle of an existing enum.** Insertion shifts all
  subsequent integer values, silently breaking any caller that stores or compares the value.
- **Always append** new enumerators immediately before the terminal count/sentinel member
  (e.g. `CountOf`, `Count`, `NUM_*`), assigning an explicit integer value (the next sequential
  integer after the preceding enumerator).
- **Removed enumerators**: rename to `REMOVED_<Name>` and keep the original integer value.
  Never reuse or reclaim a retired integer.

#### Virtual tables (COM interfaces)

Slang's public interfaces (`ISession`, `IModule`, `IComponentType`, etc.) are COM-style
vtables declared with `virtual` methods in `include/slang.h`. The vtable layout is fixed by
declaration order. Violating these rules corrupts the vtable and causes silent crashes or
wrong-method dispatch for any caller compiled against an older header.

- **Never reorder virtual methods** within an interface.
- **Never change a virtual method's signature** (return type, parameter types, calling
  convention, or `SLANG_MCALL` decoration).
- **Never insert a new virtual method** in the middle of an interface — append only, at the
  end of the interface before the closing brace.
- **Never remove a virtual method** — replace its body with a stub that returns
  `SLANG_E_NOT_IMPLEMENTED` and keep the declaration in place.
- Avoid extending an existing public COM interface in place when clients may implement or
  query it by UUID. Prefer adding a new derived/versioned interface with its own UUID, while
  keeping the original interface declaration and UUID supported for existing callers.

### Debugging tools

#### IR Dump (`-dump-ir`)

```bash
# Dump IR at every pass (use with -target and -o to avoid mixing output)
slangc -dump-ir -target spirv-asm -o tmp.spv test.slang | python extras/split-ir-dump.py

# Dump IR before/after a specific pass
slangc -dump-ir-before specializeModule -dump-ir-after specializeModule -target spirv-asm -o tmp.spv test.slang > pass.dump
```

- Always combine `-dump-ir` with `-target` (otherwise compilation stops early) and `-o <file>` (otherwise target code mixes with IR on stdout)
- Use `extras/split-ir-dump.py` to split large dumps into per-pass files. See `extras/split-ir-dump.md` for details.
- You can insert `dumpIRToString()` in C++ code and write to a file with `File::writeAllText()` for ad-hoc inspection.

#### InstTrace

Trace where a problematic IR instruction was created:

```bash
python3 ./extras/insttrace.py <debugUID> ./build/Debug/bin/slangc tests/my-test.slang -target spirv
```

#### SPIRV Tools

- `slangc -target spirv-asm` — compile to SPIRV assembly
- Set `SLANG_RUN_SPIRV_VALIDATION=1` for static validation; use `-skip-spirv-validation` to see SPIRV output even when validation fails
- `slangc -target spirv-asm -emit-spirv-via-glsl` — generate reference SPIRV via GLSL for comparison

#### Assertion Behavior (`SLANG_ASSERT`)

On Windows, assertion failures normally open a modal dialog that blocks execution. Set the `SLANG_ASSERT` environment variable to control this:

| Value                 | Behavior                                                                                                                       |
| --------------------- | ------------------------------------------------------------------------------------------------------------------------------ |
| `system`              | Use the system `assert()`, which shows a modal dialog and allows the developers to attach the debugger                         |
| `debugbreak`          | When a debugger is already attached, it will hit a debug-break; fall back to `system` behavior when a debugger is not attached |
| `release-assert-only` | Skip debug-only assertions (`SLANG_ASSERT`, `SLANG_ASSERT_FAILURE`) and continue; `SLANG_RELEASE_ASSERT` still fires           |
| _(unset)_             | Throws an exception                                                                                                            |

On Windows, the CMake option `SLANG_IGNORE_ABORT_MSG`, which is ON by default, links an initializer into every
executable and DLL that `slang_add_target` builds. It makes CRT assertions (`_ASSERTE`, STL debug checks,
debug-heap checks such as `__acrt_first_block == header`), `assert()`, `abort()` and uncaught exceptions print
a message naming the failing module to stderr and exit at once, instead of opening a modal dialog that blocks
until someone clicks it. A crash such as an access violation exits with the exception code as its exit code,
without the Windows Error Reporting or just-in-time debugger dialog. A CRT assertion still breaks into an
attached debugger. The `system` mode above goes through `assert()`, so with this option it prints and exits as
well. The default suits unattended automation with LLM workflow; configure with `-DSLANG_IGNORE_ABORT_MSG=OFF`
when you want the modal dialogs, for example to attach a debugger. Toggling the option only relinks binaries.

#### RTX Remix Testing

Use the `/repro-remix` skill or see `extras/repro-remix.md`.

### IR System

- Slang uses a custom SSA-based IR (not LLVM)
- IR instructions defined in `slang-ir-insts.h` (generated from Lua)
- Extensive IR pass framework for optimization and lowering
- Target-specific legalization passes before code emission

### Language Server

- Language Server Protocol implementation in `source/slang/language-server/slang-language-server.cpp`
- Supports IntelliSense, completion, diagnostics, formatting
- Used by VS Code and Visual Studio extensions

### Module System

- Slang supports separate compilation via modules
- Modules can be compiled to IR and linked at runtime
- Optional obfuscation for distributed modules
- Core language features defined as modules in `prelude/`

### Generated files

- The enum values starting with `kIROp_` are defined in a generated file, `build/source/slang/fiddle/slang-ir-insts-enum.h.fiddle`
- `FIDDLE()` and `FIDDLE(...)` statements in AST node declarations indicate that additional source is generated and included from `build/source/slang/fiddle`, providing static type system and reflection metadata, visitor support, and serialization support.

### Rebuilding after `hlsl.meta.slang` / `core.meta.slang` changes

The core module source (`hlsl.meta.slang`, `core.meta.slang`, etc.) is embedded into the `slang-bootstrap` binary at compile time. After modifying these files, force CMake to observe the newer timestamp, regenerate the core-module headers through the build graph, then rebuild `slangc` with the preset/configuration you are using:

```bash
cmake -E touch source/slang/hlsl.meta.slang   # or whichever meta file changed
cmake --build --preset <preset> --target generate_core_module_headers
cmake --build --preset <preset> --target slangc
```

Use the same `<preset>` you use for the build, such as `debug`, `release`, or `releaseWithDebugInfo`. The `generate_core_module_headers` target invokes the correct `slang-bootstrap` binary for that host/configuration, including Windows `.exe` paths and non-Debug output directories.

If you skip the `cmake -E touch` step the cached bootstrap binary may silently embed the OLD source, and diagnostics from the bootstrap step will not match the current source file — a sure sign the binary is stale.

### HLSL named-constant emission rule

**Never emit HLSL enum / named-constant values as hard-coded integers.** DXC maps named constants (attribute strings, flag identifiers, etc.) at parse time; if we bake in a numeric value and DXC later changes the internal mapping the generated HLSL will silently break.

The correct pattern:

1. **Define a Slang enum** (or a set of named intrinsic-backed constants) for each group of conceptual values (e.g. `NodeLaunch` mode, Barrier flag sets).
2. **Store the name, not the integer, in the IR.** Use `IRStringLit` operands (as `NodeLaunchDecoration` does) or a `Ref<T>` / intrinsic-based accessor that preserves the identifier through to emission.
3. **Provide a mapping function** in the HLSL emitter (`slang-emit-hlsl.cpp` or `slang-emit-c-like.cpp`) that converts the stored enum/string value back to the HLSL source name so that emitted code reads e.g. `[NodeLaunch("broadcasting")]` not `[NodeLaunch(0)]`.

Examples of this pattern already in the codebase:

- `NodeLaunchDecoration` stores the mode as `IRStringLit("broadcasting")` and the emitter re-emits the string verbatim.
- Work-graph output record `Get()` returns `Ref<T>` backed by `__intrinsic_asm ".Get"` so the emitted HLSL says `.Get(i)` (an l-value in HLSL) rather than an integer offset.

#### Pattern: emitting enum values as target named constants

Use this when a Slang enum must be emitted as named constants rather than integers (e.g. `UAV_MEMORY` instead of `1`).

1. **Define the C++ enum in `slang-type-system-shared.h`** (inside `namespace Slang`, plain `enum` not `enum class` so values implicitly convert to `int`). This header is transitively included by both the core-module source and the emitters.

2. **Mirror it as a Slang enum in the appropriate `*.meta.slang` file**, pulling the actual values from C++ via `$(...)` splices so the two definitions stay in sync:

   ```slang
   enum MyFlags : uint { FlagA = $(MyFlags::FlagA), FlagB = $(MyFlags::FlagB) }
   ```

3. **Declare a `__intrinsic_op` converter in the `.meta.slang` file** to represent the enum-to-string conversion in the IR:

   ```slang
   __intrinsic_op(getEnumMyFlags)
   int GetEnumMyFlags(MyFlags f);
   ```

   The mnemonic passed to `__intrinsic_op(...)` must exactly match the Lua key in the next step.

4. **Register the new IR op in `slang-ir-insts.lua`** and add a stable ID in `slang-ir-insts-stable-names.lua`.

5. **Emit the named-constant string in the target emitter** (e.g. `tryEmitInstExprImpl` in `slang-emit-hlsl.cpp`): keep the IR operation tied to the symbolic enum or intrinsic value, then map each accepted bit or value to its HLSL named-constant string and write it out with `m_writer->emit(...)`. Do not document or implement examples that recover HLSL source names from raw integer positions.

### Git commit message

- Don't mention Claude on the commit message

### Debugging with slangpy

Use the `/slangpy-debug` skill to build slangpy from source with your local Slang build for compatibility testing.

## Cross-Platform Considerations

**Supported Platforms**:
Windows (x64/ARM64), Linux (x64/ARM64), macOS (x64/ARM64), WebAssembly

**Platform Abstractions**:
Use utilities in `source/core/` for file system, process management, platform detection

**Graphics APIs**:
Code generation supports all major APIs but runtime testing requires appropriate drivers/SDKs

**WSL on Windows**:
When running under WSL environment, try to append `.exe` to the executables to avoid using Linux binaries

- Use `cmake.exe` instead of `cmake`,
- Use `python.exe` instead of `python`,
- Use `gh.exe` instead of `gh` and so on.

### Release Process

Use the `/slang-release-process` skill to push a new release. See `.claude/skills/slang-release-process/SKILL.md` for the full workflow.

## Additional Documents

- User-facing documentation: `docs/user-guide/`
- Language specification: see below

### Formal Specification

Clone `https://github.com/shader-slang/spec.git` under `external/` if needed. Specification files are in `external/spec/specification/`, feature proposals in `external/spec/proposals/`.
