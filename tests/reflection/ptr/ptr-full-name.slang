// ptr-full-name.slang
//
// A pointer whose pointee is not expanded — a struct the reflection tracker has already
// visited, or a non-struct pointee such as a vector — is named by its full type name, so
// the reference stays self-describing. A vector pointee has no declared name at all, so
// the full name is the only name it can get.

//TEST:REFLECTION(filecheck=CHECK):-stage compute -no-codegen -target host-callable -entry computeMain

struct Node<T>
{
    T value;
}

struct Holder
{
    Node<float>* first;
    Node<float>* second;
    Ptr<float4> unnamedPointee;
    float4 vec;
}

RWStructuredBuffer<Holder> inputBuffer;

[numthreads(4, 1, 1)]
void computeMain(uint3 dispatchThreadID : SV_DispatchThreadID)
{
}

//CHECK: "kind": "pointer"
//CHECK: "valueType": "Node<float>"
//CHECK: "kind": "pointer"
//CHECK: "valueType": "vector<float,4>"
