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

- [Class fields](class-interface-store.slang). Lowering must pair the initialized circle
  with its witness table and store the pair in the holder. After specialization, the
  method that computes the output must receive the payload loaded from that field.
- [Definite assignment](class-out-field.slang). Writing the only field of an `out`
  parameter must initialize it whether the field type is explicit or comes from generic
  substitution. Check the `HoldsClassReference` field path and the store in the lowered
  IR. Omitting the write must diagnose the same field in both cases.
- [Dispatch after a write](interface-dispatch-after-write.slang). A call must use the
  current value's data and method together. Follow the loads after an `out` call in
  lowered IR and the dispatch tag and payload after an aliased write in specialized IR.
  The CPU test also checks that a copy made before the write keeps its original value.
- [Interface specialization](interface-specialization.slang). Compile each shader path
  separately to check for unresolved interface operations. In both HLSL and host C++
  builds, follow the values returned by the nested optional, both sides of `Result`
  and the global initializer immediately after `specializeModule`. Run the CPU program
  to check the answers.

## Adding a case

Keep simple controls alongside the interaction you want to test. The specialization
test checks `Optional<ITransform>` and the interface field in `Box` separately. If only
`Optional<Box>` fails, those controls narrow the problem to the interaction.

Match only the IR operations and data dependencies that matter to the next stage.
For example, capture the result of `makeOptionalValue` and check that `return_val`
uses it. The constructor can still appear in the dump when the function always
returns `none`. Use a runtime check for differences observable only in the result.

To check the test itself, introduce a fault in an isolated compiler build. Change
the return operand to `none` at the end of specialization and restore it in a later
step. Verify that the IR check fails even when the CPU output matches the control.

An IR dump only shows the state at that checkpoint. For example, definite assignment
has already run by `LOWER-TO-IR`. To inspect what that analysis receives, use a
focused `slang-static-unit-test` that can access the analysis directly.
