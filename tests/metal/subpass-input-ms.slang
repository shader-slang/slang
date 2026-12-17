//TEST:SIMPLE(filecheck=METAL): -target metal -stage fragment -entry main
//TEST:SIMPLE(diag=DIAG,exit-code=0, non-exhaustive): -target metal -stage fragment -entry main

// Test that SubpassInputMS emits a warning on Metal and still compiles.

// METAL-DAG: color(0)
// METAL-NOT: {{\.read\(.*,.*\)}}
// DIAG: warning[E56107]

[[vk::input_attachment_index(0)]] SubpassInputMS<float4> inputMS;

[shader("fragment")]
float4 main() : SV_Target
{
    return inputMS.SubpassLoad(0);
}
