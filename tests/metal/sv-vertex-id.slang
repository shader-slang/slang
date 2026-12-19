// [[vertex_id]] counts from the base vertex, SV_VertexID counts from zero, and
// SV_VulkanVertexID has the raw [[vertex_id]] semantics, so only SV_VertexID subtracts.
//
// Case prefixes name the dimension under test: UINT/HLSL/MIXED/BOTHINT the declared
// types (HLSL, as in sv-instance-id.slang, is the int-typed spelling that forces a
// conversion), VULKAN the raw Vulkan spelling, BOTH/BASEFIRST an explicit
// SV_StartVertexLocation declared after/before the SV_VertexID, IDS both draw IDs
// in one entry point, VULKANBOTH the SV_VertexID/SV_VulkanVertexID differential,
// and STRUCT a struct-declared SV_VertexID.

//TEST:SIMPLE(filecheck=UINT): -target metal -stage vertex -entry vertUint
//TEST:SIMPLE(filecheck=HLSL): -target metal -stage vertex -entry vertMain
//TEST:SIMPLE(filecheck=VULKAN): -target metal -stage vertex -entry vertVulkan
//TEST:SIMPLE(filecheck=BOTH): -target metal -stage vertex -entry vertBoth
//TEST:SIMPLE(filecheck=BASEFIRST): -target metal -stage vertex -entry vertBaseFirst
//TEST:SIMPLE(filecheck=MIXED): -target metal -stage vertex -entry vertMixed
//TEST:SIMPLE(filecheck=BOTHINT): -target metal -stage vertex -entry vertBothInt
//TEST:SIMPLE(filecheck=IDS): -target metal -stage vertex -entry vertIds
//TEST:SIMPLE(filecheck=VULKANBOTH): -target metal -stage vertex -entry vertVulkanBoth
//TEST:SIMPLE(filecheck=STRUCT): -target metal -stage vertex -entry vertStruct
//TEST:SIMPLE(filecheck=METALLIB): -target metallib -stage vertex -entry vertUint
//TEST:SIMPLE(filecheck=METALLIB): -target metallib -stage vertex -entry vertMain
//TEST:SIMPLE(filecheck=METALLIB): -target metallib -stage vertex -entry vertVulkan
//TEST:SIMPLE(filecheck=METALLIB): -target metallib -stage vertex -entry vertBoth
//TEST:SIMPLE(filecheck=METALLIB): -target metallib -stage vertex -entry vertBaseFirst
//TEST:SIMPLE(filecheck=METALLIB): -target metallib -stage vertex -entry vertMixed
//TEST:SIMPLE(filecheck=METALLIB): -target metallib -stage vertex -entry vertBothInt
//TEST:SIMPLE(filecheck=METALLIB): -target metallib -stage vertex -entry vertIds
//TEST:SIMPLE(filecheck=METALLIB): -target metallib -stage vertex -entry vertStruct

// METALLIB: result code = 0

// UINT: vertUint(uint {{[^,]*}}vertex_id]], uint {{[^,]*}}base_vertex]])
// UINT: i{{[0-9_]*}} - base_vertex{{[0-9_]*}}
[shader("vertex")]
float4 vertUint(uint i : SV_VertexID) : SV_Position
{
    return i;
}

// HLSL-DAG: vertex_id]]
// HLSL-DAG: base_vertex]]
// HLSL: int(i{{[0-9_]*}}) - int(base_vertex{{[0-9_]*}})
[shader("vertex")]
float4 vertMain(int i : SV_VertexID) : SV_Position
{
    return i;
}

// VULKAN: vertex_id]])
// VULKAN-NOT: base_vertex
[shader("vertex")]
float4 vertVulkan(uint i : SV_VulkanVertexID) : SV_Position
{
    return i;
}

