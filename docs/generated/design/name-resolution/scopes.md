---
generated: true
model: claude-sonnet-5-5
generated_at: 2026-12-14T23:11:46Z
source_commit: c952aaa8327db8c55b9718e82f5434a6d52d9248
watched_paths_digest: 9c2498b78f07fd4daa43c0047933e07283fc0fd04d5cba9686b75a4f53890bdd
warning: "Auto-generated. May drift from source. Do not edit by hand."
---

# Scopes

This document describes the `Scope` data structure that drives Slang's
name resolution, the AST node kinds that introduce a new scope, and how
the parser threads scopes through the AST as it builds it. The
intended reader is a developer modifying scope construction, adding a
new scope-bearing AST node, or trying to understand why a given
identifier is in scope at a particular source location.

For the lookup algorithm itself, see [lookup.md](lookup.md). For
visibility filtering, see [visibility.md](visibility.md). For how the
overall pipeline gets here, see
[../pipeline/02-parse-ast.md](../pipeline/02-parse-ast.md).

## Source

Scopes are declared in
[slang-ast-base.h](../../../../source/slang/ast/slang-ast-base.h). The
`Decl` subclasses that own scopes are declared in
[slang-ast-decl.h](../../../../source/slang/ast/slang-ast-decl.h), and the
`Stmt` subclasses that own scopes are declared in
[slang-ast-stmt.h](../../../../source/slang/ast/slang-ast-stmt.h). Scope
construction during parsing happens in
[slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp); the
`addSiblingScopeForContainerDecl` helper used by semantic-checking and
session/module setup code is declared at line 1285 of
[slang-ast-decl.h](../../../../source/slang/ast/slang-ast-decl.h) and defined
in [slang-check-expr.cpp](../../../../source/slang/semantic-checking/slang-check-expr.cpp).

## Concepts

