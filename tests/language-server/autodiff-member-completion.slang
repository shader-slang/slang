//TEST:LANG_SERVER(filecheck=CHECK):

// Completion is the first use of a derivative member in this session.
void test()
{
//COMPLETE:7,16
    sin<float>.;
}

// CHECK-DAG: fwd_diff:
// CHECK-DAG: bwd_diff:
