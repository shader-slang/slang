// Atomic counters get an implicit offset even without an explicit qualifier.
// Like an explicit offset, this requires a concrete binding at check time.

//DIAGNOSTIC_TEST:SIMPLE_EX(diag=CHECK): -lang glsl tests/bindings/link-time-vk-binding-glsl-implicit-offset.slang -stage compute -entry computeMain -target spirv -emit-spirv-directly

#version 450

extern static const int SLOT = 1;

layout(binding = SLOT) uniform atomic_uint counter;
/*CHECK:
       ^^^^^^^ GLSL offset layout qualifier requires a concrete binding index
       ^^^^^^^ the GLSL 'offset' layout qualifier requires a concrete 'binding' index at compile time to track per-binding offsets; link-time constant expressions are not supported on this check-time path
*/

void computeMain()
{
}
