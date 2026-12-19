---
generated: true
model: claude-sonnet-5-5
generated_at: 2026-12-14T23:30:00Z
source_commit: c952aaa8327db8c55b9718e82f5434a6d52d9248
watched_paths_digest: 910c6dabfaf561c25a185977fff373a348632b77a4cdecfce2cdf0eac5e110ca
warning: "Auto-generated. May drift from source. Do not edit by hand."
---

# Parse and AST Construction

This document covers the parsing stage: turning the flat token list
produced by [01-lex-preprocess.md](01-lex-preprocess.md) into a
strongly-typed AST. The intended reader is a developer adding new
syntax, modifying an AST node, or debugging a parse error.

## Inputs and outputs

- **Input**: a `TokenSpan` plus a `TranslationUnitRequest`,
  `Scope*` for the outer environment, and a `ContainerDecl*` parent
  (the receiving namespace / module decl). Entry point declared in
  [slang-parser.h](../../../../source/slang/parser/slang-parser.h):

  ```cpp
  void parseSourceFile(
      ASTBuilder* astBuilder,
      TranslationUnitRequest* translationUnit,
      SourceLanguage sourceLanguage,
      TokenSpan const& tokens,
      DiagnosticSink* sink,
      Scope* outerScope,
      ContainerDecl* parentDecl);
  ```

- **Output**: AST nodes attached to `parentDecl`, allocated through
  the `ASTBuilder` passed in. Function and method bodies are still
  unparsed at this stage — see "Two-stage parsing" below.

## Parser

Implemented in
[slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp). The design
is a recursive-descent parser. Because tokens are pre-collected into a
flat list (see [01-lex-preprocess.md](01-lex-preprocess.md)), the
parser can use arbitrary lookahead, although it rarely looks ahead more
than one token.

The token stream is consumed through `TokenReader`
([slang-lexer.h](../../../../source/compiler-core/slang-lexer.h)), which
exposes `peekToken`, `peekTokenType`, `peekLoc`, `advanceToken`, a typed
`advanceIf<T>` (for example `advanceIf<SemicolonToken>()`),
`replaceLookaheadToken`, plus `ParsingCursor` save / restore for
backtracking. Tokens are the `Token` values of
[slang-token.h](../../../../source/compiler-core/slang-token.h), read through
`getLogicalSpelling` and `getName` (see
[01-lex-preprocess.md](01-lex-preprocess.md)). A token that the parser
synthesizes, such as a scoped identifier or the end-of-file marker of a
captured body, comes from the `TokenPool` that `ASTBuilder::getTokenPool`
returns, so it lives as long as the AST. For `Outer<Inner<2>>` the parser
replaces the `>>` lookahead with the second `>` from
`TokenPool::splitRightShift` after it consumes the first.

### Two-stage parsing

Slang parses in two stages:

1. **Decl-parse stage.** Top-level declarations are parsed normally,
   but when the parser reaches a `{ ... }` function body it does not
   recurse into it; instead, `parseOptBody`
   ([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) line
   2355) tracks brace nesting and copies the enclosed tokens into an
   `UnparsedStmt` AST node, which also records the scopes the body was
   written in (`currentScope`, `outerScope`).
2. **Body-parse stage.** When semantic checking encounters an
   `UnparsedStmt`, it spawns a new `Parser` initialized in body mode
   and re-parses those tokens with a back-pointer to the
   `SemanticsVisitor`. The auxiliary entry point declared in
   [slang-parser.h](../../../../source/slang/parser/slang-parser.h) is:

   ```cpp
   Stmt* parseUnparsedStmt(
       ASTBuilder* astBuilder,
       SemanticsVisitor* semantics,
       TranslationUnitRequest* translationUnit,
       SourceLanguage sourceLanguage,
       TokenSpan const& tokens,
       DiagnosticSink* sink,
       Scope* currentScope,
       Scope* outerScope);
   ```

The two entry points differ mainly in the `ParsingStage` they record in
the parser's `ParserOptions`: `parseSourceFile` selects
`ParsingStage::Decl`, `parseUnparsedStmt` selects `ParsingStage::Body`.
Code that must behave differently between the two stages consults
`Parser::getStage()`.

