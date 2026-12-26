---
generated: true
model: claude-sonnet-5-5
generated_at: 2026-12-14T23:10:00Z
source_commit: c952aaa8327db8c55b9718e82f5434a6d52d9248
watched_paths_digest: a15dd6b9ed5dea9656d9dec96c4d5f2b999435a5f9c2e932bcae2dc7c419f7d9
warning: "Auto-generated. May drift from source. Do not edit by hand."
---

# Slang Grammar (Reverse-Engineered)

This document is an EBNF-style approximation of the surface syntax
that Slang's parser accepts. It is **reverse-engineered** from
[slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp), not
designed; mismatches with the implementation are bugs in this
grammar. The intended reader is a tooling developer (syntax
highlighter, formatter, language server) who needs an approximate
grammar for offline reasoning.

## Caveats

- Slang has no formal grammar. Several productions below are
  context-sensitive and the parser disambiguates them with
  heuristics, lookups in the active environment, or the two-stage
  parsing strategy described in
  [../pipeline/02-parse-ast.md](../pipeline/02-parse-ast.md). Such
  productions are flagged inline with a "context-sensitive" note.
- The token-level vocabulary (terminals) is the catalog in
  [tokens.md](tokens.md). Whitespace, newlines, and comments are trivia
  attached to tokens, so no production mentions them. The keywords used as terminals come from
  [keywords-and-builtins.md](keywords-and-builtins.md).
- Functions, methods, and other declaration bodies are captured as
  raw token spans in stage 1 and re-parsed during checking. This
  document describes the surface syntax of bodies as if they were
  parsed in one pass.

## Notation

```
RULE        ::= ALTERNATIVES
ALTERNATIVES ::= ALT ('|' ALT)*
A?          – zero or one A
A*          – zero or more A
A+          – one or more A
(A B)       – grouping
'foo'       – literal token text (terminal)
KIND        – a token kind from tokens.md (terminal)
```

Identifiers in `UpperCamelCase` are non-terminals defined in this
document. Terminals are either literal strings (the spelling of the
keyword or operator) or short aliases for token kinds from
[tokens.md](tokens.md):

| Alias used here | `TokenType` in tokens.md |
| --- | --- |
| `IDENT` | `Identifier` |
| `INT_LIT` | `IntegerLiteral` |
| `FLOAT_LIT` | `FloatingPointLiteral` |
| `STRING_LIT` | `StringLiteral` |
| `CHAR_LIT` | `CharLiteral` |

The aliases only keep the grammar tables readable; the canonical names
are the `TokenType` enumerators. Every non-terminal cites the parser
function that implements it (in
[slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp)).

## Top-level structure

```
SourceFile      ::= TopDecl* EOF                              -- parseSourceFile (-> parseDecls)
ModuleHeader    ::= 'module' (IDENT | STRING_LIT)? ';'       -- parseModuleDeclarationDecl (one name
                                              --   token, never dotted; omitted = current module)
                  | 'implementing' ModuleName ';'            -- parseImplementingDecl
                                              --   (via parseFileReferenceDeclBase)
ModuleName      ::= IDENT ('.' IDENT)* | STRING_LIT          -- dotted identifier or string literal;
                                                              --   only the 'implementing' alternative
                                                              --   (and ImportPath) reaches the dotted
                                                              --   form, since a declared module name
                                                              --   is a single token

TopDecl         ::= ImportDecl                                -- parseDecls -> ParseDecl
                  | ModuleHeader                              -- placement is semantic
                  | NamespaceDecl
                  | UsingDecl
                  | FileDecl
                  | Decl

ImportDecl      ::= ('import' | '__import') ImportPath ';'  -- parseImportDecl
                  | '__include' ImportPath ';'              -- parseIncludeDecl
ImportPath      ::= IDENT ('.' IDENT)* | STRING_LIT          -- parseFileReferenceDeclBase;
                                                              --   dotted identifier or string literal
                                                              --   (the string form is read verbatim by
                                                              --   getFileNameTokenValue; see note)

NamespaceDecl   ::= 'namespace' IDENT (('.' | '::') IDENT)* '{' TopDecl* '}'
                                                              -- parseNamespaceDecl (loops over
                                                              --   '.' / '::' to build a nested chain)
UsingDecl       ::= 'using' 'namespace'? Expr ';'            -- parseUsingDecl (the entity is an
                                                              --   arbitrary expression; valid checked
                                                              --   code is narrower than this parse grammar)
FileDecl        ::= '__file_decl' '{' TopDecl* '}'           -- parseFileDecl

QualifiedName   ::= '::'? IDENT ('::' NameOrSubscript)*       -- parsed via the expression machinery
                                                              --   (parsePostfixExpr -> ParseStaticMemberName
                                                              --   in expression position; parseStaticMemberType
                                                              --   in type position). A leading '::' anchors
                                                              --   lookup at module scope (parseAtomicExpr /
                                                              --   _parseSimpleTypeSpec).
NameOrSubscript ::= IDENT | '__subscript'                     -- ParseStaticMemberName
```

A string-literal module name or import path is *not* unescaped:
`parseModuleDeclarationDecl` and `parseFileReferenceDeclBase` decode it
with `getFileNameTokenValue`
([slang-lexer.cpp](../../../../source/compiler-core/slang-lexer.cpp)),
which only strips the quotes, so the backslash in `import "foo\bar";`
stays literal.

`ParseStaticMemberName` accepts the keyword `__subscript` as a static
member name only when another `::` follows it, as in
`MyType::__subscript::get`; the keyword is then rewritten to the internal
name a `SubscriptDecl` carries (`getSubscriptOperatorName`), so the path
names the subscript's accessor. Without the trailing `::` the identifier
keeps its ordinary meaning.

## Declarations

```
Decl            ::= ModifierList? CoreDecl                   -- ParseDecl -> ParseDeclWithModifiers

CoreDecl        ::= TypedefDecl | TypeAliasDecl
                  | StructDecl  | ClassDecl
                  | EnumDecl
                  | InterfaceDecl
                  | ExtensionDecl
                  | GenericDecl
                  | FuncDecl    | ConstructorDecl | DeinitDecl
                  | SubscriptDecl | PropertyDecl
                  | FuncExtensionDecl
                  | VarDecl     | LetDecl
                  | AssocTypeDecl
                  | RequireCapabilityDecl
                  | SyntaxDecl
                  | AttributeSyntaxDecl
                  | CBufferDecl | TBufferDecl
                  | NamespaceDecl
                  | UsingDecl
                  | InternalDecl
```

`CoreDecl` is dispatched by keyword through the `g_parseSyntaxEntries[]`
table (`ParseDeclWithModifiers` looks the leading keyword up in that
table after `ParseModifiers` has consumed the modifier prefix). Besides
the user-facing forms above, the table registers compiler-internal
declaration keywords that share the same dispatch:

```
InternalDecl    ::= '__constraint' ...                        -- InterfaceConstraintDecl (see above)
                  | '__associatedfunc' ...                     -- parseAssocFunc
                  | 'type_param' ...                           -- parseGlobalGenericTypeParamDecl
                  | '__generic_value_param' ...                -- parseGlobalGenericValueParamDecl
                  | 'semantic' ...                             -- parseSemanticDecl
                  | '__ignored_block' ...                      -- parseIgnoredBlockDecl
                  | '__transparent_block' ...                  -- parseTransparentBlockDecl
```

### Type-defining declarations

