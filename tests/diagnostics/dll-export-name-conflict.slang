//TEST:SIMPLE(diag=CHECK): -target cpp -whole-program
//TEST:SIMPLE(diag=CHECK): -target llvm-host-ir -emit-cpu-via-llvm -whole-program -llvm-target-triple x86_64-unknown-linux-gnu

// Native code finds a `[DllExport]` function by its name alone, and that name is the name of
// the declaration, without its parameter types or the namespace around it. Two overloads, or
// two functions of different namespaces, would be exported under one name. The compiler reports
// the second function on the C++ route and on the LLVM route alike. Without the diagnostic the
// C++ compiler rejects the second `extern "C"` function, and the LLVM route exports it under
// another name without a word.

// Each of the two diagnostics below has a note that points here.
[DllExport]
export int addOne(int value)
/*CHECK:
           ^^^^^^ see the other [DllExport] function named 'addOne'
           ^^^^^^ see the other [DllExport] function named 'addOne'
*/
{
    return value + 1;
}

// An overload of an exported function has the same exported name.
[DllExport]
export float addOne(float value)
/*CHECK:
             ^^^^^^ exported name is used by more than one function
             ^^^^^^ another [DllExport] function is already exported as 'addOne'
*/
{
    return value + 1.0f;
}

// So has a function of that name in another namespace.
namespace other
{
[DllExport]
export int addOne(int value, int amount)
/*CHECK:
           ^^^^^^ exported name is used by more than one function
           ^^^^^^ another [DllExport] function is already exported as 'addOne'
*/
{
    return value + amount;
}
}

// A function that is not exported has no exported name, so it can share the name.
int addTwo(int value, int amount)
{
    return value + 2 * amount;
}

[DllExport]
export int addTwo(int value)
{
    return addTwo(value, 1);
}
