# Conformance sets for h-slang shaders

This is a proposed implementation plan. A host program can keep a `ConformanceSet` alongside
the data it describes. When it passes that value to a shader, HGVM takes a snapshot of the
registered conformances and includes them in the Slang program it links for that call.
The shader receives the ordinary data. The set itself consumes no GPU storage.

The key implementation change is to **select the pipeline from the host arguments before
resolving shader bindings**. Today a compute dispatcher or graphics pipeline holds one linked
program. It will need a cache of linked programs and their binding layouts, indexed by the
contents of the sets. Slang already provides the API to link the selected witnesses.

## What the user writes

Consider a renderer that loads diffuse materials first and adds mirrors later. Both calls
below use the same shader. Only the second call needs both implementations of `IBSDF`.

```slang
interface IBSDF
{
    uint shade();
}

struct Diffuse : IBSDF
{
    uint shade() { return 10; }
}

struct Mirror : IBSDF
{
    uint shade() { return 20; }
}

struct Scene
{
    ConformanceSet materials;
    uint materialID;
}

[shader("compute")]
[numthreads(1, 1, 1)]
void shade(uniform Scene scene, RWStructuredBuffer<uint> output, uniform uint slot)
{
    let material = createDynamicObject<IBSDF>(scene.materialID);
    output[slot] = material.shade();
}

[host]
void main()
{
    let materials = ConformanceSet::create();
    materials.add<Diffuse, IBSDF>();
    let output = RWStructuredBuffer<uint>::alloc(2);

    Scene scene;
    scene.materials = materials;
    scene.materialID = materials.getId<Diffuse, IBSDF>();
    dispatch(shade, uint3(1, 1, 1))(scene, output, 0u);

    materials.add<Mirror, IBSDF>();
    scene.materialID = materials.getId<Mirror, IBSDF>();
    dispatch(shade, uint3(1, 1, 1))(scene, output, 1u);

    print(readBack(output, 0));  // 10
    print(readBack(output, 1));  // 20
}
```

The shader never reads `scene.materials`. Passing the whole scene selects the implementations.
Passing only `scene.materialID` would pass an integer with no linkage information. A shader
can also declare a standalone `uniform ConformanceSet materials` parameter and receive the
set in its usual argument position. No change to `dispatch(fn, groups)(args...)` is needed.

### Proposed contract

* `ConformanceSet::create()` returns a fresh, empty managed handle. Copies alias the same set,
  including copies in host structs, classes, arrays, function results and closures. Use a fresh
  set for an independent selection. A zero-initialized handle is uninitialized. Diagnose it
  on mutation, ID lookup or use as a shader argument.
* `void add<T, I>()` registers the checked conformance of `T` to `I`. Duplicates are harmless.
  A type can implement several interfaces, and a set can contain unrelated interfaces.
  All registrations of the same pair in a program must agree on the implementation. If two
  modules supply different extensions for that pair, diagnose the conflict at both sites.
  The comma spelling works with existing generic application syntax. The colon spelling
  would require extending the grammar and tools for a single operation.
* Registration is host-only and needs no device. `uint getId<T, I>()` requires membership
  and resolves the device session's dispatch ID on demand. This is the first operation
  that can require a device if no shader has run yet. Keep the query separate so constructing
  a scene never forces embedded modules to load. A renderer can store the resulting integers
  in a material buffer. Stateful implementations still require a compatible payload in
  `createDynamicObject<I>(id, payload)`.
* Each call takes the union of all sets in the arguments it actually receives. There is one
  union per linked program, shared across its stages. A later mutation affects subsequent
  calls, including calls through aliases. It cannot change previously recorded GPU work.
  Sets merely in scope, registrations in untaken branches, and sets passed to other shaders
  contribute nothing.
* Empty sets add no components. Unmentioned interfaces keep ordinary Slang linkage behavior.
  The selection has the semantics of explicit `ITypeConformance` components. Statically
  required or exported witnesses may still be present. A missing required conformance can
  still produce the compiler's normal diagnostic. This feature supplies linkage inputs and
  makes no guarantee that arbitrary device IDs are valid.
