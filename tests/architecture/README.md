# Architectural contract tests

Choose where to put a test based on what it protects.

- **Functional tests** check the behavior of a language feature. Keep them with the
  feature's other tests. For example, an optional test might check that `if (let ...)`
  enters the branch for a present value and skips it for `none`.
- **Architectural tests** check a guarantee that one compiler stage makes to another.
  Name the stages and the guarantee. For example, when a function
  returns an `Optional<Box>` containing an interface field, specialization must preserve
  both possible implementations and their data so code generation can emit the correct call.

Use the existing [`slang-test` suite](../../tools/slang-test/README.md) for contracts
visible in diagnostics, IR dumps or program output. Put those cases here. When
another stage can hide a wrong decision, add a focused test in
[`slang-static-unit-test`](../../tools/slang-static-unit-test/) that queries the
checked AST or runs an IR pass directly.

## Checking the same contract in both suites

Suppose `Counter` is a class and `Box<T>` has a field `T item`. A `Box<Counter>`
holds a required class reference, just like a struct that declares `Counter item`
directly. Reading the field declaration without substituting `T` makes every box
look dependent. Lowering walks the fields again and can still mark `item` correctly.

The [static test](../../tools/slang-static-unit-test/unit-test-check-decl.cpp)
calls `getHeldClassReferenceKind` on checked parameter types. The
[global variable cases](class-reference-global.slang) check how semantic checking
uses the result when a global has no initializer.

| Type                          | Expected class-reference kind | Uninitialized global |
| ----------------------------- | ----------------------------- | -------------------- |
| Struct with a `Counter` field | `Required`                    | E30045               |
| `Box<Counter>`                | `Required`                    | E30045               |
| `Box<Optional<Counter>>`      | `Optional`                    | E30044               |
| `Box<int>`                    | `None`                        | Compiles             |

The [`out` parameter cases](class-out-field.slang) check the
`HoldsClassReference(%item)` annotation and the store in lowered IR. Omitting
the write must diagnose `box.item` with E41042 for both required-reference cases.

### Changing the order of declarations

Lowering shares a `HeldClassReferenceKindCache` across a module. Seeing `Box<int>`
first must leave `Box<Counter>` classified as `Required`. In the opposite order,
`Box<int>` must still classify as `None`. The static test queries both types with
one shared cache, then reverses the order with a fresh cache.

The [declaration order cases](class-reference-order.slang) put both types in
one compilation so their lookups share a cache. Each pair changes only the
order of the parameters, local variables or functions.

- An unassigned `out` field must trigger E41042, even when the integer box appears
  in an earlier function.
- Reading an unassigned local field must trigger E41046.
- When both outputs are assigned, the lowered IR must mark the class box with
  `HoldsClassReference(%item)` and store the supplied reference in its field.

### Changing the order of fields

Order can also matter within a single walk of a type. Consider two fields of
the same struct.

```slang
struct Mixed
{
    Optional<Counter> previous;
    Counter current;
}
```

Checking `previous` visits `Counter` and finds a required reference. The optional
wrapper makes that field optional. When the classifier reaches `current`, it
must reuse the answer for `Counter`. Treating an already visited type as empty
would make the whole struct look optional.

The static test `requiredClassReferenceSurvivesOptionalSibling` checks that
both field orders give `Required` in a generic pair. The
[sibling field cases](class-reference-siblings.slang) check the consequences
for a concrete struct in both orders. An uninitialized global must produce
E30045. Even with `-zero-initialize`, reading `pair.current.value` before
assigning `pair.current` must produce E41046.

### Tracking two paths that share a field key

Suppose `Pair` contains two `Box<Counter>` fields named `left` and `right`.
Both uses of `item` refer to the same field declaration in `Box<T>`. Lowering
therefore uses the same IR key for the last step of both paths. Definite
assignment needs the entire path to decide which box a write initializes.

The [source cases](class-reference-paths.slang) check both sides of that contract.

- After only `pair.left.item` is assigned, returning an `out Pair` must report
  E41042 for `pair.right.item`. Reading that field on a local must report E41046.
- Assigning the whole left box makes `pair.left.item` safe to read even while
  the right box remains unassigned.
