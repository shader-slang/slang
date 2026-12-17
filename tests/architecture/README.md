# Architectural contract tests

Functional and architectural tests both run in the existing
[`slang-test` suite](../../tools/slang-test/README.md). Choose where to put a test
based on what it protects.

- **Functional tests** check the behavior of a language feature. Keep them with the
  feature's other tests. For example, an optional test might check that `if (let ...)`
  enters the branch for a present value and skips it for `none`.
- **Architectural tests** check a guarantee that one compiler stage makes to another.
  Add them here and name the stages and the guarantee. For example, when a function
  returns an `Optional<Box>` containing an interface field, specialization must preserve
  both possible implementations and their data so code generation can emit the correct call.

Either kind of test can check diagnostics, inspect IR or run a program.

## Running the tests

Run them from the repository root with a build that has FileCheck and a host C++ compiler.

```sh
build/Release/bin/slang-test -api cpu tests/architecture/
```

Check the number of ignored tests. The runner can skip FileCheck tests when FileCheck is
unavailable and executable tests when it cannot find a host compiler.

## What each test protects

- [Class fields](class-interface-store.slang). Lowering must store the interface value in
  the class field. Specialization must preserve the use of that field to compute the output.
- [Definite assignment](class-out-field.slang). Writing the only field of an `out`
  parameter must initialize it whether the field type is explicit or comes from generic
  substitution. Omitting the write must diagnose the same field in both cases.
- [Dispatch after a write](interface-dispatch-after-write.slang). A call must use the
  current value's data and method together. A copy made before the write keeps its original
  value. The CPU test uses opposite signs to reveal a stale method even when the data is fresh.
- [Interface specialization](interface-specialization.slang). Both possible implementations
  are known. Check that specialization resolves dispatch before HLSL emission, then check
  the actual results on the CPU. The shader cases compile separately so that a failure in
  one path leaves the others observable.

## Adding a case

Keep simple controls alongside the interaction you want to test. The specialization
test checks `Optional<ITransform>` and the interface field in `Box` separately. If only
`Optional<Box>` fails, those controls narrow the problem to the interaction.

Match only the IR operations and data dependencies that matter to the next stage.
Use a runtime check when several lowerings are valid and the difference is observable
only in the result.