```
TypedefDecl     ::= 'typedef' Type Declarator ';'             -- parseTypeDef
                                                              -- the alias name is a full (non-abstract)
                                                              -- declarator, so trailing array suffixes and
                                                              -- the prefix-'*' / parenthesized forms are
                                                              -- folded onto the alias type (see Declarator)
TypeAliasDecl   ::= 'typealias' IDENT GenericParamList? WhereClause? '=' Type ';'
                                                              -- parseTypeAliasDecl

StructDecl      ::= 'struct' Attribute* IDENT? GenericParamList? Inheritance?
                    WhereClause? StructBody                   -- Parser::ParseStruct
                  | 'struct' Attribute* IDENT? GenericParamList? Inheritance? '=' Type ';'
                                                              -- link-time symbol alias (aliasedType);
                                                              --   NOT a 'typealias' (see below)
                  | 'struct' Attribute* IDENT? ';'            -- bodyless declaration (hasBody = false);
                                                              --   NOT a C-style forward declaration
ClassDecl       ::= 'class'  IDENT Inheritance? StructBody    -- Parser::ParseClass
                                                              -- (no generic params, no 'where'
                                                              --   clause and no forward form)
StructBody      ::= '{' StructMember* '}'                     -- parseDeclBody
StructMember    ::= ModifierList? (VarDecl | FuncDecl | TypedefDecl | TypeAliasDecl
                                  | ConstructorDecl | DeinitDecl | SubscriptDecl
                                  | PropertyDecl | AssocTypeDecl)

EnumDecl        ::= 'enum' 'class'? IDENT? GenericParamList? Inheritance? WhereClause?
                    '{' (EnumCase (',' EnumCase)* ','?)? '}'  -- parseEnumDecl; body may be empty
EnumCase        ::= IDENT ('=' ArgExpr)?                       -- parseEnumCaseDecl; the tag uses
                                                              --   ArgExpr so ',' stays a separator

InterfaceDecl   ::= 'interface' IDENT GenericParamList? Inheritance? WhereClause?
                    '{' InterfaceMember* '}'                  -- parseInterfaceDecl
InterfaceMember ::= ModifierList? (FuncDecl | AssocTypeDecl | PropertyDecl
                                  | SubscriptDecl | ConstructorDecl
                                  | InterfaceConstraintDecl)

ExtensionDecl   ::= ('extension' | '__extension') GenericParamList? Type
                    Inheritance? WhereClause? '{' StructMember* '}'  -- parseExtensionDecl

AssocTypeDecl   ::= 'associatedtype' IDENT (':' TypeList)? WhereClause? ';'
                                                              -- parseAssocType
                                                              -- the ':' bound and the 'where'
                                                              -- clause are modeled identically (see below)

InterfaceConstraintDecl
                ::= '__constraint' Type ('==' | ':') Type ';'  -- parseInterfaceConstraintDecl
                                                              -- interface-level constraint requirement;
                                                              -- '==' is an equality constraint,
                                                              -- ':' a subtype constraint

Inheritance     ::= ':' TypeList                              -- parseOptionalInheritanceClause
TypeList        ::= Type (',' Type)*                          -- parseOptionalInheritanceClause
```

`struct`, `class`, and `enum` are the three declaration keywords that
are *not* registered in `g_parseSyntaxEntries[]`; the type-specifier
parser recognizes them by identifier lookahead and calls
`Parser::ParseStruct`, `Parser::ParseClass`, or `parseEnumDecl`
directly (see [keywords-and-builtins.md](keywords-and-builtins.md)).
That is why the name is optional above — an anonymous one gets a
generated name — and why the declaration can be followed by a
declarator, as in `struct Foo { int x; } foo;`. In an HLSL source file
`class` takes the struct path instead: the type-specifier parser calls
`Parser::ParseStruct` with an `HLSLClassDecl`, so there it accepts the
`StructDecl` shapes rather than the narrower `ClassDecl` one.

Two of the `StructDecl` alternatives are easy to misread as their C or
`typealias` counterparts, and neither behaves that way.

The `'=' Type` form sets `aliasedType`
([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) line
6897) and is a **link-time symbol alias**, not a type alias. It is meant
to carry `export`, as in `export struct Foo : IFoo = Bar;`, and lowering
turns it into an
`IRSymbolAlias`
([slang-lower-to-ir.cpp](../../../../source/slang/lower-to-ir/slang-lower-to-ir.cpp)
lines 13108-13135). The name is resolved when modules are linked, not
while the declaring module is checked, which is why
`isConcreteFieldOwningAggregate` (line 6600 in the same file) treats an
`aliasedType` struct like a bodyless `extern struct X;` and builds no
field-wise `IRMakeStruct` for it. Compiled on its own, `struct Alias = Base;`
does not behave like `Base`: it has no members and no initializer
conversion. For an ordinary alias, use `typealias`.

The bodyless `'struct' IDENT ';'` form is accepted, but it does not
admit a later definition of the same name, so it is not a C forward
declaration. Only functions get the nuanced redeclaration treatment:
`checkRedeclaration` routes a pair of `FuncDecl`s to
`checkFuncRedeclaration` (the comment there cites "the inherited legacy
of C forward declarations") and, after a few narrow exemptions (a name
equal to the module's, HLSL `for` initializer variables, an unscoped enum
case alias), reports every other duplicate as `Redeclaration` (E30200)
plus `SeePreviousDeclarationOf`
([slang-check-decl.cpp](../../../../source/slang/semantic-checking/slang-check-decl.cpp)
lines 15356-15438). A `struct Fwd;` followed by `struct Fwd { int v; }`
is thus two conflicting declarations, and a later use of the name is
ambiguous between them.

The `Attribute*` slot inside `'struct'` is a legacy placement, with the
bracket *after* the keyword. `Parser::ParseStruct` still parses it but
reports
`DeprecatedBracketAttributesPlacement` from language version 2025 and
`InvalidBracketAttributesPlacement` from 2026.

An associated type's constraints have two surface forms — the
inheritance bound `associatedtype A : IBar` and the where-clause
`associatedtype A where A : IBar`. Both are parsed by `parseAssocType`
and lowered to the *same* representation: a `GenericTypeConstraintDecl`
added as a sibling requirement of the enclosing `InterfaceDecl`, not a
member of the associated type itself (see `parseOptionalGenericConstraints`,
which takes a separate `constraintTarget`). This is the identical
representation produced by the explicit `__constraint` form below, so
the three spellings are equivalent.