- `Scope` (lines 112-128 of
  [slang-ast-base.h](../../../../source/slang/ast/slang-ast-base.h)) — a
  three-field record:
  - `ContainerDecl* containerDecl` (line 121) — the decl whose members
    are the contents of this scope.
  - `Scope* parent` (line 124) — the next scope to consult when a name
    is not found in `containerDecl`.
  - `Scope* nextSibling` (line 127) — the next scope to consult at the
    *same* level before falling through to `parent` (see "Sibling
    scopes" below). The comment in the header notes that `containerDecl`
    is deliberately an unowned pointer so a `Scope` cannot keep an AST
    node alive.
- `ContainerDecl` (abstract, declared in
  [slang-ast-decl.h](../../../../source/slang/ast/slang-ast-decl.h)) — the
  `Decl` subclass that has child decls. Every `ContainerDecl` carries
  an `ownedScope` field whose `containerDecl` points back to the owning
  decl. This is the canonical way an AST node "owns" a scope.
- `ScopeDecl` (line 650 of
  [slang-ast-decl.h](../../../../source/slang/ast/slang-ast-decl.h)) — a
  synthetic `ContainerDecl` used to attach a scope to a statement.
  `ScopeDecl` instances do not appear in the surface syntax; they are
  created by the parser for any statement that introduces a local
  scope.
- `ScopeStmt` (abstract, lines 16-21 of
  [slang-ast-stmt.h](../../../../source/slang/ast/slang-ast-stmt.h)) — the
  abstract base of statements that own a scope. It carries a single
  `ScopeDecl* scopeDecl` field; the actual `Scope*` is
  `scopeDecl->ownedScope`.
- `BlockStmt` (line 41 of
  [slang-ast-stmt.h](../../../../source/slang/ast/slang-ast-stmt.h)) — the
  concrete `{ ... }` block; the most common `ScopeStmt`.

## Rules

### Scope-bearing AST nodes

The nodes listed below either own a `Scope` directly (a `ContainerDecl`
via `ownedScope`) or declare a `ScopeStmt::scopeDecl` field. The
"How the scope is attached" column distinguishes a node that *always*
gets a fresh scope from one whose `scopeDecl` field is only populated on
some parser paths — see the notes after the table and the edge-case
section for the statements where the parser does not push a fresh scope.
Citations point at the concrete class in the header.

| Node kind | Header | How the scope is attached |
| --- | --- | --- |
| `ModuleDecl` | [slang-ast-decl.h](../../../../source/slang/ast/slang-ast-decl.h) (line 883) | `ContainerDecl::ownedScope` |
| `NamespaceDecl` | [slang-ast-decl.h](../../../../source/slang/ast/slang-ast-decl.h) (line 868) | `ContainerDecl::ownedScope`, which is the most recent scope the parser pushed for the namespace; every scope pushed for it is also recorded in `NamespaceDecl::lexicalScopes` (line 877) |
| `FileDecl` | [slang-ast-decl.h](../../../../source/slang/ast/slang-ast-decl.h) (line 930) | `ContainerDecl::ownedScope` |
| `AggTypeDecl` and its subclasses `StructDecl`, `ClassDecl`, `InterfaceDecl`, `EnumDecl`, `HLSLClassDecl`, `SynthesizedStructDecl`, `GLSLInterfaceBlockDecl`, `AssocTypeDecl`, `GlobalGenericParamDecl`, `ThisTypeDecl` | [slang-ast-decl.h](../../../../source/slang/ast/slang-ast-decl.h) (common base `AggTypeDeclBase` at line 402, plus `HLSLClassDecl` line 474 (a `StructDecl` subclass that inherits `ownedScope`; the parser pushes a fresh scope for it through the shared `ParseStruct` path), `SynthesizedStructDecl` line 480, `GLSLInterfaceBlockDecl` line 494, `ThisTypeDecl` line 538, `AssocTypeDecl` line 627, `GlobalGenericParamDecl` line 635) | `ContainerDecl::ownedScope`; `ThisTypeDecl` is the synthesized member of an `InterfaceDecl` representing the abstract `This` type, reached through `InterfaceDecl::getThisTypeDecl` (line 548), and it is never pushed as a parser scope, so it inherits the `ownedScope` field but the field stays null |
| `ExtensionDecl` | [slang-ast-decl.h](../../../../source/slang/ast/slang-ast-decl.h) (line 409) | `ContainerDecl::ownedScope` |
| `GenericDecl` | [slang-ast-decl.h](../../../../source/slang/ast/slang-ast-decl.h) (line 1005) | `ContainerDecl::ownedScope`; the scope contains the generic parameters |
| `CallableDecl` and its subclasses `FuncDecl`, `ConstructorDecl`, `SubscriptDecl`, `AccessorDecl`, `GetterDecl`, `SetterDecl`, `RefAccessorDecl`, `SynthesizedFuncDecl`, `FuncAliasDecl` | [slang-ast-decl.h](../../../../source/slang/ast/slang-ast-decl.h) (line 672 onward; `GetterDecl` line 772, `SetterDecl` line 778, `RefAccessorDecl` line 784, `SynthesizedFuncDecl` line 829; the three accessor kinds are created in `parseAccessorDecl` (`slang-parser.cpp` line 5082), which calls `PushScope` (line 5106), while `SynthesizedFuncDecl` is created by the checker and only inherits the `ownedScope` field; `FuncAliasDecl` line 713) | `ContainerDecl::ownedScope`; the scope contains the parameter decls |
| `PropertyDecl` | [slang-ast-decl.h](../../../../source/slang/ast/slang-ast-decl.h) (line 758) | `ContainerDecl::ownedScope` |
| `SemanticDecl`, `AttributeDecl` | [slang-ast-decl.h](../../../../source/slang/ast/slang-ast-decl.h) (`SemanticDecl` line 792, `AttributeDecl` line 1247; both direct `ContainerDecl` subclasses) | `ContainerDecl::ownedScope` |
| `ScopeDecl` | [slang-ast-decl.h](../../../../source/slang/ast/slang-ast-decl.h) (line 650) | `ContainerDecl::ownedScope`; attached to a `ScopeStmt` |
| `BlockStmt` | [slang-ast-stmt.h](../../../../source/slang/ast/slang-ast-stmt.h) (line 41) | `ScopeStmt::scopeDecl`; when the block has a `{`, `Parser::parseBlockStatement` ([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) line 7661) always pushes a fresh `ScopeDecl` (line 7673); a missing `{` yields an `EmptyStmt` with no scope (lines 7663-7667) |
| `ForStmt`, `UnscopedForStmt` | [slang-ast-stmt.h](../../../../source/slang/ast/slang-ast-stmt.h) (lines 255-270) | `ScopeStmt::scopeDecl`; `Parser::ParseForStatement` ([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) line 8187) assigns `scopeDecl` (line 8212) but only pushes it for the scoped `ForStmt` (line 8214) — the HLSL source language gets an `UnscopedForStmt` that reuses the parent scope (line 8196); the loop body goes through `Parser::parseControlFlowBody` (line 8249), which gives an unbraced body its own scope (see below) |
| `IfStmt` | [slang-ast-stmt.h](../../../../source/slang/ast/slang-ast-stmt.h) (line 118; a `ScopeStmt` subclass since the condition can declare a variable) | `ScopeStmt::scopeDecl`, populated only for HLSL: `Parser::parseIfStatement` ([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) line 8166) calls `maybePushConditionScope` (declared at line 286, defined at line 8148), which creates a `ScopeDecl` and pushes it when `getSourceLanguage()` is `SourceLanguage::HLSL`, and `popConditionScope` (line 8157) pops it after the last branch. In other source languages `scopeDecl` stays null |
| `WhileStmt` | [slang-ast-stmt.h](../../../../source/slang/ast/slang-ast-stmt.h) (lines 276-283) | `ScopeStmt::scopeDecl` (via `LoopStmt` -> `BreakableStmt` -> `ScopeStmt`), populated only for HLSL by the same `maybePushConditionScope` / `popConditionScope` pair that `if` uses (`Parser::ParseWhileStatement`, [slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) lines 8263 and 8267) |
| `DoWhileStmt` | [slang-ast-stmt.h](../../../../source/slang/ast/slang-ast-stmt.h) (lines 285-291) | declares `ScopeStmt::scopeDecl` but never populates it: `Parser::ParseDoWhileStatement` (line 8271) parses the condition with `parseExprConditionClause`, so a declaration there is diagnosed instead of scoped; the body owns a scope through `parseControlFlowBody` |
| `CompileTimeForStmt` | [slang-ast-stmt.h](../../../../source/slang/ast/slang-ast-stmt.h) (line 294) | `ScopeStmt::scopeDecl`; `parseCompileTimeForStmt` ([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp)) assigns it (line 7351) and pushes it with `pushScopeAndSetParent` around the body (lines 7395-7400) |
| `GpuForeachStmt` | [slang-ast-stmt.h](../../../../source/slang/ast/slang-ast-stmt.h) (line 237) | `ScopeStmt::scopeDecl`; `ParseGpuForeachStmt` ([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp)) assigns it (line 7231) and pushes it with `pushScopeAndSetParent` (line 7255) |
| `SwitchStmt`, `TargetSwitchStmt`, `StageSwitchStmt` (`BreakableStmt` subclasses) | [slang-ast-stmt.h](../../../../source/slang/ast/slang-ast-stmt.h) (lines 151-193) | declare `ScopeStmt::scopeDecl`, but the parser does not assign it: `ParseSwitchStmt` ([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) line 7060) gives the body a scoped `BlockStmt` (line 7068), and `parseTargetSwitchStmtImpl` (line 7091) creates a per-case `ScopeDecl` rather than one on the statement |
| `CatchStmt` (catch handler) | [slang-ast-stmt.h](../../../../source/slang/ast/slang-ast-stmt.h) (line 349); a fresh `ScopeDecl` is pushed for each handler in `Parser::ParseDoCatchStatement` ([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) lines 8284 and 8289) | indirect, through the surrounding `ScopeDecl` the parser creates |
| `parseIfLetStatement` (synthetic) | [slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) (line 7815) | two fresh `ScopeDecl`s are pushed (lines 7818 and 7863): the outer one for the `$OptVar` temporary, which the parser attaches as `scopeDecl` of a `BlockStmt` that wraps the whole statement (lines 7921-7926), and `positiveScopeDecl` for the unwrapped variable, which the parser attaches as `scopeDecl` of a `BlockStmt` that wraps the positive branch (lines 7904-7909) |
| `LambdaExpr` (parameter scope) | the parser creates and pushes `lambdaExpr->paramScopeDecl` in `parseLambdaExpr` ([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) lines 9247-9248); `LambdaDecl` itself ([slang-ast-decl.h](../../../../source/slang/ast/slang-ast-decl.h) line 742) is a `StructDecl` and owns a scope as an aggregate | dedicated `ScopeDecl` for the lambda parameter list, owned by the expression, not by `LambdaDecl` |

Several statements do *not* own a fresh scope for their branches or body
even though syntactically they look like they might:

- `IfStmt` and `WhileStmt` own a scope only for the variable that an
  HLSL condition can declare (`if (int x = f()) ...`); outside HLSL,
  `Parser::parseConditionClause` ([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp)
  line 7961) diagnoses such a declaration instead of scoping it. That
  scope holds only the condition variable; each
  branch is parsed by `Parser::parseControlFlowBody` (line 7930, called at
  lines 8175 and 8179 for `if`), and that function creates the scope for
  the body (see below). `if (let x = ...)` is a separate desugaring:
  `Parser::parseIfLetStatement` (line 7815) synthesizes additional
  `ScopeDecl`s for the unwrapped variable.
- `SeqStmt`, `DeclStmt`, and other `Stmt` subclasses that are not
  `ScopeStmt` simply live inside the enclosing scope.

An unbraced body of a control-flow statement gets its own scope.
`Parser::parseControlFlowBody`
([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) line
7930) returns a body that starts with `{` unchanged (it is parsed by
`parseBlockStatement`), and wraps any other body in a `BlockStmt` with a
fresh `ScopeDecl` pushed by `pushScopeAndSetParent` (lines 7951-7957).
`if`, `while`, `do`, `for`, `defer`, `catch` handlers and
`CompileTimeForStmt` all use it (lines 8175, 8266, 8322, 8249, 8378,
8306 and 7398). Consider this example:

```slang
value = i;
if (c) int i = 1;
return i;
```

`Parser::parseVarDeclrStatement` (line 7768) hands the declaration to
`currentScope->containerDecl` (line 7773), and at that point the current
container is the implicit block's `ScopeDecl`, not the enclosing block.
Both reads of `i` therefore bind to the outer `i`, exactly as they do
with `if (c) { int i = 1; }`. The same wrapping applies to an HLSL `for`
loop nested in an unbraced body: in
`for (int i = 0; i < 2; ++i) for (int i = 0; i < 3; ++i) {}`, the inner
initializer belongs to the outer loop's body block, not to the block that
contains the outer loop.

The two switch forms differ in the same way. A plain `switch` gives its
whole body one scoped `BlockStmt` (`ParseSwitchStmt`,
[slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) line
7068), so a local declared under one `case` label is still in scope in
textually later cases of the same `switch`, and out of scope after it.
`__target_switch` and `__stage_switch` instead push and pop a
`ScopeDecl` around *each* case group (`parseTargetSwitchStmtImpl`,
lines 7103 and 7187), so a local declared in one case is not
visible from any other case of the same statement.

The scope holding a lambda's parameter list ends with the expression
that introduced it: `parseLambdaExpr`
([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) line
9262) pushes `paramScopeDecl` before the parameter list (line 9248) and
pops it after the body (line 9286), so a parameter is visible
throughout the body — block form or single-expression form — and
undefined once the expression ends.

```slang
// `applyF` is an `IFunc`-constrained helper; `c` is a local of the
// enclosing function.
int r = applyF((int p) => p * c, 5);
int q = p; // error: undefined identifier 'p'
```

### Parser scope construction

The parser carries the current scope pointer as member fields
([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) lines
132-134 at `source_commit`):

- `Parser::currentScope` (line 134) — scope where new decl definitions
  are inserted.
- `Parser::currentLookupScope` (line 133) — scope where in-parser
  expression lookup starts (kept in sync with `currentScope` via
  `resetLookupScope`, line 162).
- `Parser::outerScope` (line 132) — the initial scope at the start of
  parsing.

Four helper methods push and pop scopes
([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) lines
162-205):

- `PushScope(ContainerDecl*)` (line 166) — calls `pushLookupScope`, then
  writes the new scope into `containerDecl->ownedScope`, replacing any
  scope the container owned before.
- `pushLookupScope(ContainerDecl*)` (line 179) — allocates a new `Scope`,
  links its `parent` to `currentScope`, and makes it current, without
  touching `ownedScope`. When the container is a `NamespaceDecl`, it also
  appends the new scope to `NamespaceDecl::lexicalScopes`.
- `PushScope(Scope*)` (line 190) — makes an already-built scope current;
  it is used to restore a saved scope, for example the function scope
  re-entered before parsing a body (`parseFuncDecl` line 5497) or the
  module's existing `ownedScope` in `Parser::parseSourceFile` (line 6805).
- `pushScopeAndSetParent(ContainerDecl*)` (line 196) — assigns
  `containerDecl->parentDecl = currentScope->containerDecl` and then
  calls `PushScope`.
- `PopScope()` (line 202) — restores `currentScope = currentScope->parent`.

Every push and `PopScope` ends by calling `resetLookupScope()`, so
`currentLookupScope` does not drift from `currentScope` across a push or
pop. `Parser::ParseParameter` (line 8437) is the one place that
deliberately sets `currentLookupScope = currentScope->parent` around the
parameter's type parse (lines 8441-8443), and restores it afterwards.

A representative chain that arises in a Slang file is shown below.
Each box is the `ContainerDecl` referenced by a `Scope::containerDecl`,
and arrows point from a child scope to its `parent`.

```mermaid
flowchart BT
  block["ScopeDecl (BlockStmt body)"]
  func["FuncDecl"]
  generic["GenericDecl (T)"]
  structDecl["StructDecl"]
  ns["NamespaceDecl Foo"]
  moduleDecl["ModuleDecl"]
  block --> func
  func --> generic
  generic --> structDecl
  structDecl --> ns
  ns --> moduleDecl
```

The same parser-call chain that produces this looks roughly like:
`parseNamespaceDecl` (line 4753) -> `parseDeclBody` (line 6769, for the
namespace body) -> `Parser::ParseStruct` (line 6850) -> `parseDeclBody`
(called at line 6916, for the struct body) -> `parseFuncDecl` (line
5472) -> `parseOptGenericDecl` (line 1922) -> `parseBlockStatement`
(line 7661).
The declaration parsers in that chain call `PushScope`
(`parseDeclBody` line 6771, `parseOptGenericDecl` line 1929,
`parseFuncDecl` lines 5483 and 5497), which creates the `Scope`,
parents it to `currentScope`, and stores it in `ownedScope`; those
declarations get their `parentDecl` from the surrounding construction
path. A `ScopeDecl` introduced by a statement, such as the block in
`parseBlockStatement` (line 7673), instead calls `pushScopeAndSetParent`,
which sets `parentDecl` from the current scope's container before
pushing (line 198). A few declaration parsers also use
`pushScopeAndSetParent`, for example the enum body in the `enum` parser
(line 7043). Every path matches its push with a `PopScope` on the way
out.

### Sibling scopes

`Scope::nextSibling` lets one scope chain consult several containers
at the same nesting level. The constructor is the free function
`addSiblingScopeForContainerDecl`, declared at line 1285 of
[slang-ast-decl.h](../../../../source/slang/ast/slang-ast-decl.h) and defined in
[slang-check-expr.cpp](../../../../source/slang/semantic-checking/slang-check-expr.cpp)
(lines 403-410); it takes the destination `Scope*`, allocates a fresh
`Scope`, points it at the secondary `ContainerDecl`, and splices it into
the existing `nextSibling` list of the destination scope directly after
the destination.

Four concrete uses of sibling scopes are visible in the source:

1. **`FileDecl` per source file in a multi-file module.** A module
   that is split across multiple `__include`d files has one
   `ModuleDecl` plus one `FileDecl` per source file. Each `FileDecl`
   is attached to the module's scope as a sibling so that lookup
   inside the module sees the union of all files'
   members — see
   [slang-session.cpp](../../../../source/slang/slang-session.cpp)
   line 2656 and `SemanticsVisitor::importFileDeclIntoScope` in
   [slang-check-decl.cpp](../../../../source/slang/semantic-checking/slang-check-decl.cpp)
   line 19347 (called at lines 19529 and 19650).
2. **Imported modules.** When module B imports module A, the
   checker adds A's scope as a sibling of B's scope so that names
   from A are reachable in B without explicit qualification — see
   `SemanticsVisitor::importModuleIntoScope` in
   [slang-check-decl.cpp](../../../../source/slang/semantic-checking/slang-check-decl.cpp)
   line 19356. Not every scope already on module A's sibling chain gets
   re-exported into B, though. The loop is filtered by
   `isOwnModuleOrIncludedFileScope` (called at line 19393, defined at
   [slang-check-expr.cpp](../../../../source/slang/semantic-checking/slang-check-expr.cpp)
   line 412), which admits only A's own scope and `FileDecl`s whose
   `parentDecl` is A itself. Without that filter, a `using namespace
   Foo;` written in A's primary file, or a module C that A merely
   `import`ed, would arrive on A's `nextSibling` chain and then leak
   into B — making a plain `import` silently transitive. See
   [visibility.md](visibility.md) for the reachability rules this
   upholds.
3. **Reopened and qualified `namespace` declarations.** When the same
   namespace name reappears in the same parent, the parser reuses the
   existing `NamespaceDecl` (`parseNamespaceDecl`,
   [slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) line
   4753) so that further declarations are inserted into the same
   container, but each `{ ... }` body still gets its own `Scope`: the
   body is parsed by `parseDeclBody`, whose `PushScope` goes through
   `pushLookupScope` and appends the scope to
   `NamespaceDecl::lexicalScopes`
   ([slang-ast-decl.h](../../../../source/slang/ast/slang-ast-decl.h) line
   877). `ownedScope` is only the most recent of them. For a qualified
   name such as `namespace A.B` or `namespace A::B`, the parser also
   pushes a scope for each earlier component that the body must see:
   `PushScope` for a parent namespace it just created, and
   `pushLookupScope` for one that already existed (lines 4844 and
   4855). The semantic checker links siblings in
   `SemanticsDeclScopeWiringVisitor::visitNamespaceDecl`
   ([slang-check-decl.cpp](../../../../source/slang/semantic-checking/slang-check-decl.cpp) line 19717): for every other namespace of the
   same name reachable from the parent's scope chain, it calls
   `addSiblingScopeForContainerDecl` (line 19753) once per entry of
   `decl->lexicalScopes`, so code in each body of a reopened namespace
   finds the other namespace's members.
4. **`using` declarations.** `SemanticsDeclScopeWiringVisitor::visitUsingDecl`
   ([slang-check-decl.cpp](../../../../source/slang/semantic-checking/slang-check-decl.cpp)
   line 19653) checks the `using` argument and, for each
   namespace-like (`NamespaceDeclBase`) target it names, runs the local
   lambda `addAllSiblingScopesFromDecl` (line 19676). The lambda walks
   the target's `ownedScope` and its `nextSibling` chain and calls
   `addSiblingScopeForContainerDecl` (line 19683) for each container
   not already on the `using` decl's scope chain, so the namespace's
   members become reachable without qualification.

A three-module shape shows what the filter in use case 2 keeps and what
it drops. Module `C` declares `namespace Foo`; module `A` is

```slang
import C;            // plain import: A does not re-export C
using namespace Foo; // splices Foo onto A's module scope sibling chain
```

and module `B` is `import A;`. `B` sees `A`'s own members and the
members of every file `A` pulls in with `__include`, because those are
the only two shapes `isOwnModuleOrIncludedFileScope` admits. It does
not see `Foo`'s members unqualified — the `using`-spliced
`NamespaceDecl` scope is neither `A` nor a `FileDecl` parented to `A` —
and it does not see `C`, whose scope and whose `FileDecl`s all carry a
`parentDecl` of `C`. Writing `__exported import C;` in `A` is what
makes `C` reachable from `B`: `importModuleIntoScope` recurses into
nested `import`s that carry the `ExportedModifier`
([slang-check-decl.cpp](../../../../source/slang/semantic-checking/slang-check-decl.cpp)
lines 19401-19407).

When two scopes on the same sibling chain supply the same name, neither
wins by position. `_lookUpInScopes`
([slang-lookup.cpp](../../../../source/slang/semantic-checking/slang-lookup.cpp) line
831) walks every `nextSibling` link (line 852) before it considers
stopping, so a hit in one sibling does not preclude a hit in another
and both declarations land in one `LookupResult`. The one sibling it
skips is a repeated `FileDecl`: it remembers the first `FileDecl` it
encounters (`thisFileDecl`, line 845) and skips any later link that
refers to that same declaration (lines 865-872); this is not a visited
set over every file. Overloadable declarations then
form an overload set that overload resolution ranks; anything else
remains an `OverloadedExpr` whose use site is reported as
`Diagnostics::AmbiguousReference` by
`SemanticsVisitor::diagnoseAmbiguousReference`
([slang-check-expr.cpp](../../../../source/slang/semantic-checking/slang-check-expr.cpp)
line 1630). See [lookup.md](lookup.md) for the refinement steps that
run before that point.

### Implicit scopes

A few intermediate scopes have no direct surface-syntax representation
but are still created at parse time:

- **Generic parameter list.** `parseOptGenericDecl`
  ([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) line
  1922) creates a `GenericDecl` and pushes its scope *before* parsing
  the inner decl. The generic parameters live in the `GenericDecl`'s
  scope; the inner decl's own scope is its child.
- **Extension body.** `ExtensionDecl` owns its own scope, but the
  members of the type it extends are *not* in the extension's scope
  chain; they are reached through member lookup at check time.
- **Interface requirement list.** `InterfaceDecl` owns a single scope
  for its requirements; the default-impl bodies parse against a
  derived `InterfaceDefaultImplDecl` ([slang-ast-decl.h line
  1020](../../../../source/slang/ast/slang-ast-decl.h)) that is itself a
  `GenericDecl` subclass and thus has its own scope. An associated
  type's constraint clause does *not* go into the
  `AssocTypeDecl`'s own scope: when `parseAssocType`
  ([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) line
  4615) sees that the current scope's `containerDecl` is an
  `InterfaceDecl`, it sets `constraintTarget` to the *enclosing
  interface* so each `GenericTypeConstraintDecl`
  ([slang-ast-decl.h line 1055](../../../../source/slang/ast/slang-ast-decl.h))
  produced by `associatedtype A : IBar` or `associatedtype A where A : IBar`
  becomes a sibling member of the associated type. The dedicated
  `__constraint` keyword (`parseInterfaceConstraintDecl`,
  [slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) line
  4657) inserts a `GenericTypeConstraintDecl` directly into the
  interface scope the same way. All three surface forms therefore land
  in one scope as parallel requirement members.
- **`if (let x = ...)` desugaring.** `parseIfLetStatement`
  ([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) line
  7815) creates `ScopeDecl`s for the temporary `$OptVar` binding (line
  7818) and for the user-visible unwrapped variable inside the positive
  branch (line 7863).

### Scope walking order during lookup

Lookup walks the chain in a fixed order, defined by the lookup entry
points (see [lookup.md](lookup.md)):

1. Visit `currentScope` itself: its `containerDecl`'s direct members.
2. Walk `currentScope->nextSibling` until null, repeating step 1 for
   each sibling.
3. Move to `currentScope->parent` and repeat from step 1.
4. Stop when the parent chain reaches `nullptr`, or earlier: once a
   level (a scope plus its siblings) has produced a result that is not
   overloaded and not of an overloadable kind, `_lookUpInScopes` does
   not go on to the parent
   ([slang-lookup.cpp](../../../../source/slang/semantic-checking/slang-lookup.cpp) lines
   1031-1043). Completion lookups always continue.

The same `parent`-then-`nextSibling` traversal is reused outside the
main lookup path by `findClosestInScopeName` in
[slang-check-expr.cpp](../../../../source/slang/semantic-checking/slang-check-expr.cpp)
(line 5567): when a `VarExpr` fails to resolve, the checker walks the
scope chain (skipping the core module so its thousands of builtins do
not produce spurious matches) looking for a sufficiently close
edit-distance spelling and attaches a "did you mean" suggestion to the
`Diagnostics::UndefinedIdentifier` diagnostic (line 5726).

The detailed lookup algorithm — masks, inheritance walks,
transparent-member injection, deduplication — lives in
[lookup.md](lookup.md). This page only states the order in which scopes
are consulted.

## Edge cases and failure modes

- **Empty block scope.** A `BlockStmt` whose body contains zero
  declarations still has a fresh `ScopeDecl`: the parser pushes one
  unconditionally (line 7673) and gives the empty block an `EmptyStmt`
  ([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) lines
  7749-7752), so the scope exists whether or not anything is declared
  in it. The per-decl `Decl::hiddenFromLookup` flag
  ([slang-ast-base.h](../../../../source/slang/ast/slang-ast-base.h) line
  803) is a separate mechanism that only engages for blocks that do
  contain local variables: `SemanticsStmtVisitor::visitBlockStmt`
  ([slang-check-stmt.cpp](../../../../source/slang/semantic-checking/slang-check-stmt.cpp)
  line 95) sets it on every local variable (`isLocalVar`) among the direct
  members of the block's `scopeDecl` (lines 121-123), which also covers an
  HLSL `for` initializer variable nested under another statement, such as
  `int x = i; for (int i = 0; i < 2; ++i) {}`. The flag is cleared as the checker walks
  past each `DeclStmt`, in `checkDeclAtDeclarationPoint` (line 75, the
  clear at line 87); the lookup-side check is in
  [slang-lookup.cpp](../../../../source/slang/semantic-checking/slang-lookup.cpp) line 178.
- **`UnscopedForStmt`.** When the source language is HLSL,
  `Parser::ParseForStatement`
  ([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) line
  8187) creates an `UnscopedForStmt` and *skips* the
  `pushScopeAndSetParent` call (line 8214), so the `for` loop's initialization
  variable leaks into the surrounding scope as HLSL semantics demand.
  Because successive HLSL loops may therefore declare the same name in one
  scope, the parser marks each initializer variable with
  `HLSLForLoopInitializerAttribute`
  ([slang-ast-modifier.h](../../../../source/slang/ast/slang-ast-modifier.h)
  line 952) through `addHLSLForLoopInitializerAttributeIfNeeded` (line 6136,
  called from `CompleteDecl` at line 6297); `ParseForStatement` records the
  container to which the initializer's variables belong in
  `Parser::hlslForLoopInitializerContainer` (lines 8223-8226).
  `isHLSLForLoopInitializerRedeclaration`
  ([slang-check-decl.cpp](../../../../source/slang/semantic-checking/slang-check-decl.cpp)
  line 15344) lets `checkRedeclaration` accept the repeated name, and
  `_lookUpDirectAndTransparentMembers`
  ([slang-lookup.cpp](../../../../source/slang/semantic-checking/slang-lookup.cpp)
  lines 228-257) omits the older local once it has found a visible
  initializer variable; see [lookup.md](lookup.md).
- **Multiple `namespace Foo {}` bodies.** `parseNamespaceDecl`
  ([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) line
  4753) reuses the first `NamespaceDecl` it finds in the parent, so
  all subsequent declarations parse into the same `ContainerDecl`, but
  each body has a separate `Scope`. `NamespaceDecl::ownedScope` is the
  most recent one only; `NamespaceDecl::lexicalScopes` lists all of
  them, and `visitNamespaceDecl` attaches the other namespaces of the
  same name to every entry. Lookup still has to walk sibling-linked
  `NamespaceDecl`s across modules; that is what
  `addSiblingScopeForContainerDecl` is for.
- **`GenericDecl` parameter scope vs inner-decl scope.** A reference
  to a generic type parameter `T` inside the inner decl resolves
  through the inner scope's `parent`, which is the `GenericDecl`'s
  scope. A sibling of the outer decl that mentions `T` cannot reach
  it — its scope chain does not pass through the `GenericDecl`.
- **`__constraint` subject must not be `This`.** A
  `GenericTypeConstraintDecl` is only allowed as a child of an
  `InterfaceDecl` (or of a `GenericDecl`); `isDeclAllowed`
  ([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) line
  5749) enforces the placement, and its `StructDecl` / `ClassDecl` /
  `EnumDecl` arm does not list `GenericTypeConstraintDecl`, so

  ```slang
  struct S { __constraint int : IBar; }
  ```

  is rejected with `E30102` (`decl-not-allowed`,
  *"GenericTypeConstraintDecl is not allowed here."*) — note that this
  is the *placement* rule, separate from the subject rule below, which
  applies only once the decl is somewhere it is allowed. When the
  relocated decl lands
  in the interface scope, the header visitor
  `SemanticsDeclHeaderVisitor::visitGenericTypeConstraintDecl`
  ([slang-check-decl.cpp](../../../../source/slang/semantic-checking/slang-check-decl.cpp)
  line 5132) further rejects a `__constraint` whose subject resolves to
  the bare `This` type — that is the role of the inheritance clause —
  diagnosing `Diagnostics::ConstraintSubjectCannotBeThisType`
  ([slang-check-decl.cpp](../../../../source/slang/semantic-checking/slang-check-decl.cpp)
  line 5150) and replacing the subject with the error type. Constraints
  on associated types (e.g. `This.A : IBar`) are permitted.
- **`ExtensionDecl` members are not in the extension's scope chain.**
  Lookup *into* a type that has an active extension must walk the
  extension's members explicitly; the extension scope is not
  configured as a sibling of the extended type's scope. The relevant
  helper is in [slang-lookup.cpp](../../../../source/slang/semantic-checking/slang-lookup.cpp)
  and is documented in [lookup.md](lookup.md).
- **`UsingDecl`.** A `using` declaration ([slang-ast-decl.h line
  937](../../../../source/slang/ast/slang-ast-decl.h)) captures
  `parser->currentScope` at parse time (see `parseUsingDecl` in
  [slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) line
  4884). The injection into the surrounding scope happens at check
  time, not at parse time:
  `SemanticsDeclScopeWiringVisitor::visitUsingDecl`
  ([slang-check-decl.cpp](../../../../source/slang/semantic-checking/slang-check-decl.cpp)
  line 19653) adds the scopes of each named namespace/module as sibling
  scopes via `addSiblingScopeForContainerDecl`. If the argument does not resolve
  to any namespace-like entity, no sibling is added and the checker
  diagnoses `Diagnostics::ExpectedANamespace`
  ([slang-check-decl.cpp](../../../../source/slang/semantic-checking/slang-check-decl.cpp)
  line 19712). The destination is always the scope captured at parse
  time — `parseUsingDecl` stores `parser->currentScope` in `decl->scope`
  ([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) line
  4893) and checking passes that same pointer unchanged — so what
  checking changes is that scope's `nextSibling` chain, not the scope
  the names land in.
- **`UnparsedStmt` and deferred body parsing.** The parser has two
  stages, `ParsingStage::Decl` and `ParsingStage::Body`
  ([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) lines
  85-89, field at line 108); `parseSourceFile` runs the `Decl` stage
  (line 10882) and `parseUnparsedStmt` the `Body` stage (line 10853).
  `parseOptBody` (line 2355) does not read the stage: when a declaration
  body starts with `{`, it records the body as an `UnparsedStmt` (created
  at line 2381) holding the tokens, and that `UnparsedStmt` captures both
  `currentScope` and `outerScope` (lines 2382-2383; it also records
  `sourceLanguage` at line 2384;
  [slang-ast-stmt.h](../../../../source/slang/ast/slang-ast-stmt.h) lines
  54-62). The checker later calls `SemanticsVisitor::maybeParseStmt`
  ([slang-check-decl.cpp](../../../../source/slang/semantic-checking/slang-check-decl.cpp)
  line 16199), which passes the two captured pointers, together with the
  captured `sourceLanguage` (so that the HLSL-specific scoping rules above
  still apply when the body is parsed late), to
  `parseUnparsedStmt` ([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp)
  line 10842); that function sets `currentScope` and `currentLookupScope`
  to the captured `currentScope` (line 10866) and calls
  `parseBlockStatement`, so a deferred body resolves names against the
  scope chain that was live at its declaration site rather than wherever
  the deferred parse happens to be driven from. This is why the captured
  scopes must be stored on the statement instead of being recomputed.
  The stage also matters to local declarations: in the `Body` stage with
  a semantics visitor present, parsed local decls are marked
  `DeclCheckState::ReadyForParserLookup` so parser-time lookup can find
  them (line 6299).
- **Synthesized constraint decls in an interface scope.** Besides the
  three parsed forms above, `FuncConstraintDecl`
  ([slang-ast-decl.h](../../../../source/slang/ast/slang-ast-decl.h) line
  1113) — a `GenericTypeConstraintDecl` subclass — also lands in an
  interface or generic scope as a requirement member, but it is
  created by `SemanticsDeclHeaderVisitor::synthesizeDifferentiabilityRequirements`
  ([slang-check-decl.cpp](../../../../source/slang/semantic-checking/slang-check-decl.cpp)
  lines 16759 and 17118) during header checking, so it has no parser path and no
  scope of its own.
- **Empty parser scope.** Pushing a `Scope` whose `containerDecl`
  is null is not supported. `Parser::PushScope` requires the
  `ContainerDecl*` overload to allocate one; the bare-`Scope*`
  overload (line 190) exists only for restoring a pre-built scope.

## See also

- [lookup.md](lookup.md) — the lookup algorithm that walks the
  scope chain.
- [visibility.md](visibility.md) — the visibility filter that runs
  on top of lookup.
- [overload-resolution.md](overload-resolution.md) — overload
  ranking that consumes filtered lookup results.
- [../ast-reference/base.md](../ast-reference/base.md) — the
  reference for `NodeBase`, `Decl`, `Scope`, and other base types.
- [../ast-reference/declarations.md](../ast-reference/declarations.md)
  — per-class reference for every `Decl` subclass.
- [../ast-reference/statements.md](../ast-reference/statements.md)
  — per-class reference for every `Stmt` subclass.
- [../pipeline/02-parse-ast.md](../pipeline/02-parse-ast.md) — the
  parsing-stage overview that drives scope construction.
- [../glossary.md](../glossary.md) — glossary entries for
  `scope`, `decl-ref`, `lookup result`, `name resolution`.
