//DISABLE_TEST:SIMPLE(diag=CHECK):

// Demo: Substring not found anywhere
// Change DISABLE_TEST to TEST to run this test and see the error output

struct S {};

void test()
{
    if (1);
//CHECK: this substring doesn't exist
    // This substring doesn't appear in any diagnostic
}