The standalone `__constraint` requirement (`parseInterfaceConstraintDecl`)
declares a `GenericTypeConstraintDecl` in an interface body to refine
the implicit `This` type and/or associated types inherited from base
interfaces — e.g. `interface IDerived : IBase { __constraint DataType == This; }`.
It is valid only inside an interface; `isDeclAllowed` permits a
`GenericTypeConstraintDecl` under an `InterfaceDecl` (interface
requirement) or a `GenericDecl` (where the same node represents a
generic parameter's `where` / `<T : I>` bound).

### Function-style declarations

```
FuncDecl        ::= 'func' IDENT GenericParamList? '(' ParamList? ')' 'const'? ('throws' Type)?
                    ('->' Type)? WhereClause? FuncBody         -- parseFuncDecl
                  | Type IDENT GenericParamList? '(' ParamList? ')' 'const'? ('throws' Type)?
                    WhereClause? FuncBody                      -- C-style header (context-sensitive)
                                                              -- the leading Type is the return type;
                                                              -- type-vs-name disambiguation is heuristic;
                                                              -- see ../pipeline/02-parse-ast.md
                                                              -- (parseTraditionalFuncDecl)
                                                              -- the optional 'const' after the
                                                              --   parameter list is the C++-style
                                                              --   receiver qualifier, kept as a
                                                              --   CppStyleTrailingReceiverParam-
                                                              --   ConstModifier

ConstructorDecl ::= '__init' GenericParamList? '(' ParamList? ')'
                    WhereClause? FuncBody                      -- parseConstructorDecl
DeinitDecl      ::= '__deinit' '{' BodyTokens '}'               -- parseDeinitDecl; no parameter list
                                                              --   (a '()' is diagnosed as
                                                              --   DeinitWithParameterList, E20105, and
                                                              --   skipped) and the body is mandatory;
                                                              --   the node is a FuncDecl named '$deinit'
SubscriptDecl   ::= '__subscript' GenericParamList? '(' ParamList? ')' '->' Type
                    WhereClause? AccessorBlock                 -- parseSubscriptDecl
                                                              -- routed through parseOptGenericDecl, so it
                                                              -- accepts inline generic params and a 'where'
                                                              -- clause; an interface subscript may supply
                                                              -- default accessor bodies
PropertyDecl    ::= 'property' IDENT ':' Type AccessorBlock    -- parsePropertyDecl, modern form
                  | 'property' Type Declarator AccessorBlock   -- traditional C form

FuncExtensionDecl
                ::= '__func_extension' GenericParamList? KeywordExprHead
                    '(' ParamList? ')' ('throws' Type)? ('->' Type)?
                    WhereClause? FuncBody                      -- parseFuncExtensionDecl
                                                              -- KeywordExprHead is a higher-order
                                                              -- form such as `fwd_diff(foo)`,
                                                              -- `bwd_diff(foo)`, or `__apply(foo)`;
                                                              -- gated behind -experimental-feature

ParamList       ::= Param (',' Param)*                         -- parseParameterList (traditional)
                                                              --   / parseModernParamList (modern)
                  | 'void'                                     -- C-compatibility spelling of an
                                                              --   empty list, accepted only as the
                                                              --   sole content of the parentheses
                                                              --   (parseParameterList)
Param           ::= ModifierList? Type IDENT ('=' ArgExpr)?    -- traditional, type-first
                                                              --   (ParseParameter / _parseTraditionalParamDeclCommonBase)
                  | ModifierList? IDENT (':' Type)? ('=' ArgExpr)? -- modern, name-first
                                                              --   (parseModernParamDecl, chosen when
                                                              --   _peekModernStyleVarDecl succeeds; the
                                                              --   ':' Type is optional at parse time,
                                                              --   see the note below)

WhereClause     ::= ('where' WhereTerm)+                       -- maybeParseGenericConstraints
WhereTerm       ::= 'optional'? Type ':' Type (',' Type)*      -- conformance constraint(s)
                  | 'optional'? Type '==' Type                 -- equality constraint
                  | 'optional'? 'nonempty' '(' Expr ')'        -- non-empty pack constraint
                  | 'optional'? 'countof' '(' Expr ')' '==' Expr -- variadic pack-count constraint
                  | '__hasDiffTypeInfo' '(' Type ')'           -- differentiable-type-info constraint
                  | Type '(' Type ')' 'implicit'?              -- type-coercion constraint
                                                              --   (TypeCoercionConstraintDecl: toType '(' fromType ')')
                                                              -- each 'where' introduces one WhereTerm; the
                                                              -- ':' form may list several supertypes. See note.

FuncBody        ::= ';'                                        -- prototype only
                  | '{' BodyTokens '}'                         -- captured as UnparsedStmt in stage 1
BodyTokens      ::= (anything but unbalanced '{' / '}')*       -- see two-stage parsing

AccessorBlock   ::= ';' | '{' AccessorDecl* '}'   -- parseStorageDeclBody; an omitted
                                                  -- block is treated as `{ get; }`
AccessorDecl    ::= ModifierList? AccessorName ('(' ParamList? ')')? FuncBody
                                                  -- parseAccessorDecl; the parameter
                                                  -- list is parsed for any accessor
                                                  -- (it is how `set` names the new
                                                  -- value) and restricted at check time
AccessorName    ::= 'get' | 'set' | 'ref'        -- parseAccessorDecl; any other
                                                  -- accessor name is diagnosed (Unexpected)
```

A modern parameter written without `':' Type` parses, but the checker
accepts it only when an initializer supplies the type
(`deriveVarTypeFromInitExpr`): `func f(x) {...}` is rejected with
`ParamWithoutTypeMustHaveInitializer` (E30621), whereas
`func f(x = 1) {...}` takes its type from the default value
([slang-check-decl.cpp](../../../../source/slang/semantic-checking/slang-check-decl.cpp)
lines 15608-15618).

A `__func_extension` names the higher-order form it defines and then
gives that form's signature; its parameters go through
`parseModernParamList` and its body is an ordinary `FuncBody`. User code
must be compiled with
`-experimental-feature` (declared in
[slang-options.cpp](../../../../source/slang/slang-options.cpp), line
1310); without it `visitFuncExtensionDecl` reports
`FuncExtensionRequiresExperimentalFeature` (warning 30131) and stops
processing the declaration, while declarations from the core module are
exempt
([slang-check-decl.cpp](../../../../source/slang/semantic-checking/slang-check-decl.cpp)
lines 18128-18135). A head other than `fwd_diff`, `bwd_diff`, or
`__apply` is diagnosed as `FuncExtensionUnsupportedOperator` or
`FuncExtensionUnsupportedTarget`.

```
float cube(float x) { return x * x * x; }

__func_extension fwd_diff(cube)(DifferentialPair<float> x)
    -> DifferentialPair<float>
{
    return diffPair(cube(x.p), 3.0 * x.p * x.p * x.d);
}
```

### Variable / binding declarations

```
VarDecl         ::= 'var' IDENT (':' Type)? ('=' ArgExpr)? ';' -- parseVarDecl
                  | Type VarDeclarator (',' VarDeclarator)* ';' -- C-style; context-sensitive
LetDecl         ::= 'let' IDENT (':' Type)? ('=' ArgExpr)? ';'  -- parseLetDecl; '=' is parser-optional
VarDeclarator   ::= Declarator Initializer?                    -- parseInitDeclarator
ArraySuffix     ::= '[' Expr? ']' ArraySuffix?                 -- parseDirectAbstractDeclarator
Initializer     ::= '=' ArgExpr                                -- parseInitDeclarator (braced = InitListExpr)

Declarator      ::= '*' Declarator                             -- parseDeclarator (recursive pointer prefix)
                  | (DeclaratorName | '(' Declarator ')') ArraySuffix?
                                                              -- parseDirectAbstractDeclarator / UnwrapDeclarator
DeclaratorName  ::= IDENT | 'operator' OperatorName            -- ParseDeclName; the 'operator'
                                                              --   form is legal only for a function
OperatorName    ::= OperatorToken | ',' | '=' | '(' ')' | '?' ':' -- ParseDeclName switch; multi-token
                                                              --   spellings: '(' ')' and '?' ':'
OperatorToken   ::= '+' | '-' | '*' | '/' | '%' | '!' | '~' | '<<' | '>>' | '==' | '!='
                  | '>' | '<' | '>=' | '<=' | '&&' | '||' | '^' | '&' | '|' | '++' | '--'
                  | '+=' | '-=' | '*=' | '/=' | '%=' | '<<=' | '>>=' | '|=' | '&=' | '^='
```

`Declarator` is the shared C-style name-plus-suffix grammar
(`parseDeclarator`, folded onto a base type by `UnwrapDeclarator`). It is
used by `VarDecl`'s C-style form (through `VarDeclarator`) and by
`TypedefDecl`: `typedef int arr[2];` and `typedef int* p;` parse, with
the array suffix and the prefix `*` folded onto the alias type exactly as
for a variable declaration.

An `operator <op>` name is syntactically just another declarator name,
so the parser cannot reject `int operator+ = 10;` while reading it.
`UnwrapDeclarator` is the single point every C-style declarator passes
through (variable, parameter, `typedef`, `property`, and function), so it
enforces the restriction: it diagnoses `OperatorNameOnNonFunction` unless
the caller passes `allowOperatorName`, which only the function branch of
`ParseDeclaratorDecl` does (taken when the declarator is followed by a
parameter list or a generic `<`).

### HLSL-compatibility declarations

```
CBufferDecl     ::= 'cbuffer' IDENT (':' Register)? '{' StructMember* '}'  -- parseHLSLCBufferDecl
TBufferDecl     ::= 'tbuffer' IDENT (':' Register)? '{' StructMember* '}'  -- parseHLSLTBufferDecl
Register        ::= 'register' '(' IDENT ('.' IDENT)? (',' IDENT)? ')'  -- ParseSemantic / parseHLSLRegisterSemantic
```

### User-defined syntax

```
SyntaxDecl          ::= 'syntax' IDENT (':' IDENT)? ('=' IDENT)? ';'
                                                              -- parseSyntaxDecl; the ':' clause names
                                                              --   the AST node class to construct and
                                                              --   the '=' clause an existing keyword
                                                              --   to alias (its parse callback is
                                                              --   reused). One is intended, but the parser accepts neither (TODO)
AttributeSyntaxDecl ::= 'attribute_syntax' '[' IDENT AttributeParams? ']' (':' IDENT)? ';'
                                                              -- parseAttributeSyntaxDecl; the ':'
                                                              --   clause names the AttributeDecl's
                                                              --   syntax class (intended to be
                                                              --   required, but a missing clause is
                                                              --   only a TODO) -- there is no '='
                                                              --   alias form for attributes
AttributeParams     ::= '(' AttributeParam (',' AttributeParam)* ')'
AttributeParam      ::= IDENT (':' Type)? ('=' ArgExpr)?      -- parseAttributeParamDecl
RequireCapabilityDecl ::= '__require_capability' CapabilityName ';'
                                                              -- parseRequireCapabilityDecl; there are
                                                              --   no parentheses, exactly one atom
                                                              --   (see note), and the name must be
                                                              --   a known capability atom
                                                              --   (findCapabilityName), otherwise
                                                              --   UnknownCapability is reported
CapabilityName        ::= IDENT
```

The `':'` clause of both `SyntaxDecl` and `AttributeSyntaxDecl` is
resolved by `astBuilder->findSyntaxClass`, so it names the compiler's own
AST node classes, not types declared in the program being compiled. The
core module uses both forms: the first installs a modifier keyword, the
second an attribute with its parameters
([core.meta.slang](../../../../source/slang/core.meta.slang)):

```
syntax constexpr : ConstExprModifier;
attribute_syntax [vk_binding(binding: int, set: int = 0)] : GLSLBindingAttribute;
```

The single-atom restriction is not a deliberate design: after a name,
`parseRequireCapabilityDecl` tries to continue the list with
`AdvanceIf(parser, "+")` / `AdvanceIf(parser, ",")`, and that overload
matches only an `Identifier` token with the given text, never the `+` or
`,` operator tokens the lexer produces. The loop always stops after the
first atom, and `__require_capability a + b;` fails at the mandatory `';'`.

The statement-level `__requireCapability` inside a function body *does*
take parentheses and commas:
`'__requireCapability' '(' CapabilityName (',' CapabilityName)* ')' ';'`
(`Parser::ParseRequireCapabilityStatement`). It is the only spelling that
can name several atoms.

## Statements

Exception-like control flow appears in two places. `try` is an
**expression** keyword (`'try' Expr`, under `KeywordExpr` in the next
section); the statement-level handler is `do ... catch`. There is no
`try { ... } catch { ... }` statement.

```
Stmt            ::= Block
                  | IfStmt | IfLetStmt
                  | ForStmt | WhileStmt | DoWhileStmt | DoCatchStmt
                  | SwitchStmt | CaseStmt | DefaultStmt
                  | BreakStmt | ContinueStmt | ReturnStmt
                  | DiscardStmt | DeferStmt
                  | ThrowStmt
                  | LabelStmt
                  | CompileTimeForStmt
                  | RequireCapabilityStmt
                  | InternalStmt
                  | DeclStmt | ExprStmt | EmptyStmt

Block           ::= '{' Stmt* '}'                              -- Parser::parseBlockStatement
                                                              -- statement dispatch in ParseStatement
Body            ::= Block | Stmt                               -- Parser::parseControlFlowBody; see note
IfStmt          ::= 'if' '(' Condition ')' Body ('else' Body)? -- parseIfStatement
IfLetStmt       ::= 'if' '(' 'let' IDENT '=' ArgExpr ')' Body ('else' Body)?
                                                              -- parseIfLetStatement, selected when
                                                              --   'let' is two tokens after 'if'
ForStmt         ::= 'for' '(' (DeclStmt | ExprStmt | ';') Expr? ';' Expr? ')' Body
                                                              -- ParseForStatement
WhileStmt       ::= 'while' '(' Condition ')' Body             -- ParseWhileStatement
DoWhileStmt     ::= 'do' Body 'while' '(' Expr ')' ';'         -- ParseDoStatement /
                                                              --   ParseDoWhileStatement
DoCatchStmt     ::= 'do' Body ('catch' ('(' Param ')')? Body)+ -- ParseDoCatchStatement; chained catches nest

Condition       ::= Expr                                       -- parseConditionClause (ExprConditionClause)
                  | Type Declarator '=' ArgExpr                -- DeclConditionClause; HLSL source only
                                                              --   (parseDeclConditionClause); see note

SwitchStmt      ::= 'switch' '(' Expr ')' '{' SwitchCase* '}'  -- ParseSwitchStmt
SwitchCase      ::= (CaseStmt | DefaultStmt) Stmt*
CaseStmt        ::= 'case' Expr ':'                            -- ParseCaseStmt
DefaultStmt     ::= 'default' ':'                              -- ParseDefaultStmt

BreakStmt       ::= 'break' IDENT? ';'                          -- ParseBreakStatement
ContinueStmt    ::= 'continue' ';'                             -- ParseContinueStatement
                                                              -- (no optional label, unlike BreakStmt)
ReturnStmt      ::= 'return' Expr? ';'                          -- ParseReturnStatement
DiscardStmt     ::= 'discard' ';'                               -- ParseStatement (inline)
DeferStmt       ::= 'defer' Body                                -- ParseDeferStatement
ThrowStmt       ::= 'throw' Expr ';'                            -- ParseThrowStatement
                                                              -- (the ';' is mandatory:
                                                              --   ParseThrowStatement ends with
                                                              --   ReadToken(TokenType::Semicolon))
LabelStmt       ::= IDENT ':' Stmt                              -- parseLabelStatement; chosen when an
                                                              --   identifier is followed by ':'
                                                              --   (the label BreakStmt refers to)
CompileTimeForStmt
                ::= '$' 'for' '(' IDENT 'in' 'Range' '(' Expr (',' Expr)? ')' ')' Stmt
                                                              -- parseCompileTimeStmt reads the '$',
                                                              --   parseCompileTimeForStmt the rest;
                                                              --   'Range' is a required literal keyword
                                                              --   here, and one argument means
                                                              --   Range(end); deprecated from
                                                              --   language version 2025 and removed
                                                              --   in 202c (see the note below)
RequireCapabilityStmt
                ::= '__requireCapability' '(' CapabilityName (',' CapabilityName)* ')' ';'
                                                              -- ParseRequireCapabilityStatement

DeclStmt        ::= Decl
ExprStmt        ::= Expr ';'                                    -- ParseExpressionStatement
EmptyStmt       ::= ';'
```

`Body` is `parseControlFlowBody`: a braced body goes straight to
`ParseStatement`, while an unbraced body is wrapped in a `BlockStmt`
with its own `ScopeDecl`, so `if (c) int i = 1;` scopes `i` as
`if (c) { int i = 1; }` does. `for`, `while`, `do`, `defer`, `catch`, and
`$for` bodies use the same wrapper.

`Condition` is a `ConditionClause` in the AST (`ExprConditionClause` or
`DeclConditionClause`). `parseConditionClause` asks
`doesConditionStartWithDeclaration`, which looks for a top-level `=` or
two adjacent identifiers before the closing parenthesis and then probes
with lookahead parsers (`makeConditionLookaheadParser`) whether a type
and declarator parse and whether the text is better read as an
expression (so `if (getBuffer(i)[0] = 1, i > 0)` stays an expression).
Only HLSL source accepts the declaration form, as in `if (int x = f())`;
`maybePushConditionScope` then gives the statement a scope for the
variable. Elsewhere, and in `do ... while`, a declaration is diagnosed
(`VariableDeclarationNotAllowedAsCondition`, E30444) and the parser
recovers with an `IncompleteExpr`.

In HLSL source, `ParseForStatement` creates an `UnscopedForStmt` and
pushes no scope, because HLSL puts a `for` initializer's variables in the
enclosing scope; they carry an `HLSLForLoopInitializerAttribute`.

`CompileTimeForStmt` is the legacy `$for` loop. `parseCompileTimeForStmt`
reports `CompileTimeForIsDeprecated` (E30525) from language version 2025
and `CompileTimeForIsRemoved` (E30526) from 202c; both name
`[ForceUnroll] for` as the replacement. The loop variable is declared
without a type; the checker gives it type `int` with a `const` modifier,
and both `Range` arguments must be integer constants
(`checkExpressionAndExpectIntegerConstant`, link-time folding), an
omitted first argument defaulting to 0
([slang-check-stmt.cpp](../../../../source/slang/semantic-checking/slang-check-stmt.cpp)
lines 365-399).

The statement dispatcher also recognizes a set of compiler-internal
statement keywords, all matched by direct identifier lookahead in
`Parser::ParseStatement`:

```
InternalStmt    ::= '__target_switch' ...                       -- parseTargetSwitchStmt
                  | '__stage_switch' ...                        -- parseStageSwitchStmt
                  | '__intrinsic_asm' ...                       -- parseIntrinsicAsmStmt
                  | '__GPU_FOREACH' ...                         -- ParseGpuForeachStmt
```

A `try` at statement position is not a statement form of its own:
`ParseStatement` routes it to `ParseExpressionStatement` (`try` is an
expression keyword; see `KeywordExpr` below).

## Expressions

The expression grammar follows a precedence ladder implemented by a
family of `parse...Expr` functions in
[slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp). Lower
numbers in the table below bind tighter (atom-level), higher numbers
bind looser (assignment).

| Level | Operators | Associativity |
| --- | --- | --- |
| 0 | atoms (literals, names, parenthesized, builtin keyword expressions) | — |
| 1 | postfix `()` `[]` `.` `++` `--` `<...>` (generic specialization, context-sensitive) | left |
| 2 | unary `+` `-` `!` `~` `++` `--` `*` `&` | right |
| 3 | `*` `/` `%` | left |
| 4 | `+` `-` | left |
| 5 | `<<` `>>` | left |
| 6 | `<` `<=` `>` `>=` `is` `as` (right operand is a Type) | left |
| 7 | `==` `!=` | left |
| 8 | `&` | left |
| 9 | `^` | left |
| 10 | `\|` | left |
| 11 | `&&` | left |
| 12 | `\|\|` | left |
| 13 | `?:` ternary | right |
| 14 | `=` `+=` `-=` `*=` `/=` `%=` `<<=` `>>=` `&=` `\|=` `^=` | right |
| 15 | `,` (comma operator; the loosest level, and the default for `ParseExpression`) | left |

The `Precedence` enum ([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp))
runs in the opposite direction from the table: `Comma` is its lowest
enumerator and `Postfix` its highest, and `GetOpLevel` maps an operator
token to one of them. `Parser::ParseExpression` takes the level to stop
at, which is how the two comma contexts are distinguished: it defaults
to `Precedence::Comma`, so a full expression *does* admit the comma
operator, while `ParseArgExpr` and `ParseInitExpr` pass
`Precedence::Assignment` so a `,` terminates the operand instead of
being consumed. That is why the `ArgList` and `InitList` productions
below can use `,` as a separator at all.

```
Expr            ::= CommaExpr                                  -- ParseExpression (default level)
CommaExpr       ::= AssignExpr (',' AssignExpr)*               -- parseInfixExprWithPrecedence
ArgExpr         ::= AssignExpr                                 -- ParseArgExpr / ParseInitExpr
                                                              --   (stops at Precedence::Assignment)
AssignExpr      ::= TernaryExpr (AssignOp AssignExpr)?         -- parseInfixExprWithPrecedence
TernaryExpr     ::= LogicalOrExpr ('?' Expr ':' AssignExpr)?   -- parseInfixExprWithPrecedence
LogicalOrExpr   ::= LogicalAndExpr ('||' LogicalAndExpr)*      -- parseInfixExprWithPrecedence
LogicalAndExpr  ::= BitOrExpr ('&&' BitOrExpr)*                -- parseInfixExprWithPrecedence
BitOrExpr       ::= BitXorExpr ('|' BitXorExpr)*               -- parseInfixExprWithPrecedence
BitXorExpr      ::= BitAndExpr ('^' BitAndExpr)*               -- parseInfixExprWithPrecedence
BitAndExpr      ::= EqualityExpr ('&' EqualityExpr)*           -- parseInfixExprWithPrecedence
EqualityExpr    ::= RelationalExpr (('==' | '!=') RelationalExpr)*  -- parseInfixExprWithPrecedence
RelationalExpr  ::= ShiftExpr (('<' | '<=' | '>' | '>=') ShiftExpr | ('is' | 'as') Type)*
                                                              -- parseInfixExprWithPrecedence;
                                                              -- '<' is context-sensitive (generic vs comparison);
                                                              -- 'is' / 'as' are special-cased identifier operators
                                                              --   (IsTypeExpr / AsTypeExpr) whose right operand is
                                                              --   parsed as a Type, not a general expression
ShiftExpr       ::= AddExpr (('<<' | '>>') AddExpr)*           -- parseInfixExprWithPrecedence
AddExpr         ::= MulExpr (('+' | '-') MulExpr)*            -- parseInfixExprWithPrecedence
MulExpr         ::= UnaryExpr (('*' | '/' | '%') UnaryExpr)*  -- parseInfixExprWithPrecedence
UnaryExpr       ::= UnaryOp UnaryExpr | PostfixExpr            -- parsePrefixExpr
UnaryOp         ::= '+' | '-' | '!' | '~' | '++' | '--' | '*' | '&'  -- parsePrefixExpr
PostfixExpr     ::= AtomExpr PostfixSuffix*                    -- parsePostfixExpr
PostfixSuffix   ::= '(' ArgList? ')'                           -- call
                  | '[' ArgList? ']'                            -- subscript; zero or more operands
                  | ('.' | '->') DeclaratorName                 -- MemberExpr / DerefMemberExpr
                  | '::' NameOrSubscript                        -- StaticMemberExpr
                  | '++' | '--'                                 -- postfix inc/dec
                  | GenericArgs                                  -- parseGenericApp; context-sensitive
AtomExpr        ::= Literal                                    -- parseAtomicExpr (keyword syntax-decl dispatch)
                  | QualifiedName
                  | '(' Expr ')'                                -- parenthesized (ParenExpr)
                  | '(' Type ')' UnaryExpr                      -- C-style cast (ExplicitCastExpr);
                                                              --   context-sensitive, see note
                  | '(' ')'                                     -- empty tuple; Slang 2026 and later
                  | '(' ArgExpr (',' ArgExpr)+ ')'              -- tuple; Slang 2026 and later
                  | InitListExpr
                  | KeywordExpr
                  | LambdaExpr
                  | NewExpr
                  | SpirvAsmExpr                                -- 'spirv_asm' block (parsePrefixExpr
                                                              --   -> parseSPIRVAsmExpr); an optional
                                                              --   '[' '__assumeValidResourceOperands' ']'
                                                              --   may precede the '{' body
KeywordExpr     ::= 'this'
                  | 'try' UnaryExpr                            -- operand is a leaf (ParseLeafExpression)
                  | 'no_diff' UnaryExpr
                  | ('fwd_diff'|'__fwd_diff') '(' Expr ')'
                  | ('bwd_diff'|'__bwd_diff') '(' Expr ')'
                  | '__apply' '(' Expr ')'                     -- apply-for-backward (experimental)
                  | 'sizeof' '(' ArgExpr (',' ArgExpr)? ')'    -- parseSizeOfExpr; the operand is an
                                                              --   expression (a type name parses as
                                                              --   one) and the optional second
                                                              --   argument selects a data layout
                  | 'alignof' '(' ArgExpr (',' ArgExpr)? ')'   -- parseAlignOfExpr; same shape
                  | 'countof' '(' Expr ')'                     -- parseCountOfExpr
                  | '__dispatch_kernel' '(' ArgExpr ',' ArgExpr ',' ArgExpr ')'  -- function, dispatch size, group size
                  | '__getAddress' '(' Expr ')'
                  | '__floatAsInt' '(' Expr ')'
                  | other __-prefixed compiler-internal forms; see keywords-and-builtins.md
LambdaExpr      ::= '(' ParamList? ')' '=>' (Block | ArgExpr)  -- parseLambdaExpr; there is no
                                                              --   bare-identifier form, and the
                                                              --   parameters use traditional
                                                              --   ParseParameter syntax
NewExpr         ::= 'new' Type ('(' ArgList? ')')?             -- parsePrefixExpr ('new' branch)
Literal         ::= INT_LIT | FLOAT_LIT | STRING_LIT+ | CHAR_LIT
                  | 'true' | 'false'                            -- BoolLiteralExpr
                  | 'nullptr'                                   -- NullPtrLiteralExpr
                  | 'none'                                      -- NoneLiteralExpr
InitListExpr    ::= '{' (ArgExpr (',' ArgExpr)* ','?)? '}'     -- parseAtomicExpr (LBrace case)

AssignOp        ::= '=' | '+=' | '-=' | '*=' | '/=' | '%='
                  | '<<=' | '>>=' | '&=' | '|=' | '^='
```

A `LambdaExpr` is recognized in `parseAtomicExpr` when a parenthesized
group is followed directly by `=>`. The value it produces is consumed
through the `IFunc` interface declared in
[core.meta.slang](../../../../source/slang/core.meta.slang) (line 2125),
whose requirement is `TR operator()(expand each TP p)`. The runnable
shape of the production is therefore a lambda passed to (or stored in)
an `IFunc`-typed binding, which is what supplies the call syntax; a
directly invoked lambda is not that shape:

```
float apply(IFunc<float, float> f, float x) { return f(x); }

float twice(float x)
{
    return apply((float v) => v * 2.0, x);   // twice(3.0) is 6.0
}
```

`tests/language-feature/lambda/lambda-0.slang` exercises the same pattern.

### Literal forms vs. token kinds

`INT_LIT`, `FLOAT_LIT`, `STRING_LIT`, and `CHAR_LIT` are distinct
`TokenType` values from [tokens.md](tokens.md). The four remaining
literal forms (`true`, `false`, `nullptr`, `none`) have no dedicated
token kind: the lexer emits them as `Identifier`, and the parser
recognises them through entries in the keyword syntax-decl table
(`_makeParseExpr("true", parseTrueExpr)` and friends in
[slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp)). They
are nonetheless grouped under `Literal` here because they map onto
concrete `LiteralExpr` subclasses in
[slang-ast-expr.h](../../../../source/slang/ast/slang-ast-expr.h)
(`BoolLiteralExpr`, `NullPtrLiteralExpr`, `NoneLiteralExpr`)
alongside `IntegerLiteralExpr`, `FloatingPointLiteralExpr`, and
`StringLiteralExpr`. `CHAR_LIT` is also a `Literal` but lowers to an
`IntegerLiteralExpr` (with `suffixType` `BaseType::UInt`) rather than a
dedicated character-literal node.

`STRING_LIT+` is not a typo: adjacent string-literal tokens are
concatenated into a single `StringLiteralExpr` by the `StringLiteral`
case of `parseAtomicExpr`, so `"a" "b"` is one literal. A numeric
literal's suffix stays part of its token text, so there is no syntactic
distinction between a `half`, `float`, and `double` literal, and an
integer literal's type comes from `_determineIntegerLiteralType`, which
reads the suffix, the value, and the source language (in GLSL an
unsuffixed literal that fits in 32 bits is an `int` carrying the raw bit
pattern).
`parseFloatingPointLiteralExpr` asks `getFloatingPointLiteralValue`
([slang-lexer.cpp](../../../../source/compiler-core/slang-lexer.cpp))
to classify the suffix and reports a `FloatingPointLiteralType` of
`BadSignificand` or `BadSuffix` as a diagnostic.

### `<` disambiguation

`PostfixExpr` may be followed by `<` to start a generic argument
list. `maybeParseGenericApp` hands the decision to
`tryParseGenericApp`, which uses the strategy described in
[../pipeline/02-parse-ast.md](../pipeline/02-parse-ast.md): try to
parse as a generic argument list with a throwaway diagnostic sink, and
if that succeeds, check the token after the matching `>`; if that token
is in the "generic-followers" set (`::`, `.`, `(`, `)`, `[`, `]`, `:`,
`,`, `?`, `;`, `==`, `!=`, `>`, `>>`, end-of-file) treat the `<` as a
generic application, otherwise back out and parse as a comparison.

In body-parse mode (function bodies) a semantic visitor is available
and `tryParseGenericApp` checks the base expression with `CheckTerm`
first. Calling a member on an interface value opens the value into a
temporary, so the checked base can come back wrapped in `LetExpr`
bindings; `ExprLocalScope::skipBindings` looks through them before the
base is classified. A base that resolves to a `GenericDecl` commits to a
generic application; so does one that resolves to a function or a type
even when it is *not* generic, because a function or type name can never
legally precede `<`, and committing produces a better diagnostic. An
overload set commits if any candidate is a generic, function, or type.
A base known to be a value (a `DeclRefExpr` to something else, or an
expression whose checked type is a `DeclRefType`, such as a swizzle)
returns the comparison base. If the shape is not recognized, the kind
stays `Unknown` and the parser falls through to the speculative parse
and follower-token test above, even with a semantic visitor. When the
kind is decided for a `MemberExpr`, the parser keeps the checked
expression (with its `LetExpr` bindings) rather than checking the base a
second time, because checking updates a `MemberExpr` in place.

In `Box<Box<int>>`, `parseGenericApp` closes the inner list by replacing
the lookahead `OpRsh` with the remaining `>` (`TokenPool::splitRightShift`;
see [tokens.md](tokens.md)).

Inside a generic argument list the ladder itself changes: while
`genericDepth` is non-zero, `GetOpLevel` returns `Precedence::Invalid`
for `>`, `>=`, and `>>`, so those tokens cannot be consumed as
operators and are available to close the argument list
([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) lines
8596-8618). `<`, `<=`, and the rest keep their normal precedence.

Brackets restore the comparison reading. `genericDepth` is incremented
on entering a generic argument or parameter list and decremented on
leaving it (lines 1877/1907, 3077/3096, 6629/6633), and
`ScopedGenericDepthReset` saves the depth and sets it to zero while the
parser reads text inside `()`, `[]`, or `{}`. In `F<values[a > b]>` the
inner `>` is a comparison, and the saved depth returns afterwards so the
next `>` closes `F`'s list. The guard covers parenthesized expressions
and tuples, call and subscript arguments, initializer lists, array-type
suffixes, the operands of keyword forms such as `sizeof` and `fwd_diff`,
lambda parameter clauses and braced bodies, and `spirv_asm` blocks. So
`A<(x > y)>` compares, while a bare `>` outside any bracket, as in
`A<x > y>`, still closes the list.

## Modifiers

```
ModifierList    ::= (Modifier | Attribute)+                   -- ParseModifiers
Modifier        ::= BareModifierKeyword                       -- takes no further tokens
                  | TailModifierKeyword ModifierTail?         -- tail required for most, optional
                                                              --   for four; see note
BareModifierKeyword
                ::= 'in' | 'out' | 'inout' | 'const' | 'static' | 'inline'
                  | 'public' | 'private' | 'internal' | 'extern' | 'export'
                  | 'uniform' | 'groupshared' | 'precise'
                  | 'nointerpolation' | 'noperspective' | 'linear' | 'sample' | 'centroid'
                  | 'row_major' | 'column_major'
                  | 'point' | 'line' | 'triangle' | 'lineadj' | 'triangleadj'
                  | 'vertices' | 'indices' | 'primitives' | 'payload'
                  | 'override' | 'dynamic_uniform' | 'param' | 'require'
                  | 'dyn' | 'highp' | 'lowp' | 'mediump'
                  | 'volatile' | 'coherent' | 'restrict' | 'readonly' | 'writeonly'
                  | 'shared' | 'hitAttributeEXT'
                  | '__ref' | '__ref_readonly' | '__ref_writeonly' | '__borrow'
                  | '__constref' | '__builtin' | '__global' | '__exported'
                  | '__prefix' | '__postfix'
TailModifierKeyword
                ::= 'layout' | '__attributeTarget'            -- tail required
                  | '__glsl_extension' | '__glsl_version' | '__spirv_version'
                  | '__wgsl_extension' | '__cuda_sm_version'
                  | '__builtin_type' | '__builtin_requirement'
                  | '__magic_type' | '__magic_enum' | '__intrinsic_type'
                  | '__intrinsic_op' | '__target_intrinsic'   -- tail optional
                  | '__specialized_for_target' | '__implicit_conversion'

ModifierTail    ::= '(' ... ')'                               -- per-modifier token shape (deliberately
                                                              --   abbreviated, not a non-terminal); see note
```

The split follows `g_parseSyntaxEntries[]`: a modifier registered
there with a syntax class alone is parsed by `parseSimpleSyntax` and
takes no further tokens, while a tail is read by the modifier's own
parse callback. A callback does not imply a tail: `shared`, `volatile`,
`coherent`, `restrict`, `readonly`, `writeonly`, and `hitAttributeEXT`
have one only to choose between HLSL and GLSL modifier nodes or to
report a deprecation, so they are listed as bare keywords above.

A `ModifierTail` is not an `ArgList`. Each modifier reads a fixed
token shape of its own: an identifier
(`__glsl_extension(GL_EXT_texture_shadow_lod)`), an integer literal
(`__builtin_type(...)`), a version literal (`__spirv_version(1.3)`),
a target name with an optional definition
(`__target_intrinsic(hlsl, RayDesc)`), a magic-type name with an
optional tag (`__magic_type(DifferentiableType)`), or the
GLSL qualifier list of `layout(...)`. The complete keyword inventory
is in [keywords-and-builtins.md](keywords-and-builtins.md).

## Attributes and decorations

```
Attribute       ::= '[' AttributeBody (','? AttributeBody)* ']'   -- ParseSquareBracketAttributes
                  | '[[' AttributeBody (','? AttributeBody)* ']]' -- C++-style double bracket
AttributeBody   ::= AttributeName ('(' ArgList? ')')?
AttributeName   ::= '::'? IDENT ('::' IDENT)*                  -- parseAttributeName

ArgList         ::= ArgExpr (',' ArgExpr)*                     -- ParseSquareBracketAttributes (ParseArgExpr loop)
```

The bracket form `[name(args)]` is a modifier in the AST:
`ParseSquareBracketAttributes` constructs `UncheckedAttribute` nodes
that flow through the same `Modifier` chain as keyword modifiers (see
[../ast-reference/modifiers.md](../ast-reference/modifiers.md)).
Parsing performs no lookup: the `UncheckedAttribute` records the
normalized name, arguments, and scope, and semantic checking later
resolves the `AttributeDecl` (`lookUpAttributeDecl`,
`LookupMask::Attribute`; slang-check-modifier.cpp). `attribute_syntax`
declarations supply the mapping from name to attribute class.
Inside a single bracket, multiple attributes may appear; the separating
comma is optional, so `[a b]` and `[a, b]` parse the same way.

A `::`-qualified attribute name is not kept as a qualified name.
`parseAttributeName` flattens it into a single synthetic `Identifier`
token by replacing each `::` with `_`, and a *leading* `::` also becomes
a leading `_` — so `[vk::binding(0)]` looks up the name `vk_binding`,
and `[::foo]` looks up `_foo`. Attribute lookup is therefore always a
single-identifier lookup, regardless of how the attribute was spelled.

## Generics and where-clauses

```
GenericDecl     ::= '__generic' GenericParamList Decl     -- parseGenericDecl
                                                              --   ALSO inline form on FuncDecl, StructDecl,
                                                              --   InterfaceDecl, ExtensionDecl, TypeAliasDecl
GenericParamList ::= '<' GenericParams '>'                    -- ParseGenericDeclImpl (reads '<' and '>')
GenericParams   ::= GenericParam (',' GenericParam)*           -- ParseGenericDeclImpl
GenericParam    ::= 'typename'? IDENT (':' Type)? ('=' Type)?  -- type parameter, with an optional
                                                              --   constraint and default argument
                                                              --   (GenericTypeParamDecl)
                  | 'let' IDENT (':' Type)? ('=' Expr)?        -- value parameter
                                                              --   (GenericValueParamDecl)
                  | 'let' 'each' IDENT (':' Type)?             -- value pack parameter
                                                              --   (GenericValuePackParamDecl)
                  | 'each' IDENT (':' Type)?                   -- type pack parameter
                                                              --   (GenericTypePackParamDecl)
                  | 'each'? Type IDENT ('=' Expr)?             -- traditional type-first value
                                                              --   parameter, e.g. `<int N>`
                  | 'functype' IDENT (':' Type)?               -- function-type parameter;
                                                              --   parses, but see the note below
                                                              -- all forms: ParseGenericParamDecl

WhereClause     ::= ('where' WhereTerm)+                       -- maybeParseGenericConstraints;
                                                              --   WhereTerm is spelled out under
                                                              --   "Function-style declarations" above
```

The type-parameter and traditional value-parameter forms are
distinguished by two-token lookahead in `ParseGenericParamDecl`: an
identifier followed by `:`, `,`, `>`, or `=` is a type parameter, and
anything else is parsed as a type-first value parameter, so `<T>` and
`<T : IFoo>` declare types while `<int N>` declares a value. Writing
`typename` forces the type reading. The same lookahead (minus `=`)
decides whether `each` introduces a type pack (`each T`) or a
traditional value pack (`each int D`). Note that the `:` constraint on
a generic parameter takes a *single* supertype, unlike the where-clause
`:` form, which accepts a comma-separated list.

The `functype` form is listed because the parser accepts it, not
because it is usable yet. `ParseGenericParamDecl` creates an ordinary
`GenericTypeParamDecl` and a `GenericTypeConstraintDecl` ("Create a
func-type-constraint and add it"), but the constraint is never given a
`sub` or `sup` and is never `AddMember`ed to the generic
([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) lines
1789-1797). What survives is an unconstrained type parameter. An
optional `: Type` goes through the shared tail (lines 1845-1862), which
builds a normal subtype constraint and so demands an interface, rejecting
a function type such as `functype(int) -> int`; and because nothing
records that the parameter is callable, invoking it in the body does not
resolve. Treat the production as reserved syntax.

Each `where` keyword introduces exactly one `WhereTerm`
(`maybeParseGenericConstraints` loops over `while (AdvanceIf("where"))`);
to state several constraints, repeat the keyword. A leading
`optional` modifier (parsed as `OptionalConstraintModifier`) is
consumed on every term, but only the conformance and equality terms
keep it meaningfully: `optional __hasDiffTypeInfo(...)` is diagnosed by
the parser (`OptionalHasDiffTypeInfoConstraintIsInvalid`, E30315), and
`optional nonempty(...)` and `optional countof(...)` parse and are then
rejected by the checker (`OptionalNonEmptyPackConstraintIsInvalid`,
E30415, and `OptionalVariadicPackCountConstraintIsInvalid`, E30434). The
`countof(Pack) == IntExpr` form is *oriented*: the reversed spelling
`N == countof(Pack)` is recognized only to emit
`VariadicPackCountConstraintRequiresCountofOnLeft` (E30437), after which
the rest of that `where` clause is skipped. A comparison other than `==`
after `countof(Pack)` is consumed and reported as
`VariadicPackCountConstraintRequiresEquality` (E30436). `nonempty(Pack)`
and `countof(Pack) == IntExpr` are pack-shape constraints on a variadic
`each` parameter; `__hasDiffTypeInfo(Type)` is a compiler-internal
differentiability constraint.

An `optional` conformance constraint is one the argument type does not
have to satisfy, so anything it provides has to be guarded by an `is`
test before use; an unguarded use is diagnosed by the checker as
`RequiredConstraintIsNotChecked` (E30403):

```
interface IThing { void thing(); }

void f<T>(T t) where optional T : IThing
{
    if (T is IThing)
        t.thing();
}
```

Where-clauses appear after the parameter list (or the result clause for
function-style declarations) and are optional on every kind of generic
declaration. The body that follows is captured as raw tokens in stage 1
and re-parsed lazily during checking, so it sees a fully-resolved
generic parameter list; see
[../pipeline/02-parse-ast.md](../pipeline/02-parse-ast.md).

## Types

```
Type            ::= ModifierList? CoreType                     -- ParseType / _parseSimpleTypeSpec
CoreType        ::= QualifiedName (GenericArgs | '.' IDENT)*   -- _parseSimpleTypeSpec; suffixes interleave
                  | CoreType '&' CoreType                       -- AndTypeExpr (_parseInfixTypeExprSuffix)
                  | Type '[' Expr? ']'                          -- array (parsePostfixTypeSuffix)
                  | Type '*'                                    -- pointer-to-T (parsePostfixTypeSuffix)
                  | 'functype' '(' (Type (',' Type)*)? ')' '->' Type
                                                              -- function type (parseFuncTypeExpr)
                  | '__func_as_type' ...                        -- function-as-type reflection
                                                              --   (parseFuncAsTypeExpr)
                  | StructDecl | ClassDecl | EnumDecl           -- an inline type declaration used as
                                                              --   a type specifier, e.g.
                                                              --   `struct Foo { int x; } foo;`
                  | 'unsigned' 'int'?                           -- HLSL source only; always means
                                                              --   `uint` (HLSLUnsignedTypeExpr via
                                                              --   parseHLSLTraditionalIntegerTypeSpecifier)
                  | 'each' Type | 'expand' Type                 -- pack types; parsed as prefix
                                                              --   expressions (parseEachExpr /
                                                              --   parseExpandExpr via parsePrefixExpr)
GenericArgs     ::= '<' GenericArg (',' GenericArg)* '>'        -- parseGenericApp; context-sensitive
GenericArg      ::= Type | Expr                                 -- _parseGenericArg; ambiguous,
                                                              --   resolved at check time
```

In HLSL source `signed`, and `unsigned` followed by `char`, `short`, or
`long`, are recognized by the same function only to diagnose them
(`SignedTypeNameInHlsl`, `UnsupportedTraditionalIntegerTypeNameInHlsl`).

Built-in concrete type names (`int`, `float`, `vector<T,N>`,
`Texture2D<T>`, ...) are not part of the grammar; they are identifiers
brought into scope by the meta-modules documented in
[keywords-and-builtins.md](keywords-and-builtins.md).

## Constraints solved at check time

The grammar above intentionally accepts strings that the parser builds
into an AST that the semantic checker
([../pipeline/03-semantic-check.md](../pipeline/03-semantic-check.md))
later rejects. Examples:

- `Type Identifier` declarations are syntactically valid, and whether
  one is a function or a variable is decided by local lookahead on what
  follows the identifier.
- A name that resolves to neither a type nor a function is rejected at
  check time, not at parse time.
- Generic argument lists may contain expressions that look like
  comparisons; see the `<` disambiguation note above.

These compromises are intentional: deferring the rejection lets the
parser produce a recoverable AST with better diagnostics. The checker,
not this grammar, is authoritative on when each construct is rejected.
