//TEST:SIMPLE(filecheck=CHECK): -target cpp -whole-program -line-directive-mode none

// The C++ that Slang emits for a whole program exports a function from the image that the C++
// becomes only if the function is `[DllExport]`: the wrapper with the native signature gets
// `SLANG_PRELUDE_EXPORT`. `export __extern_cpp` gives a function external linkage and a name
// that is not mangled, which `extern "C"` spells, and the function stays inside the image.

// CHECK: SLANG_PRELUDE_EXPORT
// CHECK-NEXT: int32_t addOne(int32_t
[DllExport]
int addOne(int x)
{
    return x + 1;
}

// CHECK-NOT: SLANG_PRELUDE_EXPORT
// CHECK: extern "C"
// CHECK-NEXT: int32_t addTwo(int32_t
export __extern_cpp int addTwo(int x)
{
    return x + 2;
}

// CHECK-NOT: SLANG_PRELUDE_EXPORT