This two-stage scheme exists primarily to disambiguate `<` between a
generic argument list and a less-than comparison: at body-parse time
`tryParseGenericApp`
([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) lines
3132-3260) can hand the expression before the `<` to the checker's
`CheckTerm` and act on what it names. The test is wider than "is this
a generic": a base that resolves to a `GenericDecl`, to a
`FunctionDeclBase`, *or* to an `AggTypeDeclBase` all commit to the
generic reading, because a function or type name can never legally
precede a `<` in a comparison and the generic reading yields the
better diagnostic; an overloaded base commits if any candidate is one
of those three. Calling a member on an interface value makes the checker
open the value into a temporary, so the checked base can come wrapped in
`LetExpr` bindings; the parser looks through them with
`SemanticsContext::ExprLocalScope::skipBindings` to classify the member, and
it reuses the checked expression (bindings included) as the new base for a
`MemberExpr`, so the opened temporary stays attached. A base whose checked type is a `DeclRefType` (a value such as the
swizzle `uv.y`) or that resolves to anything else — an ordinary
variable, say — forces the comparison reading. The historical narrative is in
[../../../design/parsing.md](../../../design/parsing.md).

### Syntax-as-declaration

Slang treats most "keywords" not as lexer-level reserved words but as
identifiers bound to syntax in the active environment. The parser keeps
a `SyntaxParseInfo` table that maps keyword names to parse callbacks;
the type and its accessor are declared in
[slang-parser.h](../../../../source/slang/parser/slang-parser.h) (lines 45-53):

```cpp
struct SyntaxParseInfo
{
    const char* keywordName;
    SyntaxParseCallback callback;
    SyntaxClass<NodeBase> classInfo;
};

ConstArrayView<SyntaxParseInfo> getSyntaxParseInfos();
```

The table itself is the static array `g_parseSyntaxEntries[]` in
[slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) (line
11591), whose rows are built by the small helpers `_makeParseDecl`,
`_makeParseModifier`, and `_makeParseExpr` (lines 11554-11589);
`getSyntaxParseInfos()` (line 11764) hands the array out as a
`ConstArrayView`.

When the parser sees an identifier it looks it up in the active scope
chain (`tryLookUpSyntaxDecl`, line 1226); if the lookup yields a
`SyntaxDecl` registered through this table, `tryParseUsingSyntaxDecl`
(line 1313) invokes the associated callback. That is the first thing
`ParseDeclWithModifiers` (line 6313) tries for an identifier-initial
declaration, and the same mechanism dispatches modifier keywords from
`ParseModifiers` (line 1340). Most language modifier keywords are
populated this way at startup (`populateBaseLanguageModule`, line
11769) and the core module's `*.meta.slang` files contribute additional
entries. The inventory of keywords is in
[../syntax-reference/keywords-and-builtins.md](../syntax-reference/keywords-and-builtins.md).

The practical consequence: adding a new modifier keyword in Slang is
typically a matter of registering it in the syntax table, not of
touching the lexer or parser core.

### Other declaration-parsing details

- `DeclGroupBuilder` (line 2973) completes each declarator of a
  multi-declarator declaration as it joins the `DeclGroup`, so later
  declarators see it, as in `int j = buf[0], k = j < 2;`.
- An HLSL `class` is parsed with the struct grammar into an
  `HLSLClassDecl`; Slang `class` produces a `ClassDecl`.
- `parseDeinitDecl` (line 5040) parses `__deinit { ... }` into a `DeinitDecl`
  ([slang-ast-decl.h](../../../../source/slang/ast/slang-ast-decl.h)), a
  `FuncDecl` named `$deinit` that user code cannot spell. A parameter list
  after `__deinit` is diagnosed and skipped, and the body is required.
- `parseOptionalCppStyleTrailingReceiverParamConstModifier` (line 2471)
  attaches `CppStyleTrailingReceiverParamConstModifier` for `int f() const`.
- With extended HLSL backwards compatibility enabled,
  `createUniformParameterShadowVarIfNeeded` (line 6057) pairs a mutable
  global uniform parameter with a `UniformParameterShadowVarDecl`.

### Angle-bracket annotations

Two independent places discard a `< ... >` clause without interpreting
any of it. Both are inherited from legacy D3D effect syntax, and both
throw the clause away entirely — nothing inside the angle brackets
reaches the AST.

The *declarator-level* skip, in `parseDirectAbstractDeclarator`
([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) lines
2783-2826), is opt-in: it runs only when
`ParserOptions::enableEffectAnnotations` is set, which
`-enable-effect-annotations` does (lines 10854 and 10883, one per parse
entry point). Because a `<` after a
declarator is otherwise a generic argument list, it disambiguates
first — `<let` and a `< X :` prefix are still generic argument lists —
and otherwise scans ahead on a scratch `TokenReader` for a `;` before
the next `>`. Finding one identifies the clause as an annotation, so
the parser commits the scratch reader and reads the `>`; finding none
leaves the tokens for the generic-argument path.

