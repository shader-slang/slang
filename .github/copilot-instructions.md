## Configure CMake and Build

Slang is already built in debug configuration, so you should be able to run targets
like `slangc`, `slang-test`, `slangi` etc. right away.

If you made some changes and need to rebuild Slang, follow these steps:

1. Configure cmake with `cmake --preset default`.
2. Run `cmake --workflow --preset debug` to build.

Detailed build instructions can be found in docs/building.md

## Formatting

DO THIS BEFORE COMMITTING YOUR CHANGES:
RUN `./extras/formatting.sh` to format your changes first!!
Your PR needs to be formatted according to our coding style.

The formatting script requires these tools:

- **clang-format** 17.x only (>= 17, < 18) (for C++ files)
- **gersemi** 0.21.x only (>= 0.21, < 0.22) (for CMake files)
- **prettier** 3+ (for YAML/JSON/Markdown files)
- **shfmt** 3+ (for shell scripts)

If you need to install these tools locally:

**Ubuntu/Debian:**

```bash
sudo apt-get install clang-format-17 npm
python3 -m pip install gersemi==0.21.0
sudo npm install -g prettier@3
wget https://github.com/mvdan/sh/releases/download/v3.10.0/shfmt_v3.10.0_linux_amd64 -O /tmp/shfmt
sudo install /tmp/shfmt /usr/local/bin/shfmt
```

Note: If pip install fails with externally-managed-environment error, use `--break-system-packages` flag or create a virtual environment.

**macOS (Homebrew):**

Homebrew's default `clang-format` and `gersemi` formulas track upstream latest, which is usually newer than the pinned versions above. Install the pinned versions explicitly:

```bash
brew install llvm@17 python3 prettier shfmt
export PATH="$(brew --prefix llvm@17)/bin:$PATH"
python3 -m pip install gersemi==0.21.0
```

Note: `llvm@17` is keg-only, so its `clang-format` binary is not symlinked onto your default `PATH` — prepend `$(brew --prefix llvm@17)/bin` as shown above (or add it to your shell profile) before running `./extras/formatting.sh`.

Note: If pip install fails with externally-managed-environment error, use `--break-system-packages` flag or create a virtual environment.

You can also use `./extras/formatting.sh --check-only` to verify formatting without modifying files.

## Labeling your PR

All PRs needs to be labeled as either "pr: non-breaking" or "pr: breaking change".
Add the "pr: breaking change" label to your PR if you are introducing public API changes that breaks ABI compabibility,
or you are introducing changes to the Slang language that will cause the compiler to error out on existing Slang code.
It is rare for a PR to be a breaking change.

## Code Craft and PR Descriptions

`CLAUDE.md` is the canonical guide. Read its Code craft section before you change code, and write
the PR description in the five-part format from its PR Workflow section.

## Debugging

If you encounter a bug related to a problematic instruction, it is often useful to trace the location where the instruction is created.
You can use the `extras/insttrace.py` script to do this. For example, during debugging you find that an instruction with `_debugUID=1234`
is wrong, you can run the following command to trace the callstack where the instruction is created:

```bash
# From workspace root:
python3 ./extras/insttrace.py 1234 ./build/Debug/bin/slangc tests/my-test.slang -target spirv
```

## Testing

Your PR should include a regression test for the bug you are fixing.
Normally, these tests present as a `.slang` file under `tests/` directory.
You will need to run your test with `slang-test tests/path/to/your-new-test.slang`.
You will need to build the `slang-test` target first.
Note that your execution environment does not have a GPU, so you can't run any tests that requires a GPU locally, for example,
you won't be able to run a shader test using D3D12, Vulkan, Metal or WGSL.

If the changes you are making is not specific to a particular GPU target, you can craft your test case to run on the CPU
by writing the following as the first line of your test shader:

```
//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=CHECK):-output-using-type
```

Choose the target of a `COMPARE_COMPUTE` line with the `targets=` option (for example `targets=cpu`, `targets=vk`, `targets=cuda`, `targets=all`). Do not use the arguments `-cpu`, `-vk`, `-cuda`, `-metal`, `-wgpu`, `-llvm` or `-emit-spirv-via-glsl`; `slang-test` gives a warning for them.

See `tests/language-feature/lambda/lambda-0.slang` for a full example.

Or you can craft your test to run with `slangi` (byte-code interpreter), such as:

```
//TEST:INTERPRET(filecheck=CHECK):
void main()
{
    //CHECK: hello!
    printf("hello!");
}
```

If you are working on a GPU specific feature, don't try to run the test locally, just leave your PR to the CI for verification.
