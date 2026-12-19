// Disable until GetStringHash has a fallback implementation when the parameter
// is not a literal.
//TEST:COMPARE_COMPUTE(targets=all-cpu-llvm):

//TEST_INPUT:ubuffer(data=[0 0 0 0], stride=4):out,name outputBuffer

RWStructuredBuffer<float> outputBuffer;

interface IPrintable
{
    int getHash();
};

extension String : IPrintable
{
    int getHash() { return getStringHash(this); }
}

// A string literal is a `StaticString`, so a literal that is passed as an `IPrintable` needs a
// conformance of that type.
extension StaticString : IPrintable
{
    int getHash() { return getStringHash(this); }
}

int getHash(IPrintable p) { return p.getHash(); }

[numthreads(4, 1, 1)]
void computeMain(uint3 dispatchThreadID : SV_DispatchThreadID)
{
	uint tid = dispatchThreadID.x;

    int hash = getHash("Hello World!");

    // A `String` in device code is the text of a literal as well, and it has the same hash, so
    // the last term is zero.
    int stringHash = getHash(String("Hello World!"));

	float inVal = float(tid) + hash + 1024.0f * float(stringHash - hash);

	outputBuffer[tid] = inVal;
}
