// explicit-implicit-stage-mismatch.vert

//TEST:SIMPLE(diag=CHECK,exit-code=0):-stage fragment
//CHECK: the stage specified for entry point 'main' ('pixel') does not match the stage implied by the source file name ('vertex')

void main() {}