// An explicit SV_StartVertexLocation is reused rather than declared a second time.
// BOTH: vertBoth(uint {{[^,]*}}vertex_id]], uint {{[^,]*}}base_vertex]])
// BOTH: i{{[0-9_]*}} - base{{[0-9_]*}} + base{{[0-9_]*}}
[shader("vertex")]
float4 vertBoth(uint i : SV_VertexID, uint base : SV_StartVertexLocation) : SV_Position
{
    return i + base;
}

// The reused parameter is also found when declared before SV_VertexID.
// BASEFIRST: vertBaseFirst(uint {{[^,]*}}base_vertex]], uint {{[^,]*}}vertex_id]])
// BASEFIRST: i{{[0-9_]*}} - base{{[0-9_]*}} + base{{[0-9_]*}}
[shader("vertex")]
float4 vertBaseFirst(uint base : SV_StartVertexLocation, uint i : SV_VertexID) : SV_Position
{
    return i + base;
}

// The reused parameter is converted to the declared type of SV_VertexID.
// MIXED: vertMixed(uint {{[^,]*}}vertex_id]], uint {{[^,]*}}base_vertex]])
// MIXED: int [[BASE:[A-Za-z_0-9]+]] = int(base{{[0-9_]*}});
// MIXED: int(i{{[0-9_]*}}) - [[BASE]] + [[BASE]]
[shader("vertex")]
float4 vertMixed(int i : SV_VertexID, uint base : SV_StartVertexLocation) : SV_Position
{
    return i + int(base);
}

// A reused parameter legalized after SV_VertexID is converted ahead of the subtraction.
// BOTHINT: vertBothInt(uint {{[^,]*}}vertex_id]], uint {{[^,]*}}base_vertex]])
// BOTHINT: int [[BASE:[A-Za-z_0-9]+]] = int(base{{[0-9_]*}});
// BOTHINT: int(i{{[0-9_]*}}) - [[BASE]] + [[BASE]]
[shader("vertex")]
float4 vertBothInt(int i : SV_VertexID, int base : SV_StartVertexLocation) : SV_Position
{
    return i + base;
}

// Both draw IDs rebase independently in one entry point.
// IDS: vertIds(uint {{[^,]*}}vertex_id]], uint {{[^,]*}}instance_id]], uint {{[^,]*}}base_vertex]], uint {{[^,]*}}base_instance]])
// IDS: i{{[0-9_]*}} - base_vertex{{[0-9_]*}} + (j{{[0-9_]*}} - base_instance{{[0-9_]*}})
[shader("vertex")]
float4 vertIds(uint i : SV_VertexID, uint j : SV_InstanceID) : SV_Position
{
    return i + j;
}

// Only the SV_VertexID parameter is rebased; the SV_VulkanVertexID use stays raw.
// The two [[vertex_id]] attributes come from mapping both spellings to the same
// attribute, unchanged from before the rebase.
// VULKANBOTH: vertVulkanBoth(uint {{[^,]*}}vertex_id]], uint {{[^,]*}}vertex_id]], uint {{[^,]*}}base_vertex]])
// No SV_InstanceID is declared, so the InstanceID rebase must not fire either.
// VULKANBOTH-NOT: base_instance
// VULKANBOTH: i{{[0-9_]*}} - base_vertex{{[0-9_]*}} + j{{[0-9_]*}}
[shader("vertex")]
float4 vertVulkanBoth(uint i : SV_VertexID, uint j : SV_VulkanVertexID) : SV_Position
{
    return i + j;
}

// A struct-declared SV_VertexID is hoisted to a parameter and rebased like a
// top-level one.
// STRUCT: vertStruct({{.*}}stage_in]], uint {{[^,]*}}vertex_id]], uint {{[^,]*}}base_vertex]])
// STRUCT: vid{{[0-9_]*}} - base_vertex{{[0-9_]*}}
struct VInStruct { float4 pos : POSITION; uint vid : SV_VertexID; };
[shader("vertex")]
float4 vertStruct(VInStruct vin) : SV_Position
{
    return float4(float(vin.vid), 0, 0, 1);
}
