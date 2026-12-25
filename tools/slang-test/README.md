# Slang Test

Slang Test (`slang-test`) is a command-line tool that coordinates and runs the Slang test suite. It acts as a test runner hub, executing various types of tests and collecting their results.

## Basic Usage

```bash
slang-test [options] [test-prefix...]
```

If no test prefix is specified, all tests will be run. Test prefixes can be used to filter which tests to run, and include the path with directories separated by '/'.

Example:

```bash
slang-test -bindir path/to/bin tests/compute/array-param
```

## Command Line Options

### Core Options

- `-h, --help`: Show help message
- `-bindir <path>`: Set directory for binaries (default: the path to the slang-test executable)
- `-test-dir <path>`: Set directory for test files (default: tests/)
- `-v`: Enable verbose output
- `-verbose-paths`: Use verbose paths in output
- `-hide-ignored`: Hide results from ignored tests

### API Control Options

- `-api <expr>`: Enable specific APIs (e.g., 'vk+dx12' or '+dx11')
- `-compile-test [true|false]`: Run the tests that use no render API, such as `SIMPLE` tests
  (default: true). With `false`, a `COMPILE` line that prepares the input
  of a test that uses an API, and a line that needs NVRTC, still run.
- `-synthesizedTestApi <expr>`: Set APIs for synthesized tests
- `-skip-api-detection`: Skip API availability detection

API expression syntax:

- Use `+` or `-` to add or remove APIs from defaults
- Examples:
  - `vk`: Vulkan only
  - `+vk`: Add Vulkan to defaults
  - `-dx12`: Remove DirectX 12 from defaults
  - `all`: All APIs
  - `all-vk`: All APIs except Vulkan
  - `vk+dx11`: Only Vulkan and DirectX 11

Available APIs:

- Vulkan: `vk`, `vulkan`
- DirectX 12: `dx12`, `d3d12`
- DirectX 11: `dx11`, `d3d11`
- Metal: `mtl`, `metal`
- CPU: `cpu`
- CUDA: `cuda`
- WebGPU: `wgpu`, `webgpu`
- LLVM: `llvm`

### Test Execution Options

- `-server-count <n>`: Set number of test servers. The default is the number of logical CPU cores,
  at most 32 (virtual machines can report more cores than they can use). The default is 4 when
  the core count is unknown. A count of 1 runs the tests in-process, without a test server.
- `-use-shared-library`: Run tests in-process using shared library
- `-use-test-server`: Run tests using test server
- `-use-fully-isolated-test-server`: Run each test in isolated server
- `-cache-rhi-device [true|false]`: Reuse the GPU device between tests (default: true)
- `-shuffle-tests`: Shuffle the order of the test files. `-shuffle-seed <seed>` sets the seed.
- `-explicit-test-order`: Run the tests in the order of the test prefixes on the command line, and
  in alphabetical order for the tests of one prefix. It cannot be used with `-shuffle-tests`.
- `-order-by-device [true|false]`: Run the tests that need a GPU device in the order of
  their device (default: true). slang-test first runs all other tests. Then the test servers
  take the GPU tests from one list that is sorted by API. All servers work on the same device
  at the same time, so each server creates a device once, and does not switch between devices.
  When the key changes, a test server releases the devices that it created for the earlier keys.
  With `-shuffle-tests` or `-explicit-test-order`, the tests of one device follow the shuffled
  or explicit order of the files.

To see how well the device cache works, set the environment variable
`SLANG_TEST_DEVICE_CACHE_STATS`. Each test server then prints the number of cache hits, misses
and evictions, and the peak number of devices, when it exits.

### Output Options

- `-appveyor`: Use AppVeyor output format
- `-travis`: Use Travis CI output format
- `-teamcity`: Use TeamCity output format
- `-xunit`: Use xUnit output format
- `-xunit2`: Use xUnit 2 output format
- `-show-adapter-info`: Show detailed adapter information

### Other Options

- `-generate-hlsl-baselines`: Generate HLSL test baselines
- `-emit-spirv-via-glsl`: Emit SPIR-V through GLSL instead of directly
- `-expected-failure-list <file>`: Specify file containing expected failures
- `-include-list <file>`: Specify file containing the only tests to run, in the
  same format as `-exclude-list`. The file must have at least one entry.
- `-exclude-list <file>`: Specify file containing tests to exclude. Each line is
  either a source-path prefix, or the name of one expanded subtest
  (`<path>.<n>`, e.g. `tests/compute/parameter-block.slang.6`).