The *semantic-level* skip, in `_parseOptSemantics` (lines 4277-4290),
is unconditional. After a semantic such as `: SV_Position`, a
following `<` is always treated as an annotation: every token up to
the next `>` is advanced past, with no flag and no disambiguation.

The two forms look like this. The declarator-level one needs the flag:

```slang
// requires -enable-effect-annotations
Texture2D tex <string uiName = "Tex"; int uiOrder = 3;>;
```

The semantic-level one does not, because a `<` after a semantic can
only be an annotation:

```slang
struct VSOut { float4 pos : SV_Position <string ann = "hello";>; };
```

The `;` inside the angle brackets is what distinguishes the first from
a generic argument list, and it is also what makes the without-flag
failure confusing. Drop `-enable-effect-annotations` and the
declarator-level clause is never recognized as an annotation at all:
the `<` falls through to the generic-argument reading, and the first
`;` inside it is reported as an unexpected token —
`Diagnostics::UnexpectedTokenExpectedTokenType` (E20001, *unexpected
';', expected '>'*) — rather than anything that mentions annotations
being disabled.

### Control-flow bodies and condition clauses

`parseControlFlowBody` (line 7930) parses the body of `if`, loops, `defer`,
and `catch`. A body that starts with `{` goes to `ParseStatement`; any other
statement is wrapped in a `BlockStmt` with its own `ScopeDecl`, so
`if (c) int i = 1;` declares `i` in the body's scope, as the braced form
does. The wrapper records the next token's location as `closingSourceLoc`
for language-server AST searches.

`IfStmt` and `WhileStmt` hold a `ConditionClause`
([slang-ast-stmt.h](../../../../source/slang/ast/slang-ast-stmt.h)).
`Parser::parseConditionClause` (line 7961) returns an `ExprConditionClause`
or, for HLSL only, a `DeclConditionClause` that declares one variable, as in
`if (int x = f())`. `doesConditionStartWithDeclaration` decides between the
two: it scans to the closing `)` for `=` or adjacent names, then runs
lookahead parsers from `makeConditionLookaheadParser`, first for the
declaration prefix and then for an expression, so that
`if (getBuffer(i)[0] = 1, i > 0)` stays an expression. Outside HLSL a
declaration-shaped condition draws `VariableDeclarationNotAllowedAsCondition`.
`maybePushConditionScope` gives an HLSL `if` or `while` a `ScopeDecl` for the
condition variable, and `DoWhileStmt` keeps an `ExprConditionClause`. In an
HLSL `for` initializer, each variable gets an `HLSLForLoopInitializerAttribute`
([slang-ast-modifier.h](../../../../source/slang/ast/slang-ast-modifier.h)),
which lets checking shadow an earlier local.

### Generic depth and `>`

While the parser reads a generic parameter or argument list it increments
`Parser::genericDepth`. At a positive depth `GetOpLevel` returns `Invalid`
for `>`, `>=`, and `>>`, so infix parsing stops and the generic parser
consumes the token as the closer. `ScopedGenericDepthReset` (line 369) resets
the depth inside `()`, `[]`, and `{}` and restores it on exit, so the `>` in
`F<values[a > b]>` is a comparison. Bracket suffixes, parenthesized
expressions, postfix calls and subscripts, intrinsic expression parsers,
lambda parameter clauses and braced bodies, and `parseSPIRVAsmExpr` use it.

### Error recovery

When the parser hits an unexpected token, `Unexpected`
([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) lines
440-488) emits a diagnostic through the `DiagnosticSink` (see
[../cross-cutting/diagnostics.md](../cross-cutting/diagnostics.md)) and
sets `Parser::isRecovering`. That flag is what suppresses a cascade:
while it is set no further "unexpected token" diagnostic is reported,
and it is cleared as soon as a token the parser was waiting for turns
up. The `TokenType` overload also remembers `lastErrorLoc` and reports
at most once per source location.

Resynchronization is done by `TryRecover` (line 593), which takes a
*recover-before* set (tokens to stop in front of, leaving them
unconsumed) and a *recover-after* set (tokens to consume and then
continue past). The default strategy used inside `{ ... }` blocks
(line 738) is recover-before `}` and recover-after `;`. Skipping is
done a *balanced group* at a time by `SkipBalancedToken` (line 491), so
a bracketed or braced region is stepped over whole rather than
token-by-token, and `TryRecover` refuses to skip past a closing token
(`)`, `]`, `}`, end-of-file — see `IsClosingToken`, line 530) unless a
closing token is itself what it is looking for. The AST is built
best-effort even after errors so that downstream tools can still operate
on a partial tree.