* Scope the set and IDs to one HGVM program instance for the initial implementation.
  Reject a set from another instance, even in the same VM. The same pair has the same ID
  across sets and variants in that instance. IDs can overlap between interfaces and change
  on reload. A raw `uint` carries no ownership information, so callers must refresh stored IDs
  when reloading. The host program's own interface dispatch remains fixed when compiling HGBC.

## Where the implementation belongs

There are two compilations. Slang first compiles the host entry point into host graph bytecode
(HGBC) and embeds Slang modules in it. Later HGVM loads those modules into a device Slang session,
specializes shader entry points, composes the program and links it. Only the second compilation
knows which sets the running host program passed. Compiling every `add` into a global list of
host conformances would lose control flow and mix unrelated shaders.

The second call illustrates how the two compilations fit together.

```text
checked registrations                  Diffuse → IBSDF, Mirror → IBSDF
    ↓ emit symbolic pair descriptors into HGBC
host set referenced by scene           {Diffuse → IBSDF, Mirror → IBSDF}
    ↓ collect from host arguments before resolving shader layouts
immutable selection for shade          two device-session conformance components
    ↓ select or link the pipeline variant
bind ordinary arguments                materialID, output, slot
```

### 1. Check the built-in operations

Declare `ConformanceSet` in [hlsl.meta.slang](../../source/slang/hlsl.meta.slang) next to
`RaytracingPipeline`. Use a fieldless struct with
`__target_intrinsic(hgbc, "OpConformanceSetType")`. Restrict the factory, `add` and `getId` to
HGBC with `[require(hgbc)]`. The type itself must be legal in a shader signature. The factory
can use `hgbc_asm`. Mark the two generic methods as compiler intrinsics so the checker knows
which calls carry a conformance, even if users define methods with the same names.

In [slang-check-expr.cpp](../../source/slang/semantic-checking/slang-check-expr.cpp), after
`ResolveInvoke` in `CheckInvokeExprWithCheckedOperands`, check the resolved substitutions of
these intrinsics. An ordinary declaration with `where T : I` cannot express this today.
`isValidGenericConstraintType` in [slang-check-conformance.cpp](../../source/slang/semantic-checking/slang-check-conformance.cpp)
expects a known interface or conjunction, while the method's own `I` is a type parameter.

Use `isInterfaceType` and `tryGetSubtypeWitness` on the canonical types. Require a single
interface supporting dynamic dispatch and a witness for which `isWitnessUncheckedOptional`
is false. For example, a helper with `B : IBSDF` can call `set.add<B, IBSDF>()`. Let normal
specialization supply the final concrete `B`. An optional constraint needs the usual
`if (B is IBSDF)` check. Reject an unproven pair, an interface used as the implementation,
`__Dynamic`, and specialization-only interfaces. Report the types and failed requirement
at the call. Leave target-dependent legality checks to device compilation.

Check the final implementation again after generic substitution and before emitting a
descriptor. A generic constraint establishes a subtype relationship, which can also hold
between two interfaces. It does not guarantee a concrete device implementation. Require
each user declaration in the specialized pair to be resolvable after module reload.
For example, a block-local struct can conform in source, but the export walk in
`Module::_processFindDeclsExportSymbolsRec` stops at `ScopeDecl`. Diagnose that limitation
at the registration with the specialization context and suggest moving the declaration to
module scope.

### 2. Preserve the identity of the types and the checked conformance

In [slang-lower-to-ir.cpp](../../source/slang/lower-to-ir/slang-lower-to-ir.cpp), lower the
two calls through the intrinsic path in `emitCallToDeclRef`. Use the checked type arguments
and subtype witness to identify the pair and the declarations providing its conformance.
Keep that information as compiler metadata. The device session will create its own witness.
Passing a live host witness as a shader argument would root a host implementation and
expose it to host interface lowering.

Consider two helper modules that import the same `Material` and `IBSDF`. Each declares
its own `extension Material : IBSDF` and registers the pair in its own import scope.
The two type names match exactly, yet the implementations can differ.
`SharedSemanticsContext::getCandidateExtensionsForTypeDecl` in
[slang-check-decl.cpp](../../source/slang/semantic-checking/slang-check-decl.cpp) considers
the module's imports during source checking and all loaded modules during reflection.
Loading both modules can therefore change which implementation is visible to the device.

