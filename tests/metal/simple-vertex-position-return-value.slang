//TEST:SIMPLE(filecheck=METAL): -target metal -stage vertex -entry vertexMain

//METAL: [position]]

// Vertex Shader which writes to position in a returned value (as metal expects)
float4 vertexMain() : SV_Position
{
    return float4(1,2,3,4);
}