That block strategy is the *only* place a recover-after set is used.
Every other recovery site goes through `TryRecoverBefore` (line 731),
which takes a single recover-before token and no recover-after set.
It has two callers:

- `Parser::readTokenImpl` (line 745) recovers before whatever token it was
  expecting (a separator included) — but only once `isRecovering` is already set, or when the
  expected token is a `}` / `)` / `]` read through `ReadMatchingToken`.
  A first unexpected token in a `ReadToken` call is reported and left
  in place; a counter (`kMaxTokenPeekCount`, 64) bounds repeated
  peeks of one token so a loop around `ReadToken` still advances.
  The identifier overload `ReadToken(const char*)` (line 547) does not
  use it: it skips balanced tokens until the identifier or a closing token.
- `AdvanceIfMatch` (line 916), which drives every `( ... )`,
  `[ ... ]`, `{ ... }` and file-scope list, recovers before that
  region's closing token. If the next token is instead in the region's
  *bail* set — `}` or end-of-file for `( ... )` and `[ ... ]`,
  end-of-file alone for `{ ... }` and file scope
  (`kMatchedTokenInfos`, line 894) — it abandons the search and lets
  the enclosing construct close instead.

So a parameter list, initializer list, and declaration position
do not have recovery sets of their own: they inherit the closing
token of whichever matched region encloses them.

## AST data model

The AST is a strongly-typed C++ class hierarchy rooted at `NodeBase`,
declared in
[slang-ast-base.h](../../../../source/slang/ast/slang-ast-base.h):

```cpp
FIDDLE(abstract)
class NodeBase
{
    FIDDLE(...)
    // ...
    ASTNodeType astNodeType = ASTNodeType(-1);
    ASTBuilder* getASTBuilder();
};
```

The `FIDDLE(...)` macro instances are processed by the build-time
`slang-fiddle` tool, which generates the matching definitions under
`build/source/slang/fiddle/` (e.g.
`slang-ast-base.h.fiddle`). The generated code provides the visitor
dispatch table, the `SyntaxClass` reflection metadata used by `as<T>`
casts, and serialization support. **Do not edit the generated files;
edit the FIDDLE-marked source.**

### The major node families

The *base* class of every family is declared alongside `NodeBase` in
[slang-ast-base.h](../../../../source/slang/ast/slang-ast-base.h); each
family's *concrete* subclasses then live in their own `slang-ast-*.h`
header ([../architecture/module-map.md](../architecture/module-map.md)
lists them all):

- `Decl` — declarations (base at
  [slang-ast-base.h](../../../../source/slang/ast/slang-ast-base.h) line
  763). Concrete and intermediate declaration classes are in
  [slang-ast-decl.h](../../../../source/slang/ast/slang-ast-decl.h):
  `ContainerDecl`, `FunctionDeclBase`, `VarDecl`, `AggTypeDecl`,
  `SimpleTypeDecl`, `GenericDecl`, `ExtensionDecl`, `InterfaceDecl`,
  `SyntaxDecl`, ...
- `Expr` — expressions (base at line 815); subclasses in
  [slang-ast-expr.h](../../../../source/slang/ast/slang-ast-expr.h).
- `Stmt` — statements (base at line 825); subclasses in
  [slang-ast-stmt.h](../../../../source/slang/ast/slang-ast-stmt.h),
  including `UnparsedStmt` for the deferred-body case described above.
- `Type` — types (base at line 569; note that `Type` derives from
  `Val`, so a type *is* a compile-time value); subclasses in
  [slang-ast-type.h](../../../../source/slang/ast/slang-ast-type.h).
- `Modifier` — qualifiers / attributes attached to decls (base at line
  707); subclasses in
  [slang-ast-modifier.h](../../../../source/slang/ast/slang-ast-modifier.h).
- `Val` — compile-time values used by generics (base at line 380), with
  concrete value subclasses in
  [slang-ast-val.h](../../../../source/slang/ast/slang-ast-val.h). Its
  user-level surface is a generic *value* argument: the `3` in
  `vector<float, 3>` is the `IntVal` that
  `VectorExpressionType::getElementCount` returns, and the `4` in
  `int a[4]` is the one `ArrayExpressionType::getElementCount` returns
  ([slang-ast-type.h](../../../../source/slang/ast/slang-ast-type.h) lines
  849 and 685).