* Preserve the defining module and declaration identity supplied by the checked witness,
  including the actual witness substituted into a constrained helper. For inherited
  conformances, preserve the contributing declarations through normal witness lowering.
  Check agreement before interning by pair. Report conflicting providers even if the
  two registrations would execute on different branches. The device session assigns a
  single public ID to the pair across those branches.
* Follow `lowerDispatchCallee` and `emitReflectionNameOf` for types that depend on generic
  substitutions. `addLinkageDecoration` already records the declaration's mangled name in
  `IRRuntimeTypeIdentityDecoration`. Share the aggregate producer of declaring-module and
  reflection metadata with `visitInterfaceDecl`, which currently takes a separate path.
  Audit borrowed interfaces against `reproduceInterfaceDecorationsReadBeforePrelink` if
  the metadata is read early.
* Ordinary reflection spellings omit module names. For example, two modules can each declare
  `Material`. Even the name of the module defining `Wrapper` cannot disambiguate the two
  possible meanings of `Wrapper<Material>`. Preserve module and exact declaration identity
  for **each** nominal type, including nested arguments. Keep the module that supplies an
  extension conformance in the embedded dependency closure.
* Encode that identity in a compiler-generated, qualified type expression accepted by
  `ProgramLayout::findTypeByName`. Factor the parsing and checked generic application used by
  `__lambda_type` in [slang-parser.cpp](../../source/slang/parser/slang-parser.cpp),
  `LambdaTypeExpr` and `visitLambdaTypeExpr`. For ordinary nominal types, look up the exact
  declaration with [Module::findExportedDeclByMangledName](../../source/slang/slang-module.cpp)
  and apply each enclosing generic argument group with `checkGenericAppWithCheckedArgs`.
  Accept this form only in compiler-controlled reflection lookup. Test that source code
  cannot use it to access nonpublic declarations. Preserve existing lambda spellings.
  Built-in types use their existing intrinsic reflection forms because their modules are
  implicit. This lets HGVM use the public reflection API without a second type parser.
* Use the existing specialization and constant folding paths in
  [slang-ir-specialize.cpp](../../source/slang/ir-passes/slang-ir-specialize.cpp) and
  [slang-ir-sccp.cpp](../../source/slang/ir-passes/slang-ir-sccp.cpp). Capture type metadata
  while source types still exist and fold dependent operands as they become concrete.
  Form the qualified reference before `finalizeSpecialization` flattens structured identity
  operands in `resolveRuntimeTypeIdentity`. Use `getRuntimeTypeMangledName` for interning only.
  Verify ordering in [slang-emit.cpp](../../source/slang/slang-emit.cpp) before host existential
  and empty-type lowering. Diagnose an unresolved pair at the registration. Neither type needs
  an ordinary HGBC payload layout.
* Define the intrinsic IR operations in [slang-ir-insts.lua](../../source/slang/ir/slang-ir-insts.lua)
  and assign stable names in `slang-ir-insts-stable-names.lua`. Treat registration as a
  side effect and ID lookup as an ordered read of mutable state that can fail. Optimizations
  must preserve the order of mutation, lookup and dispatch, including inside loops.

Keep the existing `ShaderParameterMapping` and argument paths through `visitDispatchKernelExpr`,
`visitMakeGraphicsPipelineExpr`, `visitRayPipelineCallExpr` and `legalizeDispatchKernel`.
The host handle must survive even when the shader never reads the corresponding field.
On the device, ensure the empty marker follows ordinary empty-parameter rules. In particular,
`legalizeTypeImpl` in [slang-legalize-types.cpp](../../source/slang/ir-passes/slang-legalize-types.cpp)
currently treats any target-intrinsic decoration as opaque. Verify target selection removes
the HGBC representation on device paths. If necessary discard that inapplicable decoration
at target selection. Prove that a marker contributes zero uniform bytes, resources and padding
and leaves later parameter indices intact.

### 3. Encode and validate HGBC

