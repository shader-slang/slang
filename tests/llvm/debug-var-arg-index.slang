//TEST:SIMPLE(filecheck=CHECK): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -g3 -O0 -validate-ir

// The argument number of a parameter's debug variable is the parameter's position in the
// function's signature, which also counts the parameters that get no debug variable. `g` has
// a generic struct type, for which we create no debug variable, so `x` is the second argument.

struct G<T>
{
    T v;
}

[noinline]
int scale(G<int> g, int x)
{
    int r = g.v * x;
    return r;
}

export __extern_cpp int main(int argc, Ptr<NativeString> argv)
{
    G<int> g = { argc };
    return scale(g, 3);
}

// CHECK: !DILocalVariable(name: "x", arg: 2,
