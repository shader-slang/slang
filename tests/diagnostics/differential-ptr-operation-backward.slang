// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//TEST:SIMPLE(diag=CHECK,non-exhaustive): -experimental-feature

struct Address : IDifferentiablePtrType
{
    typealias Differential = Address;
    uint index;
}

Address shift(Address a) { return a; }

// A legacy backward implementation only runs during propagation. The caller
// already needs the gradient address when it receives the pointer result.
__func_extension bwd_diff(shift)(DifferentialPtrPair<Address> a) -> void {}
//CHECK:         ^^^^^^^^ a backward derivative alone cannot supply a differential pointer output

[BackwardDerivative(shiftBackward)]
/*CHECK:
 ^^^^^^^^^^^^^^^^^^ a backward derivative alone cannot supply a differential pointer output
*/
void shiftInPlace(inout Address a) { a.index++; }

void shiftBackward(inout DifferentialPtrPair<Address> a) {}

extension Address
{
    [mutating]
    [BackwardDerivative(shiftBackward)]
/*CHECK:
     ^^^^^^^^^^^^^^^^^^ a backward derivative alone cannot supply a differential pointer output
*/
    void advance() { index++; }
}

void copyAddress(Address src, out Address dest) { dest = src; }

// The legacy backward signature omits the out pointer. The caller would need
// its gradient address before this callback can run.
__func_extension bwd_diff(copyAddress)(DifferentialPtrPair<Address> src) -> void {}
//CHECK:         ^^^^^^^^ a backward derivative alone cannot supply a differential pointer output