In a freshly-parsed AST, both types and expressions use `Expr`
representation (since at parse time `A(B)` could resolve to a function
call or a type construction); the semantic checker
([03-semantic-check.md](03-semantic-check.md)) is what re-classifies
them. The checker may also rewrite a parsed node into a more
specialized one: for example, an `InvokeExpr` whose callee is a builtin
arithmetic / comparison / bitwise / shift / unary operator over builtin
scalar, vector, or matrix operands (or operands whose element type is a
generic parameter constrained to a sealed builtin marker interface) is
converted to a
`BuiltinOperatorExpr`
([slang-ast-expr.h](../../../../source/slang/ast/slang-ast-expr.h)) by
`convertToBuiltinArithmeticOp`
([slang-check-expr.cpp](../../../../source/slang/semantic-checking/slang-check-expr.cpp)),
which records the resolved `BuiltinOperationKind` so the operator-name →
kind mapping happens exactly once instead of being re-parsed by each
consumer (constant folding, IR lowering, for-loop trip-count
inference). This node is synthesized during checking, not produced by
the parser.

AST node casts use the templated `as<T>` helpers in
[slang-ast-base.h](../../../../source/slang/ast/slang-ast-base.h):

```cpp
template<typename T>
T* as(NodeBase* node);
```

These dispatch on the FIDDLE-generated `SyntaxClass` metadata rather
than C++ RTTI.

### `ASTBuilder`

[slang-ast-builder.h](../../../../source/slang/ast/slang-ast-builder.h) /
[slang-ast-builder.cpp](../../../../source/slang/ast/slang-ast-builder.cpp).

`ASTBuilder` owns:

- Allocation. AST nodes are arena-allocated through the builder so
  that lifetime tracks the owning module / session.
- Hash-consing of types. Two structurally-identical types are
  represented by the same `Type*` pointer; the builder maintains the
  hash-cons table.

The split is visible in the API. `ASTBuilder::create<T>()` allocates a
fresh node and is what the parser calls for declarations, expressions,
and statements; a `Val` type fails to compile there, rejected by a
`static_assert`. Anything in the `Val` /
`DeclRef` world instead goes through `getOrCreate<T>()`, which keys the
node on its operands in the `m_cachedNodes` dictionary and returns the
existing node on a hit. Some of the typed wrappers around
`getOrCreate` also canonicalize before interning, so that one logical
value has one representation: `getTypeCastIntVal` unwraps a nested
`TypeCastIntVal`, tries to constant-fold the cast, and drops the cast
entirely when the operand already has the target type, rather than
always producing a fresh `TypeCastIntVal` wrapper.

Interning is visible from Slang source as type identity. The core
module declares `typedef vector<float,3> float3;`, emitted by the
scalar-type loop in
[core.meta.slang](../../../../source/slang/core.meta.slang) (lines
2691-2698), and and both spellings have the same canonical type (`getNamedType`
interns a separate `NamedExpressionType` wrapper; `getCanonicalType()`
resolves it), so `int probe(float3 v)` and
`int probe(vector<float, 3> v)` are one signature: a redeclaration, not
an overload.

## Generics ambiguity

