// enum-invalid-tag-type.slang

// Test that using an invalid underlying type (float) for an enum produces a diagnostic error.

//TEST:SIMPLE(diag=CHECK):

enum Bad : float
//CHECK:   ^^^^^ error E32000
//CHECK:   ^^^^^ invalid tag type for 'enum': 'float'
{
    A,
    B
}