Define the following records in [slang-hgbc-opcodes.lua](../../source/slang/slang-hgbc-opcodes.lua),
the source for the generated format tables. Names below are proposed.

| Section | Record | Meaning |
| --- | --- | --- |
| TYPE | `OpConformanceSetType` | Opaque, managed handle with no accessible fields. |
| EMBD | `OpSlangTypeConformance` | Qualified type expressions, checked provider identity and references to required embedded modules. |
| FUNC | `OpMakeConformanceSet` | Allocate a fresh set and return its handle. |
| FUNC | `OpConformanceSetAdd` | Insert the referenced pair into the receiver at this point in control flow. |
| FUNC | `OpConformanceSetGetId` | Read a registered pair's device dispatch ID into a `uint` result. |

In [slang-emit-hgbc.cpp](../../source/slang/emission/slang-emit-hgbc.cpp), reuse
`tryGetHGBCOpaqueTypeOpcode` and `lowerStructType`. Intern one descriptor per canonical pair.
Use `collectSerializedModules` and `ensureSerializedModuleEmitted` to reference the same embedded
modules as shader specialization. Cover a type used only in `add`, including a module that the
kernel never imports. Emitting a descriptor must never register the pair. No new operands are
needed on existing dispatch, draw or ray instructions.

Use the generated operand tables in the container reader and disassembler. Extend
[slang-hgbc-validation.cpp](../../source/slang-hgvm/slang-hgbc-validation.cpp) to check record
kinds, references to embedded modules and nonempty strings, pair operands, receiver and result
types, and managed-value rules. Reject fabricated handles, raw byte casts and set-bearing
device-buffer elements. Disallow compiler-owned descriptors in user inline assembly. Validate
structure at load time and semantic conformance when resolving the pair. Keep existing bytecode
without these operations on its current path.

### 4. Execute registration and resolve device IDs

In [slang-hgvm-types.h](../../source/slang-hgvm/slang-hgvm-types.h) and
[slang-hgvm-interpreter.cpp](../../source/slang-hgvm/slang-hgvm-interpreter.cpp) introduce
`HeapObjectKind::ConformanceSet` and a managed object holding its owner identity and unique
pair references. Use `ManagedHeap`, `registerHostType` and the existing retain/release recipes.
Use a stable program identity and owned descriptor storage so a retained set cannot dangle
after program teardown. Keep the component cache on `ProgramInstance` to avoid retaining the
device session through arbitrary user objects.

Add the type layout, staged records and builders in `slang-hgvm-staged-records.h` and
`slang-hgvm-staged-record-builder.{h,cpp}`, plus staging and execution cases in the interpreter.
Stage pair references once. Allocation and insertion only touch host memory. Copies retain the
handle. Update `Program::getSlangTypeName` in `slang-hgvm-runtime.cpp` for reflection, including
ray argument checks. Teach debug values and heap events to identify the set and its size.

Share one resolver between `getId` and pipeline creation. For each previously unseen pair
in the current program instance, perform the following work once.

1. Use `getDispatchTypeLookupComponent` and the embedded modules loaded by `loadSlangModule`.
   Resolve both qualified expressions with `findTypeByName` on the composed lookup layout
   in the same device `ISession` as the shader. Diagnose missing or ambiguous identities.
   Never pick the first module with a matching short name.
2. Validate the reflected kinds and `ProgramLayout::isSubType(T, I)` before requesting an ID.
   A sequential-ID query alone can allocate a number for an invalid pair. Have Slang verify
   that the device witness agrees with the checked provider before caching the component.
   `getTypeConformanceWitnessMangledName(T, I)` identifies only the pair. Use it as the
   resolved cache key once agreement is established.
3. Reserve the public ID using `ISession::getTypeConformanceWitnessSequentialID(T, I)`.
   Supply that same ID to `createTypeConformanceComponentType` as the override, including
   for pairs first encountered during dispatch. This shares Slang's per-interface allocator
   and includes the assignment in [TypeConformance::buildHash](../../source/slang/slang-linkable-impls.cpp)
   for persistent shader caches. Verify that `getEntryPointHash` also distinguishes same-named
   implementations from different modules. If the existing witness text in `buildHash` loses
   that distinction, use the canonical witness name there and add a regression test.
   Never infer the ID from set order, an HGBC union tag or a shader's local switch index.
