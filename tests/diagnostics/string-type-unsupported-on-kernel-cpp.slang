// Regression test for #11297: using the `String` type (and its member
// operations such as `getLength`) when generating kernel C++ code produced
// uncompilable output referencing an undefined `String` type/method, with no
// diagnostic. A `String` in kernel C++/CUDA code is a text that is known when
// the program is compiled, so an operation that needs its bytes when the
// program runs, such as `getLength`, is diagnosed (E55213) at the use site.
//
// `NativeString` (which lowers to `const char*`) remains the supported way to
// work with strings on these targets.

//TEST:SIMPLE(diag=CHECK,non-exhaustive): -target cpp -entry computeMain -stage compute

// A target that is built from kernel C++ has the same restriction.
//TEST:SIMPLE(diag=CHECK,non-exhaustive): -target host-callable -entry computeMain -stage compute

RWStructuredBuffer<int64_t> output;

void computeMain()
{
    let str : String = "123";
    output[0] = str.getLength();
//CHECK:                     ^ E55213
}
