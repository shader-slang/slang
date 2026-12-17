//META: generated=true
//META: model=claude-opus-5[1m]
//META: generated_at=2026-08-13T00:00:00+00:00
//META: source_commit=c0e5ca5c55ff5ea6b210ac9418bac04728cc45e0
//META: doc_ref=docs/generated/design/name-resolution/scopes.md#scope-bearing-ast-nodes
//META: doc_section_digest=ba0fbb59f19c90964f30f63e36bd6d872a6caad870e1c39a6b2b4f2f5f9714ca
//META: purpose=A declaration used directly as a `do` body — with no braces — gets its own scope, so the name is not visible after the statement.
//META: intent=negative
//META: pipeline_stage=check
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// Verifies the unbraced-body rule under `do`. A `do` body runs at least once,
// but `parseControlFlowBody` still wraps a body that does not start with `{`
// in a `BlockStmt` with a fresh `ScopeDecl`. The declaration goes into that
// scope, so the use of `y` after the loop is an undefined identifier.

//TEST:SIMPLE(diag=CHECK):

void main()
{
    int c = 0;
    do int y = 5; while (c > 0);
    int r = y;
//CHECK:    ^ undefined identifier
//CHECK:    ^ undefined identifier 'y'.
}