4. Cache the successful `ITypeConformance`, key and ID. Check for conflicting assignments
   within an interface and propagate Slang diagnostics. Report the registration site,
   concrete and interface names, relevant modules and, at dispatch, the pipeline name.
   Failed construction must leave no partially initialized variant or component in the cache.

Two compiler boundaries need explicit coverage before relying on the component API.

* **Witness selection.** `Linkage::createTypeConformanceComponentType` in
  [slang-session.cpp](../../source/slang/slang-session.cpp) checks the subtype again.
  `ITypeConformance` exposes no provider query. First test whether existing checks already
  diagnose conflicting providers in either module load order. If a mismatch can pass silently,
  share component construction with a checked path that accepts the expected provider metadata.
  Expose it to HGVM through a separate experimental interface to preserve the session ABI.
  Verify the actual `SubtypeWitness` used for construction. If the reflection scope changes
  the provider or leaves it ambiguous, report both modules and fail before linking. Use
  the import-scope setup in [EntryPoint::_validateSpecializationArgsImpl](../../source/slang/semantic-checking/slang-check-shader.cpp)
  as the precedent for checking from the original module's point of view.
* **Link dependencies.** Consider a kernel that imports only `IBSDF` and a registration
  for `Wrapper<ForeignMaterial> : IBSDF`. Loading the wrapper, material and extension
  modules for reflection does not automatically supply them to the shader link.
  `TypeConformance::addDepedencyFromWitness` currently leaves specialization arguments
  unhandled. If the split-module test below exposes a missing requirement, extend the
  existing `SpecializationArgModuleCollector` in `slang-linkable-impls.cpp` to include
  substituted types and witnesses. Share that collection with `TypeConformance` so its
  requirements, module and file dependencies, and cache invalidation agree.

Once the correct component is selected, `TypeConformanceIRGenContext::process`
lowers the witness, marks it for dynamic dispatch and keeps it alive. The existing
[typeflow pass](../../source/slang/ir-passes/slang-ir-typeflow-specialize.cpp) collects linked
witnesses and [dynamic dispatch lowering](../../source/slang/ir-passes/slang-ir-lower-dynamic-dispatch-insts.cpp)
maps public IDs to local tags. Reuse that pipeline without introducing a second witness
representation, a new dispatch algorithm or host-side runtime witness tables.

### 5. Collect sets before linking

The current compute and graphics paths resolve a dispatcher or pipeline before binding
arguments. Resolving a shader converter also reaches `evaluateTypeLayout(ShaderObject)`,
which requests the linked program. Discovering sets during binding would therefore be too
late. It would also miss fields eliminated from device reflection.

In `stageComputeCall` and `stageGraphicsCall`, derive a list of set locations from the host
`TypeInfo` for the shader arguments. Store the argument index, any required host dereferences
and final byte offset in staged data. Reuse the struct field offsets, fixed-array strides
and address rules used by `appendShaderBindingOperations`. This gives the no-set case a
zero-length list and avoids walking unrelated resources on every dispatch. Record whether
a pipeline definition can receive sets during staging so graphics prewarming can use it.

At execution, read exactly those handles, validate ownership, union the pairs and resolve
previously unseen pairs in canonical order. Build an immutable sorted list of unique witness
keys and IDs. Equal lists select the same variant. The mutable set never serves as the cache
key. Reuse the same collection logic for ray arguments, which already record their host type.
If caching a single set's snapshot, invalidate it only upon a successful new insertion.

Discovery covers direct parameters, nested value structs, fixed arrays and actual closure
captures. A host class or `RuntimeArray` may own a set. Pass the member or an element to a
shader through a supported argument. Do not traverse arbitrary heap graphs, inspect GPU
buffers or make unsupported capture types bindable. In particular, an unused local in the
scope of a lambda is never a capture. For `Grid(n).dispatch(set, callback)`, add an overload
in [grid.slang](../../source/standard-modules/host/runtime/compute/grid.slang) that wraps the
set and callback in an ordinary `IFunc` struct and forwards through `enqueueGrid`. This gives
users a direct way to supply a set without a dummy device read.

