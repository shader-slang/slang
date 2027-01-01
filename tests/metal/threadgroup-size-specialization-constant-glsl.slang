//TEST:SIMPLE(filecheck=CHECK): -lang glsl -target metal -capability metallib_4_0 -entry main -stage compute
#version 450

// GLSL local_size_x_id is merged into the same numthreads attribute, so it is omitted too.

[vk::constant_id(1)]
const int kSizeX = 8;

// CHECK-NOT: {{\[\[}}required_threads_per_threadgroup
// CHECK: {{\[\[}}kernel{{\]\]}}
layout(local_size_x_id = 1, local_size_y = 2) in;
void main()
{
}
