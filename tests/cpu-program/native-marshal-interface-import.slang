//TEST:EXECUTABLE(filecheck=CHECK):

// Checks that a struct of an imported module crosses the boundary to native code by its
// `__INativeMarshal` conformance. This module names only the struct, so linking has to bring
// the witness table of the conformance along with it.
//
// The program has no class and no array object, so it also checks that the marker which keeps
// a converted argument alive is removed when there is no reference to count.

import "native-marshal-interface-module";

// Native code that receives the native value of a `Celsius`.
[DllExport]
export int nativeTenths(int tenths)
{
    return tenths;
}

[DllImport("", "nativeTenths")]
int tenthsOf(Celsius temperature);

// A function for native code, which passes a number of tenths.
[DllExport]
export float degreesOfCelsius(Celsius temperature)
{
    return temperature.degrees;
}

[DllImport("", "degreesOfCelsius")]
float degreesOfTenths(int tenths);

export __extern_cpp int main()
{
    // CHECK: 215
    // CHECK-NEXT: 3.7
    printf("%d\n", tenthsOf(Celsius.fromNativeValue(215)));
    printf("%.1f\n", degreesOfTenths(37));
    return 0;
}