### 6. Select the pipeline and its bindings together

Keep the existing static descriptor for the entry points, generic arguments and fixed
pipeline state. Split the single compiled result in `ComputeDispatcherObject` and
`GraphicsPipelineObject` into variants owned by that descriptor. A variant owns its linked
Slang component, RHI program and pipeline, reflected shader layouts and binding converters.
Use the following key, with full equality on the sorted list after hashing.

```text
(program instance, existing pipeline descriptor, sorted unique (witness key, public ID) pairs)
```

Two sets built in opposite orders reuse a variant. Changing only `scene.materialID` or buffer
values reuses it too. Adding a distinct pair selects a different variant. A call using the
earlier selection can still reuse the earlier variant. Keep variants for the program lifetime
initially, count creations and cache hits, and measure growth for scenes with many combinations.

In `executeComputeCall` and `executeGraphicsCall`, collect and select before the first
`readConstObject` that would realize a pipeline or converter and before opening a device pass.
On a miss, keep `DeviceState::specializeEntryPoint` for ordinary generics. Append the sorted
`ITypeConformance` components **after the existing stages and before the first
`createCompositeComponentType`**. Use the same component-assembly helper in all three paths.
Only the selected components and their dependencies belong in the link. The all-module
reflection lookup component serves a different purpose.

| Path | Required changes |
| --- | --- |
| Compute | In `createComputeDispatcher`, replace the fixed module and entry-point array with a component list. Keep compute at entry-point index zero. |
| Raster | In `createGraphicsPipeline`, union vertex and fragment arguments and preserve the existing stage order and uniform layout constraints. Skip **both** pipeline and converter prewarming for set-dependent definitions in the interpreter's invocation path. Keep ordinary draws on their current preparation schedule. |
| Ray tracing | In [slang-hgvm-ray-dispatch.inl](../../source/slang-hgvm/slang-hgvm-ray-dispatch.inl), extend `discoverRayArguments` and `executeRayDispatch` to include ray generation and the active miss and hit registrations. Retain the shared handle at registration, snapshot at dispatch, extend `hasSameRayPipelineKey` and append components in `createRayPipeline`. Preserve export renaming, hit-group layout constraints and per-dispatch shader table data. |

Change `evaluateTypeLayout` for `ShaderObject` and `evaluateLayoutConverter` to use the
selected variant's linked component and cache. Keep host and structured-buffer layouts shared.
Pass the same resolved converters to `prepareDescriptorResources` and `bindShaderArgument`.
Never mutate a global “current variant” to redirect lazy lookups. Have
`appendShaderBindingOperations` emit no operation for a set leaf, even if the reflected marker
exists. A standalone marker needs no cursor. Preserve reflection checks for surrounding
fields and the ray path's `requireRayShaderType`. No handle bytes should reach a push constant,
descriptor, structured buffer or shader table record.

Publish variants only after successful linking, pipeline creation and binding preparation.
Keep existing pending-batch holds through GPU completion. A failed link must leave earlier
variants usable. Preserve source locations and existing pipeline diagnostics, and include
the selected pairs in trace output or debug details so two variants of `shade` can be told apart.

## Delivery order and acceptance tests

1. **Prove the linkage and layout assumptions first.** Extend
   [unit-test-type-conformance.cpp](../../tools/slang-unit-test/unit-test-type-conformance.cpp)
   with the device portion of the example above, using a fieldless stand-in for the marker
   and the component API directly on reloaded modules. Compare
   `{Diffuse}`, `{Mirror}` and `{Diffuse, Mirror}` with an otherwise unreferenced third type.
   Inspect generated code or the linked dynamic dispatch cases for the selected implementations.
   Test the empty selection against the unmodified link. Measure marker layouts at the start,
   middle and end of parameters and in mixed structs.
   Use [binary-module](../../tools/slang-unit-test/unit-test-type-conformance-binary-module.cpp)
   and [generic conformance](../../tools/slang-unit-test/unit-test-generic-interface-conformance.cpp)
   coverage to build the split-module case. Check requirements, generated behavior and cache
   invalidation when only the extension changes. Load conflicting providers in both orders
   and require the same diagnostic. Resolve discrepancies before adding VM behavior.
