// output-no-entry-point.slang

//TEST:SIMPLE(diag=CHECK,exit-code=1):-o something.dxbc -entry vsMain -stage vertex -entry fsMain -stage fragment
//CHECK: the output path 'tests/diagnostics/command-line/something.dxbc' is not associated with any entry point
