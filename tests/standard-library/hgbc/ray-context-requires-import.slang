// DIAGNOSTIC_TEST:SIMPLE(filecheck=CHECK,exit-code=2): -target hgbc -entry main

import slang.runtime;

[host]
void main()
{
    makeRaytracingPipeline(1);
}

// CHECK: undefined identifier 'makeRaytracingPipeline'