2. **Land checking, identity and HGBC as one slice.** Add positive and negative compiler
   tests under `tests/diagnostics/hgbc` and bytecode checks under `tests/compute/hgvm`.
   Cover constrained helpers, checked and unchecked optional constraints, aliases, generic
   interfaces, two interfaces on one type, extension and inherited conformances, same names
   in distinct modules including nested type arguments, and device calls to host-only methods.
   Reject a generic helper specialized with an interface, a block-local implementation and
   source use of internal reflection syntax. Verify that a registration through a helper
   and a direct registration using an alias select the same provider and descriptor.
   Extend [hgbcReflectionIdentityRoundTrip](../../tools/slang-unit-test/unit-test-hgbc-reflection-identity.cpp)
   for source, serialized modules and obfuscation. Ensure unused registrations do not leak
   into host dynamic dispatch. Reject malformed bytecode with focused validation unit tests.
3. **Land managed values and ID resolution.** Exercise host-only construction without an
   RHI device, aliasing through classes and runtime arrays, lifetime across function returns,
   null handles, absent members and foreign program instances. Test that ID queries before
   and after linking agree across sets. Cover statically referenced witnesses, overlapping
   IDs across interfaces, reversed registration order across sessions and shader cache reuse.
4. **Enable compute end to end.** Run the example from source and precompiled HGBC, with
   both calls queued before readback. Cover direct parameters, mixed structs, fixed arrays,
   multiple overlapping sets, unused fields, system values, `Grid` closures and a generic
   imported kernel. Add a stateful payload test. Use one dispatch site in a loop to exercise
   the cache matrix below. Confirm another shader without the set is unaffected.
5. **Enable graphics and ray tracing.** Exercise a set supplied by just one stage and used
   by another. Cover a draw in an untaken branch, deferred ray captures that outlive the
   creating function, mutation after registration and replacement of a hit or miss handler.
   Check output, unchanged binding offsets, pipeline counts, failed-link recovery and resource
   lifetime. Use offscreen tests on Vulkan and D3D12 where available. Until each path is
   implemented, diagnose any set-bearing call that path cannot honor.
6. **Document and validate the integrated feature.** Add a material example and ID lifetime
   rules to [the compute guide](../heterogeneity/grid-dispatch.md), with stage-specific notes
   in the draw and ray guides. Run the focused compiler, HGBC and HGVM tests and then the
   broader HGVM suites because staging and binding are shared. Use a single test server.
   Include existing empty-parameter, specialized-entry-point, owned-existential, pipeline
   stats and ray validation coverage. Check that set-free programs create no extra variants
   or module loads.

For one otherwise identical pipeline descriptor, the following sequence should produce
**two pipeline creations and five executions**. Check device output in every build.
Event tracking defaults to off. For the cache assertions, build with
`SLANG_ENABLE_HGVM_EVENT_TRACKING=ON`, set `Desc::enableEventTracking` and attach a recording
sink as in [hgvm-events.cpp](../../tools/gfx-unit-test/hgvm-events.cpp). Check both creation
counts and the actual pipeline identities on the five dispatch events, in order
`P, P, Q, Q, P`, with `P` distinct from `Q`.

| Call | Passed registrations | Expected behavior |
| --- | --- | --- |
| 1 | Set A contains Diffuse | Build the Diffuse variant. |
| 2 | An alias adds Diffuse again | Reuse the first variant. |
| 3 | The alias adds Mirror | Build the combined variant. |
| 4 | A fresh set contains Mirror, then Diffuse | Reuse the combined variant. |
| 5 | A fresh set contains only Diffuse | Reuse the first variant. |

Also alternate two singleton sets, one containing Diffuse and the other Mirror. This catches
a cache keyed only by the number of pairs. Exercise an empty set followed by a populated set
on a kernel that links successfully without registrations.

Validate implementation selection independently of those counts. In particular, executing
an unregistered ID cannot prove that an implementation was excluded. On GPU targets,
`lowerGetTagFromSequentialID` can map an unknown public ID to a default case.
