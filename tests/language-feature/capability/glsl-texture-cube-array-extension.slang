// A cube array texture needs GL_ARB_texture_cube_map_array on GLSL versions before 4.00 (#8912).
// GLSL 4.00 includes the extension, so a profile of glsl_400 or higher needs no extension.

//TEST:SIMPLE(diag=BELOW_400,non-exhaustive): -restrictive-capability-check -entry fragMain -stage fragment -target glsl -profile glsl_330
//TEST:SIMPLE(filecheck=WITH_EXTENSION): -restrictive-capability-check -entry fragMain -stage fragment -target glsl -profile glsl_330+GL_ARB_texture_cube_map_array
//TEST:SIMPLE(filecheck=CORE_400): -restrictive-capability-check -entry fragMain -stage fragment -target glsl -profile glsl_400

//BELOW_400: GL_ARB_texture_cube_map_array

// WITH_EXTENSION-NOT: {{(error|warning).*}}:
// WITH_EXTENSION-LABEL: main
// WITH_EXTENSION-NOT: {{(error|warning).*}}:

// CORE_400-NOT: {{(error|warning).*}}:
// CORE_400-LABEL: main
// CORE_400-NOT: {{(error|warning).*}}:

RWStructuredBuffer<int> outputBuffer;
TextureCubeArray<float4> texHandle;
SamplerState samplerState;

[shader("fragment")]
void fragMain()
{
    outputBuffer[0] = int(texHandle.SampleLevel(samplerState, float4(0, 0, 0, 0), 0).x);
}
