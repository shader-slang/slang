---
generated: true
model: claude-sonnet-5-5
generated_at: 2026-12-14T23:55:00Z
source_commit: c952aaa8327db8c55b9718e82f5434a6d52d9248
watched_paths_digest: 81ee1cf1e0924e0243a69e80934634c92f58f465b7a8796cf5df9d4e6cccaec2
warning: "Auto-generated. May drift from source. Do not edit by hand."
---

# Types Reference

The reference for every concrete `Type` subclass in the Slang AST,
written for a contributor reading checker or IR-lowering code that
inspects or constructs Slang types.

`Type` is internally a subclass of `Val`, not a direct child of
`NodeBase`; see [base.md](base.md#type-val) for the relationship. The
non-Type `Val` subhierarchy (decl-refs, integer values, witnesses,
modifier values) lives in [values.md](values.md).

## Source

Concrete type classes are declared in
[slang-ast-type.h](../../../../source/slang/ast/slang-ast-type.h). The `Type`
and `Val` abstract bases are in
[slang-ast-base.h](../../../../source/slang/ast/slang-ast-base.h), where
`Type` adds `getCanonicalType()` — a thin wrapper over `Val::resolve()` —
and the protected `m_astBuilderForReflection` back-pointer that exists
for the reflection API only. The sibling non-Type `Val` classes that show
up in type operands (`IntVal`s for extents, `SubtypeWitness`es for
conformance evidence) are declared in
[slang-ast-val.h](../../../../source/slang/ast/slang-ast-val.h) and are
documented in [values.md](values.md).

The parsed type grammar enters through
[slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp):
`_parseSimpleTypeSpec` reads the base type specifier,
`parsePostfixTypeSuffix` attaches array and pointer suffixes,
`parseFuncTypeExpr` builds function types, and `parseExpandExpr` /
`parseEachExpr` build the pack-expansion forms.

Many of the classes below are *magic types*: the C++ class carries the
behavior, but the declaration a user actually names is written in the
core module ([core.meta.slang](../../../../source/slang/core.meta.slang),
[hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang), and the
GLSL/HLSL compatibility modules) and bound to the C++ class by a
`__magic_type(...)` attribute. Both of those module sources are among this
page's watched paths; the GLSL/HLSL compatibility modules are not, so a
magic type added only there does not mark this page stale.

To test whether an arbitrary `Type*` is a `DeclRefType` naming a
particular declaration, use the `isDeclRefTypeOf<T>` template declared
immediately after `DeclRefType` in
[slang-ast-type.h](../../../../source/slang/ast/slang-ast-type.h) rather than
re-deriving the cast at the call site.

## Family hierarchy

```mermaid
flowchart TD
  NodeBase --> Val
  Val --> Type
  Type --> OverloadGroupType
  Type --> InitializerListType
  Type --> ErrorType
  Type --> BottomType
  Type --> DeclRefType
  Type --> TypeType
  Type --> NamedExpressionType
  Type --> FuncType
  Type --> AndType
  Type --> ModifiedType
  Type --> ExtractExistentialType
  Type --> ExistentialSpecializedType
  Type --> GenericDeclRefType
  Type --> NamespaceType
  Type --> PackTypeFamily["Pack / Each / Expand / FirstPackElement / ..."]
  DeclRefType --> ArithmeticExpressionType
  DeclRefType --> Fp8Type
  DeclRefType --> BFloat16Type
  DeclRefType --> BuiltinType
  DeclRefType --> ArrayExpressionType
  DeclRefType --> ConditionalType
  DeclRefType --> AtomicType
  DeclRefType --> TupleType
  DeclRefType --> ThisType
  ArithmeticExpressionType --> BasicExpressionType
  ArithmeticExpressionType --> VectorExpressionType
  ArithmeticExpressionType --> MatrixExpressionType
  ArithmeticExpressionType --> CoopVectorExpressionType
  ArithmeticExpressionType --> DifferentialPairType
  ArithmeticExpressionType --> DifferentialPtrPairType
  BuiltinType --> DataLayoutType
  BuiltinType --> ResourceType
  BuiltinType --> TextureShapeType
  BuiltinType --> StringTypeBase
  BuiltinType --> PtrTypeBase
  BuiltinType --> OptionalType
  BuiltinType --> NativeRefType
  BuiltinType --> SubpassInputType
  BuiltinType --> SamplerStateType
  BuiltinType --> UntypedResourceHandleType
  BuiltinType --> UntypedSamplerHandleType
  BuiltinType --> BuiltinGenericType
  BuiltinType --> RayTracingStageInterfaceType
  BuiltinType --> TraceProgramDescriptorType
  BuiltinType --> UntypedBufferResourceType
  RayTracingStageInterfaceType --> RayTracingStageLeaves["ClosestHitShaderType, AnyHitShaderType, IntersectionShaderType, MissShaderType, CallableShaderType"]
  BuiltinType --> OtherBuiltins["IBufferDataLayoutType, FeedbackType, TensorViewType, DynamicType, ..."]
  ResourceType --> TextureTypeBase
  TextureTypeBase --> TextureType
  TextureTypeBase --> GLSLImageType
  BuiltinGenericType --> PointerLikeType
  BuiltinGenericType --> HLSLStructuredBufferTypeBase
  HLSLStructuredBufferTypeBase --> HLSLStructuredBufferType
  HLSLStructuredBufferTypeBase --> HLSLRWStructuredBufferType
  HLSLStructuredBufferType --> SizedStructured["HLSLSizedStructuredBufferType, HLSLUnsizedStructuredBufferType"]
  HLSLRWStructuredBufferType --> SizedRWStructured["HLSLSizedRWStructuredBufferType, HLSLUnsizedRWStructuredBufferType"]
  UntypedBufferResourceType --> HLSLByteAddressBufferType
  UntypedBufferResourceType --> HLSLRWByteAddressBufferType
  HLSLByteAddressBufferType --> SizedByteAddress["HLSLSizedByteAddressBufferType, HLSLUnsizedByteAddressBufferType"]
  HLSLRWByteAddressBufferType --> SizedRWByteAddress["HLSLSizedRWByteAddressBufferType, HLSLUnsizedRWByteAddressBufferType"]
  BuiltinGenericType --> HLSLStreamOutputType
  BuiltinGenericType --> MeshOutputType
  PointerLikeType --> DescriptorHandleType
  PointerLikeType --> ParameterGroupType
  PointerLikeType --> GLSLShaderStorageBufferType
  ParameterGroupType --> UniformParameterGroupType
  ParameterGroupType --> VaryingParameterGroupType
  UniformParameterGroupType --> ConstantBufferType
  UniformParameterGroupType --> TextureBufferType
  UniformParameterGroupType --> ParameterBlockType
  PtrTypeBase --> PtrType
  PtrTypeBase --> ExplicitRefType
  PtrTypeBase --> ParamPassingModeType
  ParamPassingModeType --> OutParamTypeBase
  ParamPassingModeType --> RefParamTypeBase
  ParamPassingModeType --> BorrowInParamType
  OutParamTypeBase --> OutParamType
  OutParamTypeBase --> BorrowInOutParamType
  RefParamTypeBase --> RefParamType
  RefParamTypeBase --> RefReadOnlyParamType
  RefParamTypeBase --> RefWriteOnlyParamType
```

Abstract intermediates: `ArithmeticExpressionType`, `Fp8Type`,
`BuiltinType`, `DataLayoutType`, `TextureShapeType`, `ResourceType`,
`TextureTypeBase`, `PointerLikeType`,
`HLSLStructuredBufferTypeBase`, `ParameterGroupType`,
`StringTypeBase`, `OutParamTypeBase`, `RefParamTypeBase`,
`RayTracingStageInterfaceType`, `HLSLStructuredBufferType`,
`HLSLRWStructuredBufferType`, `HLSLByteAddressBufferType`,
`HLSLRWByteAddressBufferType`.

## Nodes

| Class | Parent | Key fields | Grammar | Summary |
| --- | --- | --- | --- | --- |
| `OverloadGroupType` | `Type` | (operand-encoded) | (none) | The pseudo-type of a reference to an overloaded name, i.e. one that lookup resolved to several candidates; collapsed by checking. |
| `InitializerListType` | `Type` | (operand-encoded) | (none) | The pseudo-type of an initializer-list expression such as `{ a, b }`, before it has been coerced to a target type. |
| `ErrorType` | `Type` | (operand-encoded) | (none) | The type of an expression that was erroneous, such as a use of an undeclared name; lets checking continue without cascading errors. |
| `BottomType` | `Type` | (operand-encoded) | (none) | The bottom/empty type that has no values; the result type of a function that can never return and the error type of one that cannot fail. |
| `DeclRefType` | `Type` | `declRef: DeclRef<Decl>` | [type ref](../syntax-reference/grammar.md#types) | A type defined by reference to a declaration (`StructDecl`, `InterfaceDecl`, `EnumDecl`, ...). |
| `TypeType` | `Type` | `type: Type*` | (none) | The type *of* a type expression (i.e. the "kind" `Type`); `float` in `float(2)` has type `TypeType(float)`. |
| `NamedExpressionType` | `Type` | `declRef: DeclRef<TypeDefDecl>` | [typedef ref](../syntax-reference/grammar.md#types) | A `typedef` / `typealias` alias; see [Notable nodes](#namedexpressiontype). |
| `NamespaceType` | `Type` | `declRef: DeclRef<NamespaceDeclBase>` | (none) | The type of a namespace or module expression. |
| `GenericDeclRefType` | `Type` | `declRef: DeclRef<GenericDecl>` | (none) | A reference to a generic declaration without its arguments applied. |
| `FuncType` | `Type` | leading param `Type*` operands, then `result: Type*`, then `error: Type*` | [function type](../syntax-reference/grammar.md#types) | Function type with parameter types, result type, and error type. |
| `BasicExpressionType` | `ArithmeticExpressionType` | `baseType: BaseType` (`getBaseType()`) | [basic type](../syntax-reference/grammar.md#types) | Scalar built-in type: `int`, `uint`, `float`, `bool`, `void`, etc. |
| `VectorExpressionType` | `ArithmeticExpressionType` | `elementType: Type*, elementCount: IntVal*` | [vector type](../syntax-reference/grammar.md#types) | `vector<T,N>` / shorthand `float3`, `int4`, ... |
| `MatrixExpressionType` | `ArithmeticExpressionType` | `elementType: Type*, rowCount: IntVal*, columnCount: IntVal*, layout: IntVal*` | [matrix type](../syntax-reference/grammar.md#types) | `matrix<T,R,C,L>` / `floatRxC`; also caches a private `rowType`; `hasSpecifiedLayout()` is false only for the constant `MatrixLayoutMode.Unknown`. |
| `CoopVectorExpressionType` | `ArithmeticExpressionType` | `elementType: Type*, elementCount: IntVal*` | (none) | Cooperative-vector type (subgroup-cooperative math). |
| `DifferentialPairType` | `ArithmeticExpressionType` | `primalType: Type*` (`getPrimalType()`) | (none) | Differential pair `__DifferentialPair<T>` used by autodiff. |
| `DifferentialPtrPairType` | `ArithmeticExpressionType` | `primalRefType: Type*` (`getPrimalRefType()`) | (none) | Differential pair of pointers (for in-place gradients). |
| `FloatE4M3Type` | `Fp8Type` | (operand-encoded) | (none) | 8-bit float with 4 exponent / 3 mantissa bits. |
| `FloatE5M2Type` | `Fp8Type` | (operand-encoded) | (none) | 8-bit float with 5 exponent / 2 mantissa bits. |
| `BFloat16Type` | `DeclRefType` | (operand-encoded) | (none) | 16-bit `bfloat`. |
| `ArrayExpressionType` | `DeclRefType` | `elementType: Type*, elementCount: IntVal*` | [array type](../syntax-reference/grammar.md#types) | Sized or unsized array of elements. |
| `TupleType` | `DeclRefType` | `members: Type*` (`getMemberCount()` / `getMember(i)`), `typePack: Type*` | [tuple type](../syntax-reference/grammar.md#types) | `(T1, T2, ...)` tuple. |
| `ConditionalType` | `DeclRefType` | `valueType: Type*, hasValue: IntVal*` | (none) | Compile-time conditional type. |
| `AtomicType` | `DeclRefType` | `elementType: Type*` | [type ref](../syntax-reference/grammar.md#types) | `Atomic<T>`, the user-spellable wrapper over an `IAtomicable` element; its members are atomic intrinsics, so an update lowers to the target's atomic instruction rather than a load / modify / store. |
| `OptionalType` | `BuiltinType` | `valueType: Type*` | [optional type](../syntax-reference/grammar.md#types) | `Optional<T>`. |
| `NativeRefType` | `BuiltinType` | `valueType: Type*` (`getValueType()`) | (none) | Raw-pointer reference to a managed value. |
| `EnumTypeType` | `BuiltinType` | (operand-encoded) | (none) | The type of an `enum` type itself (its "kind"). |
| `PtrTypeBase` | `BuiltinType` | `valueType: Type*, addressSpace: Val*, accessQualifier: Val*, dataLayout: Type*` | [pointer type](../syntax-reference/grammar.md#types) | Concrete base for the pointer / reference / parameter-mode families; maps to a simple pointer at codegen. |
| `PtrType` | `PtrTypeBase` | `valueType: Type* (inherited)` | [pointer type](../syntax-reference/grammar.md#types) | `T*` raw pointer. |
| `ExplicitRefType` | `PtrTypeBase` | `valueType: Type* (inherited)` | (none) | `Ref<T>`, a reference type Slang code is allowed to name (unlike the parameter-mode wrappers). |
| `ParamPassingModeType` | `PtrTypeBase` | (operand-encoded) | (none) | Common base for parameter-passing modes. |
| `OutParamType` | `OutParamTypeBase` | (operand-encoded) | [out param](../syntax-reference/grammar.md#types) | `out T` parameter type. |
| `BorrowInOutParamType` | `OutParamTypeBase` | (operand-encoded) | [inout param](../syntax-reference/grammar.md#types) | `inout T` parameter type. |
| `RefParamType` | `RefParamTypeBase` | (operand-encoded) | (none) | `ref T` parameter type (`ParamPassingMode::RefReadWrite`). |
| `RefReadOnlyParamType` | `RefParamTypeBase` | (operand-encoded) | (none) | Read-only by-reference parameter type, printed as `ref_readonly T` (`ParamPassingMode::RefReadOnly`). |
| `RefWriteOnlyParamType` | `RefParamTypeBase` | (operand-encoded) | (none) | Write-only by-reference parameter type, printed as `ref_writeonly T` (`ParamPassingMode::RefWriteOnly`). |
| `BorrowInParamType` | `ParamPassingModeType` | (operand-encoded) | (none) | Immutable borrow input parameter, written `__borrow` (legacy alias `__constref`) and printed as `borrow T`; an input-only counterpart of `inout`, not a `ref` mode. |
| `NullPtrType` | `BuiltinType` | (operand-encoded) | (none) | Type of `nullptr`. |
| `NoneType` | `BuiltinType` | (operand-encoded) | (none) | Type of `none`. |
| `TextureType` | `TextureTypeBase` | `elementType: Type*, sampleCount: Val*, format: Val*` | (none) | HLSL-flavor `Texture*<T>` (sampled). |
| `GLSLImageType` | `TextureTypeBase` | `elementType: Type*, sampleCount: Val*, format: Val*` | (none) | GLSL-flavor `image*` (storage). |
| `TextureShape1DType` | `TextureShapeType` | (operand-encoded) | (none) | Marker for 1D shape. |
| `TextureShape2DType` | `TextureShapeType` | (operand-encoded) | (none) | Marker for 2D shape. |
| `TextureShape3DType` | `TextureShapeType` | (operand-encoded) | (none) | Marker for 3D shape. |
| `TextureShapeCubeType` | `TextureShapeType` | (operand-encoded) | (none) | Marker for cube shape. |
| `TextureShapeBufferType` | `TextureShapeType` | (operand-encoded) | (none) | Marker for buffer shape. |
| `SubpassInputType` | `BuiltinType` | `elementType: Type*` (`getElementType()`) | (none) | Vulkan subpass-input texture. |
| `SamplerStateType` | `BuiltinType` | `flavor: SamplerStateFlavor` (`getFlavor()`) | (none) | `SamplerState` / `SamplerComparisonState`. |
| `FeedbackType` | `BuiltinType` | `kind: FeedbackType::Kind` (`MinMip` / `MipRegionUsed`) | (none) | Sampler-feedback type. |
| `RaytracingAccelerationStructureType` | `UntypedBufferResourceType` | (operand-encoded) | (none) | `RaytracingAccelerationStructure`. |
| `GLSLInputAttachmentType` | `BuiltinType` | (operand-encoded) | (none) | GLSL input attachment. |
| `DynamicResourceType` | `BuiltinType` | (operand-encoded) | (none) | Bindless / dynamic-resource handle. |
| `DescriptorHandleType` | `PointerLikeType` | `elementType: Type*` (inherited from `BuiltinGenericType`) | (none) | Bindless descriptor handle (`DescriptorHandle<T>`). |
| `UntypedResourceHandleType` | `BuiltinType` | (operand-encoded) | (none) | Opaque handle produced by `ResourceDescriptorHeap[i]`; wraps a `uint` heap index. |
| `UntypedSamplerHandleType` | `BuiltinType` | (operand-encoded) | (none) | Opaque handle produced by `SamplerDescriptorHeap[j]`; the sampler-side counterpart. |
| `TensorViewType` | `BuiltinType` | `elementType: Type*` (`getElementType()`) | (none) | `TensorView` builtin over an element type. |
| `HLSLSizedStructuredBufferType` | `HLSLStructuredBufferType` | (operand-encoded) | (none) | `StructuredBuffer<T>`, the buffer that carries a length. |
| `HLSLUnsizedStructuredBufferType` | `HLSLStructuredBufferType` | (operand-encoded) | (none) | The internal `__UnsizedStructuredBuffer<T>` that carries no length; keeps the resource category. |
| `HLSLSizedRWStructuredBufferType` | `HLSLRWStructuredBufferType` | (operand-encoded) | (none) | `RWStructuredBuffer<T>`, the buffer that carries a length. |
| `HLSLUnsizedRWStructuredBufferType` | `HLSLRWStructuredBufferType` | (operand-encoded) | (none) | The unsized counterpart of `RWStructuredBuffer<T>`. |
| `HLSLRasterizerOrderedStructuredBufferType` | `HLSLStructuredBufferTypeBase` | (operand-encoded) | (none) | `RasterizerOrderedStructuredBuffer<T>`. |
| `HLSLAppendStructuredBufferType` | `HLSLStructuredBufferTypeBase` | (operand-encoded) | (none) | `AppendStructuredBuffer<T>`. |
| `HLSLConsumeStructuredBufferType` | `HLSLStructuredBufferTypeBase` | (operand-encoded) | (none) | `ConsumeStructuredBuffer<T>`. |
| `UntypedBufferResourceType` | `BuiltinType` | (operand-encoded) | (none) | Base for byte-address buffers and acceleration structures. |
| `HLSLSizedByteAddressBufferType` | `HLSLByteAddressBufferType` | (operand-encoded) | (none) | `ByteAddressBuffer`, the buffer that carries a length. |
| `HLSLUnsizedByteAddressBufferType` | `HLSLByteAddressBufferType` | (operand-encoded) | (none) | The internal `__UnsizedByteAddressBuffer` that carries no length. |
| `HLSLSizedRWByteAddressBufferType` | `HLSLRWByteAddressBufferType` | (operand-encoded) | (none) | `RWByteAddressBuffer`, the buffer that carries a length. |
| `HLSLUnsizedRWByteAddressBufferType` | `HLSLRWByteAddressBufferType` | (operand-encoded) | (none) | The unsized counterpart of `RWByteAddressBuffer`. |
| `HLSLRasterizerOrderedByteAddressBufferType` | `UntypedBufferResourceType` | (operand-encoded) | (none) | `RasterizerOrderedByteAddressBuffer`. |
| `ClosestHitShaderType` | `RayTracingStageInterfaceType` | (operand-encoded) | (none) | Marks the portable ray-tracing closest-hit stage interface. |
| `AnyHitShaderType` | `RayTracingStageInterfaceType` | (operand-encoded) | (none) | Marks the any-hit stage interface. |
| `IntersectionShaderType` | `RayTracingStageInterfaceType` | (operand-encoded) | (none) | Marks the intersection stage interface. |
| `MissShaderType` | `RayTracingStageInterfaceType` | (operand-encoded) | (none) | Marks the miss stage interface. |
| `CallableShaderType` | `RayTracingStageInterfaceType` | (operand-encoded) | (none) | Marks the callable stage interface. |
| `TraceProgramDescriptorType` | `BuiltinType` | (operand-encoded) | (none) | Identifies the host-bound `TraceProgramDescriptor<Schema>` as an opaque resource. |
| `GLSLAtomicUintType` | `BuiltinType` | (operand-encoded) | (none) | GLSL atomic counter. |
| `GLSLShaderStorageBufferType` | `PointerLikeType` | (operand-encoded) | (none) | GLSL SSBO. |
| `UniformParameterGroupType` | `ParameterGroupType` | `elementType: Type*`, `layoutType: Type*` (`getLayoutType()`) | (none) | Common base for `ConstantBuffer<T>` and friends; carries the data-layout argument. |
| `VaryingParameterGroupType` | `ParameterGroupType` | (operand-encoded) | (none) | Common base for GLSL input/output blocks. |
| `ConstantBufferType` | `UniformParameterGroupType` | (operand-encoded) | (none) | `ConstantBuffer<T>` / HLSL `cbuffer`. |
| `TextureBufferType` | `UniformParameterGroupType` | (operand-encoded) | (none) | HLSL `tbuffer`. |
| `ParameterBlockType` | `UniformParameterGroupType` | (operand-encoded) | (none) | Slang `ParameterBlock<T>`. |
| `GLSLInputParameterGroupType` | `VaryingParameterGroupType` | (operand-encoded) | (none) | GLSL input variable block. |
| `GLSLOutputParameterGroupType` | `VaryingParameterGroupType` | (operand-encoded) | (none) | GLSL output variable block. |
| `IBufferDataLayoutType` | `BuiltinType` | (operand-encoded) | (none) | Layout-policy interface type. |
| `DefaultDataLayoutType` | `DataLayoutType` | (operand-encoded) | (none) | Slang default buffer layout. |
| `DefaultPushConstantDataLayoutType` | `DataLayoutType` | (operand-encoded) | (none) | Default push-constant layout. |
| `Std430DataLayoutType` | `DataLayoutType` | (operand-encoded) | (none) | GLSL std430 layout. |
| `Std140DataLayoutType` | `DataLayoutType` | (operand-encoded) | (none) | GLSL std140 layout. |
| `ScalarDataLayoutType` | `DataLayoutType` | (operand-encoded) | (none) | Scalar block-layout policy (GLSL emit requires `GL_EXT_scalar_block_layout`). |
| `CDataLayoutType` | `DataLayoutType` | (operand-encoded) | (none) | C-style layout. |
| `HLSLPatchType` | `BuiltinType` | `elementType: Type*, elementCount: IntVal*` | (none) | Common base for HLSL patch types. |
| `HLSLInputPatchType` | `HLSLPatchType` | (operand-encoded) | (none) | `InputPatch<T,N>`. |
| `HLSLOutputPatchType` | `HLSLPatchType` | (operand-encoded) | (none) | `OutputPatch<T,N>`. |
| `HLSLStreamOutputType` | `BuiltinGenericType` | (operand-encoded) | (none) | Common base for geometry-shader stream outputs. |
| `HLSLPointStreamType` | `HLSLStreamOutputType` | (operand-encoded) | (none) | `PointStream<T>`. |
| `HLSLLineStreamType` | `HLSLStreamOutputType` | (operand-encoded) | (none) | `LineStream<T>`. |
| `HLSLTriangleStreamType` | `HLSLStreamOutputType` | (operand-encoded) | (none) | `TriangleStream<T>`. |
| `MeshOutputType` | `BuiltinGenericType` | `elementType: Type*, maxElementCount: IntVal*` | (none) | Common base for mesh-shader output types. |
| `VerticesType` | `MeshOutputType` | (operand-encoded) | (none) | Mesh-shader `vertices` output. |
| `IndicesType` | `MeshOutputType` | (operand-encoded) | (none) | Mesh-shader `indices` output. |
| `PrimitivesType` | `MeshOutputType` | (operand-encoded) | (none) | Mesh-shader `primitives` output. |
| `StringType` | `StringTypeBase` | (operand-encoded) | (none) | The Slang `String` type. |
| `NativeStringType` | `StringTypeBase` | (operand-encoded) | (none) | Native `const char*`-style string. |
| `DynamicType` | `BuiltinType` | (operand-encoded) | (none) | Dynamic-dispatch erased type. |
| `BuiltinGenericType` | `BuiltinType` | `elementType: Type*` (`getElementType()`) | (none) | Common base for built-in generic resource families. |
| `ThisType` | `DeclRefType` | (interface decl-ref encoded) | (none) | Synthesized by checking to represent the `This` self type of an interface or extension. |
| `ExtractExistentialType` | `Type` | `declRef: DeclRef<VarDeclBase>, originalInterfaceType: Type*, originalInterfaceDeclRef: DeclRef<InterfaceDecl>` | (none) | The "concrete inside" of an existential value, exposed after opening. |
| `ExistentialSpecializedType` | `Type` | `baseType: Type*`, then `(val, witness)` operand pairs (`getArgCount()` / `getArg(i)`) | (none) | An existential specialized with concrete arguments and their witnesses. |
| `AndType` | `Type` | `left: Type*, right: Type*` | [conjunction type](../syntax-reference/grammar.md#types) | `T & U` conformance-conjunction type. |
| `ModifiedType` | `Type` | `base: Type*, modifiers: Val* (per index)` | [type modifier](../syntax-reference/grammar.md#types) | A base type with modifiers applied. |
| `DifferentiableType` | `BuiltinType` | (operand-encoded) | (none) | Marker interface type for differentiable values. |
| `DifferentiablePtrType` | `BuiltinType` | (operand-encoded) | (none) | Marker for differentiable pointers. |
| `DefaultInitializableType` | `BuiltinType` | (operand-encoded) | (none) | Marker for types that have a default constructor. |
| `FunctionBaseType` | `BuiltinType` | (operand-encoded) | (none) | Common interface base for callable types. |
| `DifferentiableFuncBaseType` | `BuiltinType` | (operand-encoded) | (none) | Base for differentiable-function interfaces. |
| `ForwardDiffFuncInterfaceType` | `BuiltinType` | (operand-encoded) | (none) | Interface for forward-mode-differentiable functions. |
| `BwdCallableBaseType` | `BuiltinType` | (operand-encoded) | (none) | Base for backward-callable function types. |
| `BwdDiffFuncInterfaceType` | `BuiltinType` | (operand-encoded) | (none) | Interface for backward-mode-differentiable functions. |
| `LegacyBwdDiffFuncInterfaceType` | `BuiltinType` | (operand-encoded) | (none) | Legacy backward-mode-differentiable interface. |
| `FwdDiffFuncType` | `BuiltinType` | (operand-encoded) | (none) | Concrete forward-mode-derivative function type. |
| `BwdDiffFuncType` | `BuiltinType` | (operand-encoded) | (none) | Concrete backward-mode-derivative function type. |
| `BwdCallableFuncType` | `BuiltinType` | (operand-encoded) | (none) | Backward-callable function type used during checking. |
| `ApplyForBwdFuncType` | `BuiltinType` | (operand-encoded) | (none) | Helper applied-for-backward function type. |
| `RematFuncType` | `BuiltinType` | (operand-encoded) | (none) | Rematerialization-helper function type. |
| `EachType` | `Type` | `elementType: Type*` (`getElementType()`) | [each](../syntax-reference/grammar.md#types) | `each T` over a pack. |
| `ExpandType` | `Type` | `patternType: Type*` plus captured-pack `Val*` operands | [expand](../syntax-reference/grammar.md#types) | `expand` of a pattern over captured packs. |
| `PackBranchType` | `Type` | `packOperand: Val*, emptyType: Type*, nonEmptyType: Type*` | (none) | Pack-conditional type: selects a type depending on whether the pack is empty. |
| `FirstPackElementType` | `Type` | `basePack: Type*` (`getBasePack()`) | (none) | First element of a pack. |
| `LastPackElementType` | `Type` | `basePack: Type*` (`getBasePack()`) | (none) | Last element of a pack. |
| `TrimFirstTypePack` | `Type` | `basePack: Type*` (`getBasePack()`) | (none) | Pack with the first element removed. |
| `TrimLastTypePack` | `Type` | `basePack: Type*` (`getBasePack()`) | (none) | Pack with the last element removed. |
| `ConcreteTypePack` | `Type` | element `Type*` operands (`getTypeCount()` / `getElementType(i)`) | (none) | Concrete (already-bound) type pack. |
| `ValuePackType` | `Type` | `elementType: Type*` (`getElementType()`) | (none) | The type of a generic value-pack parameter, e.g. `let each D : int`. |

Note on "Key fields": `Type` is a `Val`, and `Val`s store their data
in the generic `m_operands: List<ValNodeOperand>` rather than as
per-class fields. Most concrete type classes therefore carry no
named C++ fields; their distinguishing data lives in their operand
list, accessed through `getOperand(i)` and the per-class accessors
named above. The rows that name accessors such as `getElementType()`
are describing operand slots, not declared members.

Two classes declare three real C++ members, and all of them are caches
rather than part of the value: `MatrixExpressionType` caches a
`rowType`, and `ExtractExistentialType` caches
`cachedThisTypeDeclRef: DeclRef<ThisTypeDecl>` and
`cachedSubtypeWitness: SubtypeWitness*`. The header states explicitly
that the `ExtractExistentialType` caches are filled in on demand, are
*not* part of the logical value of the type, and must not be
serialized or hashed — which is what keeps hash-consing well defined
for that class (see
[values.md](values.md#hash-consing-and-the-astbuilder)).

## Notable nodes

### NamedExpressionType

Its `_toTextOverride` ([slang-ast-type.cpp](../../../../source/slang/ast/slang-ast-type.cpp)) prints the alias's `declRef`, so formatting *this* node shows the alias name. `_createCanonicalTypeOverride` resolves it to the aliased type, so a consumer that canonicalizes first shows the resolved type. Type-mismatch diagnostics and emitted target code are in the second category: given `typealias Celsius = float`, they say `float`.

### DeclRefType

By far the most common type. A `DeclRefType` carries a decl-ref to a
type declaration (`StructDecl`, `InterfaceDecl`, `EnumDecl`,
`TypeDefDecl`, `AssocTypeDecl`, ...) in operand slot 0, together with
whatever generic substitutions the decl-ref itself encodes. Almost
every user-declared type the front end sees is a `DeclRefType`; the
special-cased `Type` subclasses (`FuncType`, `AndType`, `ThisType`,
...) exist only for shapes that cannot be expressed through ordinary
declarations. Use `isDeclRefTypeOf<T>(type)` to ask whether a type is
a `DeclRefType` of a particular declaration class. See the `decl-ref`
entry in [../glossary.md](../glossary.md).

An important consequence: a core-module type only gets its own C++
class here when it is bound to one with `__magic_type(...)` (scalar
builtins are registered through `__builtin_type(...)` instead). A builtin
declared with `__intrinsic_type(...)` alone — for example the
work-graph record types `NodeOutputArray` and `EmptyNodeOutputArray`
in
[workgraph.slang](../../../../source/standard-modules/experimental/workgraph.slang)
— has no `Type` subclass and is simply a `DeclRefType` naming the
core-module `struct`. Such types therefore have no row in the table
above; their compiler-side identity lives at the IR level instead
(see
[../cross-cutting/ir-instructions.md](../cross-cutting/ir-instructions.md)).

### BasicExpressionType, VectorExpressionType, MatrixExpressionType

The arithmetic-type leaves. They are `DeclRefType` descendants
because each is canonically introduced as a declaration in
[core.meta.slang](../../../../source/slang/core.meta.slang); the
dedicated subclasses exist so that arithmetic-specific helper APIs
(scalar-type-of, element-count, layout) can be exposed without
crawling the decl-ref.

Value boundaries belong to the leaf, not to the AST node. Each scalar
leaf is one fixed-width machine type, emitted once per `BaseType` tag
by the `__builtin_type` loop in
[core.meta.slang](../../../../source/slang/core.meta.slang), and its
operators are intrinsic ops, so arithmetic is the target's native
arithmetic at that width: an unsigned add past the top of the range
wraps rather than saturating or being diagnosed, so a `uint` holding
`0xFFFFFFFF` plus `1u` is `0`. The front end does step in for integer
*literals*: `_determineIntegerLiteralType` in
[slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) picks
the narrowest type that holds the value — `int`, then `int64`, for an
unsuffixed decimal (for GLSL source an unsuffixed literal that fits in 32 bits is an `int` carrying the raw bit pattern) — and diagnoses `IntegerLiteralTooLarge` for an
signed decimal literal of `INT64_MAX + 2` or more instead of truncating
it; a literal of exactly `INT64_MAX + 1` is left to the checker, which
diagnoses it unless it is negated.

### ErrorType and BottomType

`ErrorType` is the type of any expression that failed to check, so
that downstream checking does not cascade. `BottomType` is the type
lattice's bottom element (semantically "no value"). `FuncType`
documents both of its uses: a function that can never return has the
bottom type as its result type, and a function that cannot fail has
the bottom type as its error type. Neither class declares operands, so
hash-consing gives each exactly one instance per `ASTBuilder`.

### ThisType and AssocTypeDecl

`ThisType` is the type of the `this` value inside a polymorphic
declaration. It is a `DeclRefType` referencing the interface's
synthetic `ThisTypeDecl` (see [declarations.md](declarations.md)), and
`ThisType::getInterfaceDeclRef()` recovers the interface it belongs
to. The combination is what lets generic specialization treat `This`
uniformly with concrete type substitution. An interface's associated
types work the same way: an `AssocTypeDecl` has no dedicated `Type`
class either, so `This.Foo` is an ordinary `DeclRefType` whose
decl-ref reaches the `AssocTypeDecl` through the conformance witness.

### ExtractExistentialType / ExistentialSpecializedType

`ExtractExistentialType` is the type one sees after "opening" an
existential (`some IFoo`) — it is a fresh, scope-local type that
witnesses subtyping against the interface. `ExistentialSpecializedType`
is its specialized counterpart used during IR lowering. Both are
documented further in
[../cross-cutting/ir-instructions.md](../cross-cutting/ir-instructions.md)
where the IR existential opcodes are catalogued.

### FuncType

The functional-type leaf: the operand list is the parameter types
followed by the result type and then the error type. A parameter's
qualifier is not stored beside its type — it *is* part of the type,
because each parameter operand is the user-perceived type wrapped in a
parameter-mode type (`OutParamType` for `out T`,
`BorrowInOutParamType` for `inout T`, `BorrowInParamType` for `borrow T`,
and `RefParamType` / `RefReadOnlyParamType` / `RefWriteOnlyParamType` for
the three by-reference modes), which a caller must unwrap to recover the
plain type and the passing mode. `FuncType::getParamInfo` does that
through `getParamInfoFromTypeWithModeWrapper`, which returns a
`ParamInfo` (value `type` plus separate `mode`, declared in
[slang-ast-support-types.h](../../../../source/slang/ast/slang-ast-support-types.h))
and asserts that the value type is not itself a mode wrapper, so a mode
has exactly one representation. An `in` parameter has no wrapper type.
The
error-type slot is always present rather than optional: a callable that
cannot fail records the bottom type there — spelled `never` when
printed (`BottomType::_toTextOverride` in
[slang-ast-type.cpp](../../../../source/slang/ast/slang-ast-type.cpp)) and represented by the C++ class `BottomType`
([slang-ast-type.h](../../../../source/slang/ast/slang-ast-type.h)). Neither spelling is surface syntax: no declaration of the name
exists in
[core.meta.slang](../../../../source/slang/core.meta.slang), so writing
it in a `.slang` program is just an undefined identifier. It is a type
the compiler forms, not one a user names. With the bottom type in the
error slot only the failure
modes the type system models explicitly appear as a real error type.
Function-typed values
arise from `FuncTypeExpr`, from taking the address of a function, or
from higher-order expressions (see [expressions.md](expressions.md)).

### AndType

Represents an intersection of interface conformances: `T : IFoo & IBar`
yields an `AndType` of the two interface types. The checker uses
`AndType` to track conjunctive conformance requirements without
forcing the user to introduce a named composite interface.

### Resource and texture type families

The HLSL resource families (`TextureType`, `HLSLStructuredBufferType`
and its append/consume/RW variants, `ByteAddressBuffer` variants,
`ParameterBlockType`, `ConstantBufferType`) and the GLSL counterparts
(`GLSLImageType`, `GLSLShaderStorageBufferType`, the GLSL parameter
group types) are first-class types because each requires distinct
IR lowering and binding semantics on every backend. Most of them are
introduced through the core module and inherit from
`BuiltinGenericType` so that the generic-argument carrying machinery
is shared. The declarations that bind a user-nameable type to each of
these classes are the `__magic_type(TextureType)` intrinsic and the
`__magic_type(HLSL...BufferType)` intrinsics in
[hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang), and the
`__magic_type(ConstantBufferType)`, `__magic_type(ParameterBlockType)`,
and `__magic_type(SamplerStateType, ...)` intrinsics in
[core.meta.slang](../../../../source/slang/core.meta.slang).

The structured-buffer and byte-address families split by whether the
buffer carries a length. `HLSLStructuredBufferType`,
`HLSLRWStructuredBufferType`, `HLSLByteAddressBufferType`, and
`HLSLRWByteAddressBufferType` are abstract; each has a `Sized` and an
`Unsized` leaf. A loop in
[hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) declares both
variants, binding `StructuredBuffer<T>` to
`HLSLSizedStructuredBufferType` and the internal
`__UnsizedStructuredBuffer<T>` to `HLSLUnsizedStructuredBufferType`, and
likewise for the other three. The split keeps the resource category while
telling the two apart; `isUnsizedBufferType` in
[slang-ast-type.h](../../../../source/slang/ast/slang-ast-type.h) looks through
`ModifiedType` wrappers and returns true for the four unsized leaves.

### Ray-tracing stage interface types

`RayTracingStageInterfaceType` and its five leaves (`ClosestHitShaderType`,
`AnyHitShaderType`, `IntersectionShaderType`, `MissShaderType`,
`CallableShaderType`) identify the portable ray-tracing stage interfaces, so
that `struct Sky : IMissShader` can be selected as a miss entry point through
the ordinary conformance machinery. The only representation of such a type is
its inherited declaration reference, so ordinary imported modules can declare
these interfaces with `__magic_type(...)` (see
[stage-contracts.slang](../../../../source/standard-modules/raytracing/portable/stage-contracts.slang))
without registering anything in a global table. `TraceProgramDescriptorType`
is the matching marker for `TraceProgramDescriptor<Schema>`, declared in
[descriptor.slang](../../../../source/standard-modules/raytracing/portable/descriptor.slang);
it makes the checker reject the descriptor in a position such as
`Optional<...>` as it rejects other opaque resources. Modifier checking allows
`__magic_type` outside the core module only for these two shapes; see
[modifiers.md](modifiers.md).

### UntypedResourceHandleType and UntypedSamplerHandleType

These two are the AST side of HLSL SM6.6 descriptor-heap indexing.
Writing `ResourceDescriptorHeap[i]` subscripts the core-module value
`ResourceDescriptorHeap`, whose type is the ordinary core-module struct
`__ResourceDescriptorHeapType`, and yields an `UntypedResourceHandle`;
`SamplerDescriptorHeap[j]` does the same through
`__SamplerDescriptorHeapType` and yields an `UntypedSamplerHandle`.
Only those two result types are magic: they are bound to
`UntypedResourceHandleType` and `UntypedSamplerHandleType` by
`__magic_type` in
[hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang), while the
two heap structs themselves are plain `DeclRefType`s. The surface is
capability-gated: both heap subscripts and both handle constructors
carry `[require(glsl_hlsl_spirv_wgsl, descriptor_handle)]`, so writing
`ResourceDescriptorHeap[i]` outside that target set or without the
`descriptor_handle` capability is diagnosed. The gate is deliberately
repeated on the subscript so the diagnostic lands at the indexing site
rather than inside the core module. Each handle wraps
a single `uint` heap index and is deliberately untyped; the concrete
resource or sampler type is recovered from the target of the implicit
conversion, and the resource and sampler families are kept disjoint
because the per-kind conversions are declared separately. Both derive
from `BuiltinType` rather than `PointerLikeType`, because a handle is
not dereferenced to reach members of an element type. Neither type
survives to code emission — the handle is reduced back to its `uint`
heap index by the `lowerUntypedResourceHandleToUInt` IR pass before emission (see
[../cross-cutting/ir-instructions.md](../cross-cutting/ir-instructions.md)).

### Pack / variadic type family

`EachType`, `ExpandType`, `PackBranchType`,
`FirstPackElementType`/`LastPackElementType`,
`TrimFirstTypePack`/`TrimLastTypePack`, `ConcreteTypePack`,
`ValuePackType`: these together implement Slang's variadic /
type-pack support. They are mostly transient during checking; the
specialization machinery collapses them once a pack's arity becomes
known. The corresponding expression-level nodes live in
[expressions.md](expressions.md) (`ExpandExpr`, `EachExpr`,
`FirstExpr`/`LastExpr`/`TrimFirstExpr`/`TrimLastExpr`,
`ShapePackTransformExpr` family).

## See also

- [base.md](base.md) — `Val` / `Type` base classes and the operand
  encoding (`m_operands`).
- [values.md](values.md) — non-Type `Val`s (witnesses, integer
  values, substitutions) used in type operands.
- [declarations.md](declarations.md) — `StructDecl`, `InterfaceDecl`,
  `EnumDecl`, etc., that `DeclRefType` references.
- [expressions.md](expressions.md) — type-expression `Expr` nodes
  (`PointerTypeExpr`, `FuncTypeExpr`, ...) that resolve to types in
  this page.
- [modifiers.md](modifiers.md) — modifier nodes attached via
  `ModifiedType`.
- [../pipeline/02-parse-ast.md](../pipeline/02-parse-ast.md) — how the
  parser turns type syntax into type expressions, including the
  `_parseSimpleTypeSpec` and `parsePostfixTypeSuffix` entry points named
  in `## Source`.
- [../cross-cutting/ir-instructions.md](../cross-cutting/ir-instructions.md)
  — IR-level type opcodes and existential machinery.
- [../syntax-reference/grammar.md#types](../syntax-reference/grammar.md#types)
  — surface-syntax productions for types.
