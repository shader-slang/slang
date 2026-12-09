// TEST:SIMPLE(filecheck=METAL): -stage compute -entry computeMain -target metal
// TEST:REFLECTION(filecheck=REFLECT): -stage compute -entry computeMain  -target metal

// ------------------------
Sampler2D sampler;

// METAL-DAG: {{sampler_texture_[1-9]}} {{\[\[}}texture(0)]]
// METAL-DAG: {{sampler_sampler_[1-9]}} {{\[\[}}sampler(0)]]

// REFLECT: "name": "sampler"
// REFLECT-NOT:}
// REFLECT: {"kind": "shaderResource", "index": 0}
// REFLECT-NOT:}
// REFLECT: {"kind": "samplerState", "index": 0}

// ------------------------
Texture2D followingTexture;

// METAL-DAG: {{followingTexture_[1-9]}} {{\[\[}}texture(1)]]

// REFLECT: "name": "followingTexture"
// REFLECT-NOT:}
// REFLECT: "binding": {"kind": "shaderResource", "index": 1}

// ------------------------
SamplerState followingSamplerState;

// METAL-DAG: {{followingSamplerState_[1-9]}} {{\[\[}}sampler(1)]]

// REFLECT: "name": "followingSamplerState"
// REFLECT-NOT:}
// REFLECT: "binding": {"kind": "samplerState", "index": 1}

// ------------------------
Sampler2D explicitBindingSampler : register(t4): register(s3);

// METAL-DAG: {{explicitBindingSampler_texture_[1-9]}} {{\[\[}}texture(4)]]
// METAL-DAG: {{explicitBindingSampler_sampler_[1-9]}} {{\[\[}}sampler(3)]]

// REFLECT: "name": "explicitBindingSampler"
// REFLECT-NOT:}
// REFLECT: {"kind": "shaderResource", "index": 4}
// REFLECT-NOT:}
// REFLECT: {"kind": "samplerState", "index": 3}

// ------------------------
// The compute shader writes the result to a texture, because it cannot return a value
// and the compiler would remove the samples otherwise.
RWTexture2D<float4> outputTexture;

[numthreads(1, 1, 1)]
void computeMain()
{
    outputTexture[uint2(0, 0)] = sampler.Sample(float2(0, 0)) + explicitBindingSampler.Sample(float2(0, 0)) + followingTexture.Sample(followingSamplerState, float2(0, 0));
}