A bare `<` after an identifier is syntactically ambiguous: it can
start a generic argument list (`foo<T>`) or be the less-than
operator (`foo < bar`). `tryParseGenericApp` resolves it by
speculating on a *copy* of the `Parser` (with a throwaway
`DiagnosticSink`), so the real token reader never moves; only if the
speculative parse is error-free and the token that follows the closing
`>` is in the generic-application FOLLOW set — `::`, `.`, `(`, `)`,
`[`, `]`, `:`, `,`, `?`, `;`, `==`, `!=`, `>`, `>>`, or end-of-file
([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) lines
3237-3260), the same list given in
[grammar.md's `<` disambiguation section](../syntax-reference/grammar.md#-disambiguation)
— does it reparse the generic application on the real parser.
Otherwise the `<` is still unread and ordinary infix parsing takes
over — there is no single-token lookahead heuristic that suffices in
all cases. Generic *declarations* are unambiguous because declaration
context tells the parser that `<` opens a parameter list: both a
keyword-led declaration (`func`, `struct`, `interface`, …) and a
C-style function declarator such as `float f<T>(T x)`, where the `<`
after the declarator is itself what selects the function branch, end
up introducing a `GenericDecl`. The parser collects the parameters
into a `GenericDecl` and continues with the inner declaration.

An optional `where` clause may follow the parameter list to attach
type constraints. Parsing only records the syntactic form; constraint
solving and substitution happen during checking
([slang-check-constraint.cpp](../../../../source/slang/semantic-checking/slang-check-constraint.cpp))
and IR specialization (see
[05-ir-passes.md](05-ir-passes.md)).

Constraints are parsed by `parseOptionalGenericConstraints` (the
inheritance-clause form, `: Base1, Base2`) and
`maybeParseGenericConstraints` (the `where` form), both in
[slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp). Each
produces `GenericTypeConstraintDecl` members
([slang-ast-decl.h](../../../../source/slang/ast/slang-ast-decl.h)). For a
generic, those constraint decls are siblings of the parameters under
the enclosing `GenericDecl`. `parseOptionalGenericConstraints` takes an
optional `constraintTarget` parameter that decouples the constrained
subject (derived from the decl being parsed) from the container the
constraint decls are added to.

`maybeParseGenericConstraints` accepts several spellings after `where`,
each mapping to its own constraint decl class
([slang-ast-decl.h](../../../../source/slang/ast/slang-ast-decl.h)):

- a type/witness bound (`T : IBar`, `T == U`) → `GenericTypeConstraintDecl`
  (the `==` spelling sets `isEqualityConstraint`; the `:` spelling
  accepts a comma-separated list of bounds and produces one decl per
  bound);
- `nonempty(Pack)` → `NonEmptyPackConstraintDecl`;
- `countof(Pack) == IntExpr` → `GenericVariadicPackCountConstraintDecl`,
  parsed by `_parsePackCountConstraintCountOfExpr` plus
  `_readPackCountConstraintOperator`. This spelling is one-sided on
  purpose: the reversed form `IntExpr == countof(Pack)` is detected by
  `_hasCountOfOnRightOfPackCountComparison` and rejected with
  `Diagnostics::VariadicPackCountConstraintRequiresCountofOnLeft` rather
  than misread as an unrelated type constraint;
- `__hasDiffTypeInfo(T)` → `HasDiffTypeInfoConstraintDecl`;
- a coercibility bound `To(From)` → `TypeCoercionConstraintDecl`, with a
  trailing `implicit` keyword attaching an `ImplicitConversionModifier`.

The type/witness, `nonempty`, and `countof` forms may be prefixed with
`optional`, which attaches an `OptionalConstraintModifier`. `optional`
on a `__hasDiffTypeInfo` clause is rejected with
`Diagnostics::OptionalHasDiffTypeInfoConstraintIsInvalid`.

`FuncConstraintDecl`
([slang-ast-decl.h](../../../../source/slang/ast/slang-ast-decl.h)) is a
subclass of `GenericTypeConstraintDecl` that the parser never produces:
header checking synthesizes it as a sibling requirement when an
interface's callable requirement must itself be constrained as a type
(for example a `[Differentiable]` method). It carries an extra checked
`callableRequirementDeclRef` naming the callable being constrained.

### Interface associated-type and `__constraint` requirements

When an `associatedtype` is declared inside an interface, its
constraints — whether written as an inheritance clause
(`associatedtype A : IBar`) or a `where` clause
(`associatedtype A where A : IBar`) — are relocated to the enclosing
`InterfaceDecl` so that they become interface-level requirements,
siblings of the associated type. `parseAssocType`
([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) line
4615) detects the enclosing interface through `parser->currentScope` and
passes it as the `constraintTarget`. This yields the same representation
as the `__constraint` syntax-as-declaration form:

```slang
interface IDerived : IBase { __constraint DataType == This; }
```

The `__constraint` keyword is registered in the syntax-parse table
(`g_parseSyntaxEntries` in
[slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp), line
11596) and handled by `parseInterfaceConstraintDecl` (line 4657), which
builds a `GenericTypeConstraintDecl`, parsing the subject type, then
either `==` (setting `isEqualityConstraint`) or `:` (a subtype
requirement), then the bound type. Where a `__constraint` is legal is
enforced centrally by `isDeclAllowed` (line 5749), which permits a
`GenericTypeConstraintDecl` or `GenericVariadicPackCountConstraintDecl`
only as a member of an `InterfaceDecl` or a `GenericDecl`.

The deeper treatment of the disambiguation strategy lives in
[../../../design/parsing.md](../../../design/parsing.md).

## Modifier parsing

Modifiers (`in`, `out`, `static`, `const`, ...) and attributes
(`[unroll]`, `[shader("compute")]`, ...) attach to a `Decl` through
the `Modifier` chain rooted at `ModifiableSyntaxNode`. `ParseModifiers`
([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) line
1340) collects modifier tokens before the declaration keyword and
attaches them as `Modifier` nodes — keyword modifiers through the same
syntax-decl lookup described above, and `[...]` groups through
`ParseSquareBracketAttributes` (line 1099). Semantic checking later
validates them against the kind of declaration they modify
(see [03-semantic-check.md](03-semantic-check.md)). That split is
where the parse-stage / check-stage boundary sits: `[unroll]` written
in front of a function rather than a loop parses without complaint —
there is no unexpected-token report — and the only diagnostic is the
checker's `Diagnostics::AttributeNotApplicable` (E31002, "attribute
'unroll' is not valid here").

One placement rule is enforced by the parser itself rather than
deferred. `Parser::ParseStruct` (line 6850) still parses a bracketed
attribute list written *after* the `struct` keyword
(`struct [attr] Name`), but gates it on the module's language version:
silently accepted before 2025, reported as
`Diagnostics::DeprecatedBracketAttributesPlacement` (W31204) at 2025,
and as `Diagnostics::InvalidBracketAttributesPlacement` (E31205) from
2026 on. Attributes written before the keyword are unaffected.

The version the gate reads is `currentModule->languageVersion`, which
is set either from the command line — `-std <language-version>`
([slang-options.cpp](../../../../source/slang/slang-options.cpp) line
595), so `-std 2018`, `-std 2025` and `-std 2026` select the silently
accepted, deprecated and rejected arms respectively — or per-file by a
`#lang` / `#language` directive, whose accepted version spellings are
listed in
[01-lex-preprocess.md](01-lex-preprocess.md#preprocessor-directives).

The list of modifier classes is in
[slang-ast-modifier.h](../../../../source/slang/ast/slang-ast-modifier.h);
attribute parsing is just modifier parsing in disguise — the
`[name(args)]` tokens become an `AttributeBase` modifier. Adding an
attribute that needs its own semantics is therefore a matter of giving
it a dedicated `Attribute` subclass; for instance `NoDiscardAttribute`
(the `[NoDiscard]` attribute, which causes the checker to error when a
call to the marked function appears in a result-discarding context such
as an expression statement).

## Failure modes

- Token-level errors not previously reported by the lexer (e.g. an
  unrecognized punctuator inside a declaration) surface here as parse
  errors via the `DiagnosticSink`.
- Heuristic disambiguation can be wrong; in those cases the parser
  prefers to produce *some* AST and let the checker either succeed or
  emit a more specific error, rather than aborting parsing.
- Some constructs parse cleanly but are still diagnosed because they
  could never be referenced. `maybeDiagnoseKeywordUsedAsName`
  ([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) line
  2680) warns (`Diagnostics::KeywordUsedAsName`) when a declarator name
  is a reserved type keyword (`struct`, `class`, `enum`, `typealias`,
  `typedef`; see `isReservedKeywordName`, line 2661). Both this check
  and the operator-name rule below run from the shared declarator path,
  so they cover `var`, `let`, parameter, field, and `typedef`
  declarations uniformly.
- An `operator <op>` name is only legal for a function. The rule is
  enforced in `UnwrapDeclarator` (line 2895), the single point every
  C-style declarator passes through on its way to a declaration: the
  `isOperatorName` flag that `parseDirectAbstractDeclarator` recorded is
  reported as `Diagnostics::OperatorNameOnNonFunction` unless the caller
  opted in with `allowOperatorName`, which only the function branch of
  `ParseDeclaratorDecl` (line 3886) does, at line 4002 — the branch
  reached once a parameter list or generic `<` has confirmed the
  declarator is a function. So `V operator+(V a, V b) { ... }` is
  accepted, while `int operator+ = 3;` — the same name on a variable
  declarator — draws `Diagnostics::OperatorNameOnNonFunction` (E20020).
  Because the check sits at that chokepoint, the variable, parameter,
  `typedef`, and property cases are rejected without a per-kind test.
  A malformed `operator <garbage>` is not flagged twice — it has
  already produced `Diagnostics::InvalidOperator`.
- The statement parser accepts only a subset of declaration forms.
  `Parser::parseVarDeclrStatement` (line 7768) parses a declaration
  through the ordinary declaration path and then keeps it only if it is
  a variable (`VarDeclBase`), a `DeclGroup`, an aggregate type
  (`AggTypeDecl`, which covers `struct`, `class`, `enum` and
  `interface` alike — the test is on the base class, so the parser
  makes no distinction between them), a
  `typedef` / `typealias` (`TypeDefDecl`), or a `using`.
  Being kept here is *not* acceptance overall: a second, independent nesting
  validation runs during semantic checking
  (`validateDeclNesting` in
  [slang-check-decl.cpp](../../../../source/slang/semantic-checking/slang-check-decl.cpp)
  line 318), which consults its own child/parent rule table and reports
  `Diagnostics::DeclNotAllowedInContext` (E31400, "declaration not
  allowed in this context") for a pair the table disallows. The two
  layers are aware of each other: the checker skips its diagnostic when
  `decl->nestingAlreadyDiagnosed` is set, which is exactly what the
  parser sets when it has already complained. See
  [03-semantic-check.md](03-semantic-check.md) for which pairs that
  table admits (its table lets `struct` / `class` and `enum` into a
  function body but not `interface`). Only `struct` (and HLSL `class`) after modifiers is routed here
  (`isLookaheadADeclKeywordAllowedInStmtContexts`, line 7645).
  Anything else
  written inside a function body — a `namespace`, for example — is
  reported with `Diagnostics::DeclNotAllowed` (E30102,
  "namespace is not allowed here."). This is a separate mechanism from
  the container-nesting check `isDeclAllowed` performs for declarations
  written inside another declaration.
- Literal *expressions* are where token text finally becomes a value, so
  some literal diagnostics are parse-time rather than lex-time.
  `parseFloatingPointLiteralExpr` (line 9582) asks
  `getFloatingPointLiteralValue` for a value plus a
  `FloatingPointLiteralType`
  ([slang-lexer.h](../../../../source/compiler-core/slang-lexer.h)), and
  maps it to the `FloatingPointLiteralExpr`'s `suffixType` or to
  `InvalidFloatingPointLiteralNumber` / `InvalidFloatingPointLiteralSuffix`.
  The helper's out-of-range and precision-lost flags become
  `FloatLiteralTooSmall`, `FloatLiteralUnrepresentable`, or
  `FloatHexLiteralPrecisionLost`. A single `diagnosed` flag means at most
  one of these is reported per literal, in that order, so `1e400q` reports
  only the bad suffix. The parser stores the helper's value without
  clamping. The lexer-side half of this split is in
  [01-lex-preprocess.md](01-lex-preprocess.md).
- Integer literals are decoded on the same schedule.
  `parseIntegerLiteralExpr` (line 9462) splits the suffix into a width
  part (`l` / `L`, `ll` / `LL`, `z` / `Z`) and an unsigned part
  (`u` / `U`) — repeating either draws
  `Diagnostics::InvalidIntegerLiteralSuffix` — and
  `_determineIntegerLiteralType` (line 9315) maps the pair plus the
  magnitude onto a base type; a value that overflowed 64 bits is typed
  `uint64_t`. For GLSL input an unsuffixed literal that fits in 32 bits
  is an `int` that carries the raw bit pattern (so `0xf1bbcdcb` is
  negative), and only `u` / `U` selects `uint`; the stored value is then
  narrowed to the chosen type by `_fixIntegerLiteral`. The pointer-width
  suffix `z` selects `intptr_t`, or `uintptr_t` with `u`, without
  consulting the magnitude of a non-decimal literal (`0xFFz` is
  `intptr_t`). For a decimal `z` (or `ll`) literal with no `u`, a value up
  to `INT64_MAX` is signed; exactly `INT64_MAX + 1` is typed unsigned but
  marked `signedMinimumIntException`, which lets a surrounding unary `-` in
  `parsePrefixExpr` (line 10573) rewrite the type back to `intptr_t` /
  `int64_t`; larger values warn `Diagnostics::IntegerLiteralTooLarge`
  (W40004) and stay unsigned.
- In HLSL input only, a type specifier starting with `unsigned` or
  `signed` goes through `parseHLSLTraditionalIntegerTypeSpecifier`
  (reached from `_parseSimpleTypeSpec` and `parseAtomicExpr`). `unsigned`
  or `unsigned int` yields an `HLSLUnsignedTypeExpr`; a `signed` spelling draws `Diagnostics::SignedTypeNameInHlsl`, and a
  `char` / `short` / `long` width draws
  `Diagnostics::UnsupportedTraditionalIntegerTypeNameInHlsl`.
- The grammar that the parser actually accepts is reverse-engineered
  in [../syntax-reference/grammar.md](../syntax-reference/grammar.md).