- `-skip-list <file>`: The same as `-exclude-list`.
- `-exclude-prefix <prefix>`: Exclude tests, with the same two forms as
  `-exclude-list`.

Both forms are matched by the same rule: an entry of the form `<path>.<n>`
selects that subtest only — `foo.slang.6` never matches `foo.slang.60` —
and anything else is a path prefix matching every subtest of a matching
file. Subtest exclusion happens _before_ the subtest is dispatched, which is
what makes it usable for a variant that crashes the worker; an
`-expected-failure-list` entry cannot help there, because it reclassifies a
result only after the test returns.

## Test Types

Tests are identified by a special comment at the start of the test file: `//TEST:<type>:`

To ignore a test, use `//DISABLE_TEST` instead of `//TEST`.

`slang-test` recognizes `TEST`, `DISABLE_TEST` and `TEST_IGNORE_FILE` as the keywords of a directive line. A line whose keyword is shaped like one of them (it ends with `_TEST` or starts with `TEST_`), but is none of them or the exempted `TEST_INPUT`, fails the whole file with an error instead of being silently skipped — a typo like `//DISABLED_TEST:` used to drop its tests from the run without a trace. `TEST_INPUT` lines are recognized but exempt from the rule: they are render-test input data, silently ignored — though a typo of one (for example `//TEST_INPUTT:`) keeps the shape and fails the file, exactly like any other misspelling. Other comment directives, for example `//CHECK:` annotations, are data and stay silently ignored. The old `DIAGNOSTIC_TEST` keyword is deprecated: a `//DIAGNOSTIC_TEST:` line still runs as `TEST` during a grace period, and `slang-test` prints a warning that names the replacement, `TEST` (or `DISABLE_TEST` for a disabled line) — the `diag=` option does the diagnostic work. A later change makes the keyword an error (https://github.com/shader-slang/slang/issues/14970).

Available test types:

- `SIMPLE`: Runs the slangc compiler with specified options after the command
- `REFLECTION`: Runs slang-reflection-test with the options specified after the command
- `COMPARE_COMPUTE`: Runs render-test to execute a compute shader and writes the result to a text file. The test passes if the output matches the expected content
- `COMPARE_COMPUTE_EX`: Same as COMPARE_COMPUTE, but supports additional parameter specifications
- `COMPARE_RENDER_COMPUTE`: Runs render-test with "-slang -gcompute" options and compares text file outputs
- `EXECUTABLE`: Builds the test file to an executable for the host with `slangc -target exe`, runs it, and checks its exit code and its output. See [Host executable test](#host-executable-test)
- `LANG_SERVER`: Tests Language Server Protocol features by sending requests (like completion, hover, signatures) and comparing responses with expected outputs. See [Language server tests](#language-server-tests)

Deprecated test types (do not create new tests of these kinds, and we need to slowly migrate existing tests to use SIMPLE, COMPARE_COMPUTE(\_EX) or COMPARE_RENDER_COMPUTE instead):

- `COMPARE_HLSL`: Runs the slangc compiler with forced DXBC output and compares with a file having the '.expected' extension
- `COMPARE_HLSL_RENDER`: Runs render-test to generate two images - one using HLSL (expected) and one using Slang, saving both as .png files. The test passes if the images match
- `COMPARE_HLSL_CROSS_COMPILE_RENDER`: Runs render-test to generate two images - one using Slang and one using -glsl-cross. The test passes if the images match
- `COMPARE_HLSL_GLSL_RENDER`: Runs render-test to generate two images - one using -hlsl-rewrite and one using -glsl-rewrite. The test passes if the images match
- `COMPARE_GLSL`: Runs the slangc compiler both through Slang and directly, then compares the SPIR-V assembly output
- `HLSL_COMPUTE`: Runs render-test with "-hlsl-rewrite -compute" options and compares text file outputs
- `CROSS_COMPILE`: Compiles using GLSL pass-through and through Slang, then compares the outputs

### Runtime test with multiple targets

Use `COMPARE_COMPUTE`, `COMPARE_COMPUTE_EX` or `COMPARE_RENDER_COMPUTE` to test the runtime behavior of a shader.

```
//TEST:COMPARE_COMPUTE(filecheck-buffer=CHECK): -output-using-type
```

By default, the test runs for all targets with an API that the machine supports. To specify or limit the targets, use the option `targets=`:

```
//TEST:COMPARE_COMPUTE(targets=all-cuda, filecheck-buffer=CHECK): -any-options-as-needed
```

By default, `targets=all` is implied.

Such a line runs once for each target, like a loop over the targets. The line itself does not run. For each target, `slang-test` adds the arguments of the target to the line and runs it. In the test result, the name of each test has the target in parentheses, for example:

```
tests/compute/my-test.slang.1 (dx11)
tests/compute/my-test.slang.1 (dx12)
tests/compute/my-test.slang.1 (vk)
tests/compute/my-test.slang.1 (glsl)
tests/compute/my-test.slang.1 (wgpu)
...
```

The name in parentheses is the target of the test. A test of another command that uses a render API has the name of that API in parentheses, for example `tests/cpp-compiler/c-compile.c (cpu)`. The test of a line of the old format (see below) is also named in this way.

The number in the name is the index of the test line in the file. It is the same for all targets of a line. Line 0 has no number. The number does not depend on the APIs of the machine, so a name is the same on every machine. Use the whole name in a list of expected failures, or in `-exclude-prefix` and `-exclude-list`. The entry `tests/compute/my-test.slang.1` selects all targets of the line, and the entry `tests/compute/my-test.slang.1 (vk)` selects one target.

To test with different command-line arguments, add more lines. Each line makes its own tests for each target:

```
//TEST:COMPARE_COMPUTE(targets=all-cuda, filecheck-buffer=CHECK): -Xslang -DTEST_A
//TEST:COMPARE_COMPUTE(targets=all-cuda, filecheck-buffer=CHECK): -Xslang -DTEST_B
```

#### The commands

The three commands differ only in the arguments that they add to the `render-test` command line:

| Command                  | Adds        |
| ------------------------ | ----------- |
| `COMPARE_COMPUTE`        | `-compute`  |
| `COMPARE_COMPUTE_EX`     | nothing     |
| `COMPARE_RENDER_COMPUTE` | `-gcompute` |

Use `COMPARE_COMPUTE` for a compute test. Do not write `-compute` on the line, because the command adds it.

Use `COMPARE_COMPUTE_EX` only for a test that must choose its own mode, for example `-mesh`, `-task` or `-rt`. The command adds no argument, so the line must have the mode argument.

#### Old format: a render API argument

A line of these commands should not choose its target with an argument. The arguments that choose a target are a render API (`-vk`, `-cpu`), a language that implies one (`-wgsl`), and the path of the compiler to the code of the target (`-emit-spirv-directly`, `-emit-spirv-via-glsl`, `-emit-cpu-via-cpp`, `-emit-cpu-via-llvm`). A line like this has the old format. `slang-test` runs it as one test on that target, and prints a warning. The text of the warning names the option to use, for example `targets=glsl` for `-emit-spirv-via-glsl`. For example, the line below gets a warning that asks for `targets=vk`:

```
//TEST:COMPARE_COMPUTE(filecheck-buffer=CHECK): -vk -output-using-type
```

Write the line like this:

```
//TEST:COMPARE_COMPUTE(targets=vk, filecheck-buffer=CHECK): -output-using-type
```

A line that has both `targets=` and an argument that chooses the target is an error, because the two choose the target twice. A line that `DISABLE_TEST` disables does not run, so it gets no warning.

#### The option `targets=`

The value of `targets=` is a list of names, separated by plus signs (`+`). These names are valid:

| Name         | Arguments of `render-test`   | Render API | Predefined macro |
| ------------ | ---------------------------- | ---------- | ---------------- |
| `vk`         | `-vk -emit-spirv-directly`   | `vk`       | `TARGETS_VK`     |
| `glsl`       | `-vk -emit-spirv-via-glsl`   | `vk`       | `TARGETS_GLSL`   |
| `dx11`       | `-dx11`                      | `dx11`     | `TARGETS_DX11`   |
| `dx12`       | `-dx12`                      | `dx12`     | `TARGETS_DX12`   |
| `metal`      | `-metal`                     | `mtl`      | `TARGETS_METAL`  |
| `cuda`       | `-cuda`                      | `cuda`     | `TARGETS_CUDA`   |
| `cpp`        | `-cpu`                       | `cpu`      | `TARGETS_CPP`    |
| `wgpu`       | `-wgpu`                      | `wgpu`     | `TARGETS_WGPU`   |
| `llvm`       | `-llvm`                      | `llvm`     | `TARGETS_LLVM`   |
| `all`        | every target in this table   |            |                  |
| `all-<name>` | every target except `<name>` |            |                  |
| `none`       | no target                    |            |                  |

`cpp` and `llvm` are the two targets that run on the CPU. `cpp` runs the code that the C++ back end of the compiler emits, and `llvm` runs the code that the LLVM back end emits.

The column "Render API" is the API that the target runs on. The options `-api` and `-synthesizedTestApi` of `slang-test` take the names of this column, and not the names of the targets. For example, `slang-test -api cpu` runs the `(cpp)` tests, and `slang-test -api vk` runs the `(vk)` tests and the `(glsl)` tests.

Use `all-<name>` for a test that cannot run on a target. For example, `targets=all-vk-cuda` runs on every target except `vk` and `cuda`, and `targets=vk+metal+cpp` runs on these three targets only.

Use `none` for a line that must not run on any target, for example a disabled test that has no target to name. The line makes no test. `none` is the whole value, so `none+vk` is an error. A list that removes every target, such as `all-vk-glsl-dx11-dx12-metal-cuda-cpp-wgpu-llvm`, is also an error, because the author must write `none` to say it.

The result is the union of the tokens. A hyphen between names removes more than one target: `all-vk-cuda` is `all` without `vk` and `cuda`. Only `all-<name>` removes a target. A token such as `-vk` is an unknown name, and `slang-test` reports an error. The tests have the order of the table above, and a target does not run twice.

Follow these rules:

- `slang-test` makes a test only for an API that the machine has, and that the option `-synthesizedTestApi` allows. By default, all APIs are allowed.
- A line runs for all of its targets. Another line of the file does not change this, even if that line tests the same target. For example, `targets=all` with `-option-a` and `targets=cuda` with `-option-b` give two different `cuda` tests.
- A `DISABLE_TEST` line does not switch a target off for another line. Use `targets=all-<name>`.
- Use `+` between the names, and not a comma. A comma separates the options of the test line, so `targets=vk,cpp` is the option `targets=vk` and the option `cpp`. `slang-test` reports an error for this.
- An unknown name is an error. `slang-test` does not skip it.
- An `EXECUTABLE` line supports the names `cpp` and `llvm` only (see [Host executable test](#host-executable-test)). Other test commands, such as `SIMPLE`, do not support `targets=`. `slang-test` reports an error for them.

#### The old name `cpu`

The target `cpp` had the name `cpu`. `targets=` still accepts `cpu` as another name of `cpp`, so that a test line of a branch that started before the change of the name does not fail. For example, `targets=cuda+cpu` and `targets=all-cpu` select the same targets as `targets=cuda+cpp` and `targets=all-cpp`. `slang-test` prints a warning for such a line, and the warning has the value to write. A line that `DISABLE_TEST` disables does not run, so it gets no warning.

```
warning: the test line in file 'tests/compute/my-test.slang' has an old name of a target in the option 'targets=cuda+cpu'. Write 'targets=cuda+cpp'. The macro 'TARGETS_<NAME>' of the target also has the new name.
```

Only the option `targets=` accepts the old name. The name of the test is `tests/compute/my-test.slang (cpp)`, and the test defines the macro `TARGETS_CPP`. No test defines `TARGETS_CPU`. A list of tests, such as `tests/skip-force-g3.txt`, names a test as `slang-test` prints it, so an entry `tests/compute/my-test.slang (cpu)` does not match this test: write `(cpp)` in the entry. The valid names in an error message do not have `cpu`. Do not write `cpu` in a new test line: a later change removes the name.

#### The option `cache-device=false`

By default, a test-server keeps the GPU device of a test and gives it to the next tests (see `-cache-rhi-device`). Some tests make a device hold much memory until the device is destroyed. For example, `tests/bugs/stk-chk.slang` puts large arrays on the stack of each thread, and the Vulkan driver then holds about 4 GB of memory for that device. Add `cache-device=false` to such a line. The test then gets its own device, and the device is destroyed when the test ends:

```
//TEST:COMPARE_COMPUTE(targets=all-dx11-metal, cache-device=false):-g0
```

The only value of the option is `false`. Another value is an error.

#### The options `id=` and `wait=`

`slang-test` runs the tests of one file in parallel, on different threads. A test can need a file that an earlier test of the same file writes. For example, one line compiles a module, and the next line links it. Give the first line an `id=` and add `wait=` with that id to the line that needs the file. The second test then starts after the first test finishes:

```
//TEST:COMPILE(id=compile): tests/serialization/serialized-module.slang -o tests/serialization/serialized-module.slang-module
//TEST:COMPARE_COMPUTE(targets=all, wait=compile):-xslang -r -xslang tests/serialization/serialized-module.slang-module
```

- An id belongs to one file, and two files can use the same id. Two lines of one file can have the same id. A test that waits for the id starts after all of them.
- A line with `targets=` makes one test for each target. A test that waits for an id starts after all the tests that have the id.
- Use `+` between the names to wait for more than one id, for example `wait=compile1+compile2`.
- `slang-test` runs the tests that have an id before the other tests, so the line with `wait=` can be anywhere in the file. A line cannot have both `id=` and `wait=`, and the line with the id must not need a device that runs later. `slang-test` reports an error for these mistakes and for a name that no line has. A wrong name does not make the run hang.
- A line that does not run, for example because of `-api` or `DISABLE_TEST`, does not stop the lines that wait for it.

#### Predefined macros

`slang-test` passes one macro definition to the Slang compiler for each test, as `-Xslang -DTARGETS_<TARGET>`. The last column of the table above lists the macro of each target. `<TARGET>` is the name of the target in capital letters. A test defines the macro of its own target and no other macro. A shader uses the macro to pick the code for one target:

```
#if defined(TARGETS_METAL)
// Code for the Metal test only.
#endif
```

`vk` and `glsl` use the same API, but they have two macros, because the Slang compiler takes a different path for each. Every test of the three commands has the macro of its target, and so has every test of a target of an `EXECUTABLE` line (see [Host executable test](#host-executable-test)). The tests of other commands do not have the macro.

#### Other details

The test of a target reads the expected file of its line. For example, the tests of the line at index 1 read `foo.slang.1.expected.txt`. A test writes files that have the target in their name, for example `foo.slang.1.vk.actual.txt`. The tests of the targets of a line do not write the same file.

A `.hlsl` test file needs the option `-slang`, so the test commands add it to the line that they run. A `.slang` file does not need it. For a `.slang` file, the command adds `-slang` only if the line has another language option, such as `-hlsl`. The last language option wins.

### Host executable test

Use `EXECUTABLE` to test a program for the host. The test file has the function `main`. `slang-test` builds the file with `slangc -target exe`, runs the executable, and checks its exit code and its output:

```
//TEST:EXECUTABLE(filecheck=CHECK):
```

The Slang compiler has two paths to an executable. It emits C++ and compiles it with the C++ compiler of the host, or it emits object code with LLVM and links it. The line above builds and runs the program on both paths. It makes one test for each path, and the name of each test has the target in parentheses:

```
tests/cpu-program/my-test.slang (cpp)
tests/cpu-program/my-test.slang (llvm)
```

The option `targets=` chooses the paths. An `EXECUTABLE` line supports two of the names of [the option `targets=`](#the-option-targets):

| Name   | Arguments of `slangc` | Render API | Predefined macro |
| ------ | --------------------- | ---------- | ---------------- |
| `cpp`  | `-emit-cpu-via-cpp`   | `cpu`      | `TARGETS_CPP`    |
| `llvm` | `-emit-cpu-via-llvm`  | `llvm`     | `TARGETS_LLVM`   |

A program that only one path can build names that path, and a comment in the test file says why the other path cannot build it. For example, a program that has C++ text in a target intrinsic runs on the C++ path only:

```
// The intrinsic of `addOne` is C++ text, so only the C++ back end can build the program.
//TEST:EXECUTABLE(targets=cpp, filecheck=CHECK):
```

Follow these rules:

- A line without `targets=` means `targets=cpp+llvm`. Do not write `targets=cpp+llvm` or `targets=all` on a line, because the line means the same without it.
- `all` is `cpp+llvm`. A name of another target, such as `vk`, is an error.
- The tests of both targets check the same output: they read the same `CHECK` lines, or the same `.expected` file of the line.
- The output of a test starts with the line `result code = <exit code>`. A `.expected` file has that line, so it checks the exit code. A line with `filecheck=` checks the exit code only if one of its patterns matches that line. Write `// CHECK: result code = 0` in the test file of a program that must end with 0.
- The `llvm` test needs the `slang-llvm` library. On a machine that does not have the library, and in a run whose `-api` or `-synthesizedTestApi` option does not have `llvm`, `slang-test` runs the `cpp` test only. It does not report the `llvm` test as failed or as ignored. These two options take the name of the render API, so `-api cpu` runs the `cpp` test only, and `-api llvm` runs the `llvm` test only.
- `slang-test` also takes FileCheck from the `slang-llvm` library. On a machine that does not have the library, the `cpp` test of a line with `filecheck=` builds and runs the program, but it checks neither the exit code nor the output, and `slang-test` reports the test as ignored. The `cpp` test of a line that compares the output with a `.expected` file is checked on such a machine. A run that leaves `llvm` out with `-api` or `-synthesizedTestApi` has the library, so it checks the `cpp` test of both kinds of line.
- Do not write `-emit-cpu-via-cpp` or `-emit-cpu-via-llvm` in the arguments of the line. Such a line has the old format: it runs as one test, and `slang-test` prints a warning (see [Old format](#old-format-a-render-api-argument)).
- `slang-test` passes the macro of the target to `slangc`, as `-DTARGETS_CPP` or `-DTARGETS_LLVM`.

### Unused `.expected` files

A test line with the `filecheck=PREFIX` or `diag=PREFIX` option checks its output with FileCheck or with the diagnostic annotations. It never reads a `.expected` file. If such a file exists for the test line, `slang-test` reports an error and the test fails. Remove the file, or remove the option from the test line.

The `.expected` file of test line N is `foo.slang.N.expected`. For line 0 it is `foo.slang.expected`. The error is not reported for line 0 when another test line of the same file uses `foo.slang.expected` as its shared file.

### Exit code of tests

A `SIMPLE`, `INTERPRET` or `REFLECTION` test with the `filecheck=PREFIX` or `diag=PREFIX` option checks the exit code of the tool, in addition to the FileCheck lines or the diagnostic annotations. The test fails if the exit code is not the expected one. The expected exit code is 0 by default. A test that compares the output with an `.expected` file does not need this check, because the file contains the line `result code = N`.

A test that must fail sets the expected exit code with the `exit-code=N` option. N must be `0`, `1` or `2`. The test fails for another value. A test must never expect `3`, because it reports an internal compiler error, which is a bug in the compiler:

```
//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -target spirv -entry main -stage compute
```

The exit codes of `slangc` are in the output of `slangc -help`. The values that a test can expect are:

- `0`: success.
- `1`: the command line is not valid, for example an unknown or malformed option, or the tool failed to run.
- `2`: the compilation failed because of errors in the input, for example an error diagnostic.

A test with an expected failure should also have a `CHECK` line for the diagnostic that it wants to see, for example `// CHECK: error[E30015]`. Without it, the test can pass for an unrelated error. A `CHECK-NOT` line alone cannot detect a failed compilation, because the error output does not contain the text that it rejects. Use the diagnostic code, such as `E36107`, and not only the word `error`. The word `error` is also part of the header `standard error` in the FileCheck input.

The exception is a test with the `diag=PREFIX` option (see [diagnostics](../../docs/diagnostics.md)): its expected exit code is `2` by default, because a diagnostic test usually checks an error. A diagnostic test that has only warnings must say `exit-code=0`:

```
//TEST:SIMPLE(diag=CHECK,exit-code=0):-target spirv
```

A test line cannot have both `diag=PREFIX` and `filecheck=PREFIX`. `slang-test` reports an error and the test fails, because only the `diag=` check runs and the `CHECK` lines of `filecheck=` are never run. The `diag=` check looks at the diagnostics in the standard error, and the `filecheck=` check looks at the whole output. A test that needs both checks uses one test line for each of them. For example, a `-E` test uses `TEST:SIMPLE(diag=diag):-E` for the diagnostics and `TEST:SIMPLE(filecheck=CHECK):-E` for the preprocessed text in the standard output.

### Validating emitted code with the downstream compiler

A `SIMPLE` test with a text target, such as `-target metal`, checks only the text that `slangc` writes. It passes even if the downstream compiler rejects that text. To check the text, add `-validate-with-downstream-compiler` to the `slangc` options of the test:

```
//TEST:SIMPLE(filecheck=CHECK): -target metal -entry main -stage compute -validate-with-downstream-compiler
```

With this option, `slangc` runs the downstream compiler or validator for the target on the emitted code, and returns an exit code other than 0 when there is a problem. The tools are:

| Target                           | Downstream tool                                                   |
| -------------------------------- | ----------------------------------------------------------------- |
| `spirv`, `spirv-asm`             | SPIR-V validator (also runs without `SLANG_RUN_SPIRV_VALIDATION`) |
| `metal`                          | Metal compiler                                                    |
| `hlsl`                           | DXC for shader model 6.0 or higher, FXC below that                |
| `glsl`                           | glslang                                                           |
| `wgsl`                           | Tint                                                              |
| `cuda`                           | NVRTC                                                             |
| `cpp`                            | C++ compiler                                                      |
| `llvm-host-ir`, `llvm-shader-ir` | LLVM verifier in `slang-llvm`                                     |

Not every machine has every tool. For example, there is no Metal compiler on Linux. `slang-test` checks which tools the machine has when it starts. For a `SIMPLE` test, `slang-test` removes `-validate-with-downstream-compiler` from the `slangc` command line when the tool for the `-target` of the test is not available. At startup, `slang-test` prints a warning for each target whose validation is removed in this way, for example:

```
warning: Metal compiler not found; -validate-with-downstream-compiler is removed from SIMPLE tests with -target metal
```

Only `SIMPLE` tests do this. A test of another type that passes the option to `slangc` gets the error from `slangc` when the tool is not available. Use the option only in tests that must produce valid output. A test that expects a failed compile does not use the option; it uses `exit-code=N` instead.

`slang-test` adds `-validate-with-downstream-compiler` to some tests for you. It does this for a `SIMPLE`, `SIMPLE_EX`, `COMMAND_LINE_SIMPLE` or `COMPILE` test that has all of these properties:

1. The target of the test is in the list of the targets that get the option by default. At this time, the list has `spirv`, `spirv-asm`, `cuda`, `metal`, `glsl`, `wgsl`, `hlsl`, `llvm-host-ir` and `llvm-shader-ir`. For `hlsl`, DXC validates a test with shader model 6.0 or higher, and FXC validates a test with a lower shader model (the default is 5.1). We add the other targets one at a time, because many tests emit code that the downstream compiler rejects.
2. The test does not have the option `no-downstream-validation`.

A test that expects a failed compile also gets the option. The compile fails before the validation, so the option has no effect on it.

A `COMPARE_COMPUTE` test that runs on Vulkan also gets the option, as `-Xslang -validate-with-downstream-compiler` on the `render-test` command line, so that the SPIR-V validator checks the shader before the test runs it. The tests of the other render APIs do not need it, because a downstream compiler compiles their shaders to run them.

A test that emits code that the downstream compiler rejects on purpose, or that has a known problem with the emitted code, sets `no-downstream-validation`. For a SPIR-V target, `slang-test` then also adds `-skip-spirv-validation`, so the test does not pass this option itself. `slangc` reports an error if the command line has `-validate-with-downstream-compiler` and `-skip-spirv-validation` together. Fix the emitted code when you can, and then remove the option from the test. A comment line above the test explains the reason, but it moves the line numbers of the file, so do not add one to a test that depends on them:

```
// The emitted code does not compile with NVRTC yet (issue #NNNN).
//TEST:SIMPLE(filecheck=CHECK,no-downstream-validation): -target cuda -entry computeMain -stage compute
```

## Language server tests

A `LANG_SERVER` test opens the test file in `slangd` and runs the `//` directives in the file from top to bottom. Every `LANG_SERVER` test shares one `slangd` process. `initialize` replaces the workspace, but formatting, inlay-hint, commit-character and trace options carry over, so a test that changes one of them sets it back to its default before it ends.

Request directives print a `--------` separator followed by the result:

- `//COMPLETE:<line>,<col>`, `//SIGNATURE:<line>,<col>`, `//HOVER:<line>,<col>` (1-based) print the completion items, signature help or hover, or `null`.
- `//INLAY` prints every inlay hint in the document as `<line>,<col> <label>`.
- `//ON_TYPE_FORMAT:<line>,<col>` prints whether on-type formatting is `enabled` or `disabled`.
- `//DIAGNOSTICS` prints the diagnostics published for the document.

Configuration directives:

- `//CONFIG:<key>=<json>` sends `workspace/didChangeConfiguration` with one flat key, for example `//CONFIG:slang.inlayHints.deducedTypes=true` or `=null`, and prints `config: <key>=<json>`.
- `//CONFIG_REPULL` sends `workspace/didChangeConfiguration` with `settings: null`, which makes `slangd` request its settings again, and answers that request from the `//CONFIG_REPLY:` lines.
- `//CONFIG_REPLY:<section>=<json>` declares the value the test client returns for one section when `slangd` sends `workspace/configuration`. These lines are collected before the test runs, so their position does not matter. Every other section is answered with JSON null, which is what LSP requires from a client that cannot provide a setting.

Options in the `LANG_SERVER(...)` list choose the `initialize` handshake. `config-pull` sends `initialized` after `initialize` and answers the configuration request that follows. It is required by `//CONFIG_REPLY:` and `//CONFIG_REPULL`.

## Compiler Optimization in Tests

`slang-test` adds `-O0` when it builds a Slang compiler command line and the
test directive does not already specify an optimization option. This keeps
ordinary test runs fast and avoids expected-output churn from optimizer changes.

Pass `-OX`, where X is between 0 and 3, to `slang-test` to change that default for
a selected test run. For example, this compiles tests that do not specify their own
level with `-O2`:

```text
slang-test tests/render*/smo* -O2
```

Compiler-backed tests, such as `SIMPLE`, `CROSS_COMPILE`, and diagnostic tests,
can opt in to optimized output with a normal slangc option:

```text
//TEST:SIMPLE: -target spirv -O3
```

Render-test-backed tests, such as `COMPARE_COMPUTE_EX`, must forward the
optimization option to slangc:

```text
//TEST:COMPARE_COMPUTE_EX:-vk -compute -shaderobj -Xslang -O3
```

Besides `-Xslang <option>`, the forwarding forms `-compile-arg <option>`,
`-xslang <option>`, and a `-Xslang... <options...> -X.` block are also
recognized. Prefer the `-Xslang <option>` form shown above for new tests.

Metal render tests are the one exception to the `-O0` default: they receive
`-Xslang -O1` instead, because the downstream `metal` toolchain that produces
the metallib is unstable at `-O0` on macOS CI. The generated MSL source is
identical at every level, so this only affects the downstream compilation.

The recognized optimization spellings are `-O`, `-O0`, `-Onone`, `-O1`,
`-Odefault`, `-O2`, `-Ohigh`, `-O3`, and `-Omaximal`. Prefer the lowest level
that preserves the test's expected output.

`slang-test` inserts its default at the front of the argument list for both
compiler-backed and render-test-backed commands, so directive arguments keep
their meaning — in particular, a directive that leaves a trailing option
without its required argument (intentionally in a diagnostic test, or by
mistake) cannot consume the inserted default.

## Unit Tests

In addition to the above test tools, there are also `slang-unit-test-tool` and `gfx-unit-test-tool`, which are invoked as in the following examples; but note that the unit tests do get run as part of `slang-test` as well.

The second argument of `SLANG_UNIT_TEST` names the render APIs that the test uses, for example `Vulkan | CUDA`. A test that uses no render API passes `NoRenderApi`. `slang-test` runs a test when at least one of its APIs is enabled, and it skips a `NoRenderApi` test when `-compile-test false` is set.

To ignore a unit test, use the `SLANG_IGNORE_TEST` macro:

```cpp
SLANG_UNIT_TEST(foo, NoRenderApi)
{
    if (condition)
    {
        SLANG_IGNORE_TEST
    }

    // ...
}
```

### slang-unit-test-tool

```bash
# Regular unit tests
slang-test slang-unit-test-tool/<test-name>
# e.g. run the `byteEncode` test.
slang-test slang-unit-test-tool/byteEncode
```

These tests are located in the [tools/slang-unit-test](https://github.com/shader-slang/slang/tree/master/tools/slang-unit-test) directory, and defined with macros like `SLANG_UNIT_TEST(byteEncode, NoRenderApi)`.

### gfx-unit-test-tool

```bash
# Graphics unit tests
slang-test gfx-unit-test-tool/<test-name>

# e.g. run the `precompiledTargetModule2Vulkan` test.
slang-test gfx-unit-test-tool/precompiledTargetModule2Vulkan
```

These tests are located in [tools/gfx-unit-test](https://github.com/shader-slang/slang/tree/master/tools/gfx-unit-test), and likewise defined using macros like `SLANG_UNIT_TEST(precompiledTargetModule2Vulkan, Vulkan)`.
