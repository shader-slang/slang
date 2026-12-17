// json-escaping.slang
//
// The JSON reflection output escapes strings with JSON rules: a non-ASCII character becomes
// \uXXXX, "/" becomes "\/", and a byte that is not well-formed UTF-8 — which a Slang
// "\xNN" string escape can produce — is escaped as its byte value instead of being
// decoded as a truncated sequence.

//TEST:REFLECTION(filecheck=CHECK):-target hlsl -profile sm_5_0 -entry main -stage compute -no-codegen

[__AttributeUsage(_AttributeTargets.Var)]
struct NoteAttribute
{
    string s;
    string t;
    string u;
}

struct Héllo
{
    float value;
}

[Note("héllo/world", "\xC3", "\x80")]
Héllo g;

[numthreads(1, 1, 1)]
void main()
{
    if (g.value > 0.0)
    {
    }
}

//CHECK: "version": "1.2"
//CHECK: "fullName": "H\u00e9llo"
//CHECK: "h\u00e9llo\/world"
//CHECK: "\u00c3"
//CHECK: "\u0080"