- When both fields are assigned, the IR must carry both
  `HoldsClassReference(%left, %item)` and `HoldsClassReference(%right, %item)`.
  The test follows each input to its own store.

The [static IR test](../../tools/slang-static-unit-test/unit-test-ir-class-reference-path.cpp)
supplies those two paths directly to `checkClassReferenceInitialization`.
It expects E41042 with only the left store and success after adding the right
store. This isolates the analysis even if the front end diagnoses the same
missing assignment earlier.

### Deferring initialization checks until specialization

The [deferred initialization cases](class-reference-deferred.slang) return an
uninitialized local of type `Pair<A, B>`. Each field has its own type parameter.
The return can produce one class-reference error, but lowering must preserve a
`DeferredClassReferenceCheck` for **each** field. Only specialization can tell
which fields hold references.

| Specialized local        | Expected result at the return |
| ------------------------ | ----------------------------- |
| `Pair<int, Counter>`     | E41046 for `pair.second`      |
| `Pair<Counter, int>`     | E41046 for `pair.first`       |
| `Pair<Counter, Counter>` | One E41046 for `pair.first`   |
| `Pair<int, int>`         | Compiles                      |

The IR check looks for both field keys before the generic return. Keeping only
the first check would miss the error in the first row. A separate case requires
E41042 for `pair.second` when a function returns without assigning its
`out Pair<int, Counter>` parameter.

### Resolving a shared field key after specialization

The [specialized field cases](class-reference-specialized-field.slang) put
each type argument inside a box.

```slang
struct Box<T> { T item; }
struct Pair<A, B> { Box<A> first; Box<B> second; }
```

In `Pair<int, Counter>`, both paths end in the same key for `Box<T>.item`.
The type of `first.item` is `int` and the type of `second.item` is `Counter`.
Resolving a deferred check therefore requires the specialized box type as
well as the key. Both paths can survive lowering even when the analysis
mistakenly reuses the first type for the second field.

The source checks follow both paths in IR and require E41046 for an
uninitialized `pair.second.item` with either `Counter` or `Optional<Counter>`.
Two separate `out` boxes check both argument orders. Only the class box
should produce E41042.

The [static IR test](../../tools/slang-static-unit-test/unit-test-ir-class-reference-path.cpp)
`deferredClassReferenceUsesSpecializedFieldType` builds the two specialized
boxes with a shared key. It checks that definite assignment emits two deferred
checks and that `checkSpecializedClassReferenceInitialization` consumes both
and reports one E41042.

## Running the tests

Run the source tests from the repository root with FileCheck and a host C++ compiler.

```sh
build/Release/bin/slang-test -api cpu tests/architecture/
```

To run one group, pass its file prefix. For example, use
`tests/architecture/class-reference-deferred` for the generic pair or
`tests/architecture/class-reference-specialized-field` for the boxed pair.

Check the number of ignored tests. The runner can skip FileCheck tests when FileCheck is
unavailable and executable tests when it cannot find a host compiler.

Run the AST and IR tests in a [static build](../../docs/design/static-linked-unit-testing.md).
The following example keeps it in a separate build directory and assumes that
tests and Slang RHI are enabled.

```sh
cmake --preset default -B build-static -DSLANG_LIB_TYPE=STATIC
cmake --build build-static --config Release --target slang-static-unit-test
build-static/Release/bin/slang-static-unit-test classReferenceKindUsesSubstitutedFieldTypes
build-static/Release/bin/slang-static-unit-test requiredClassReferenceSurvivesOptionalSibling
build-static/Release/bin/slang-static-unit-test classReferenceAssignmentUsesFullPath
build-static/Release/bin/slang-static-unit-test deferredClassReferenceUsesSpecializedFieldType
```

## Other contracts

- [Class fields](class-interface-store.slang). Lowering must pair the initialized circle
  with its witness table and store the pair in the holder. After specialization, the
  call to `Circle.area` must receive the payload loaded from that field and supply the output.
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
has already run by `LOWER-TO-IR`. The dump shows which annotations survived. The
classifier tests check the AST decision and the direct IR test checks how the
analysis uses the annotations.
