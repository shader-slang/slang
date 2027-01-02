//TEST:SIMPLE(diag=CHECK):-target llvm-host-ir -emit-cpu-via-llvm -whole-program -experimental-feature

// The LLVM backend has class instances and no array objects. `RuntimeArrayObject<T>` is a
// class, and the target generates host code, so capability checking accepts the type, and code
// generation reports it. The error does not say that the target lacks class instances, which
// is what a target that generates no host code reports; see
// `tests/diagnostics/runtime-array-object-unsupported-target.slang`.

import slang.collections;

export __extern_cpp int main()
{
    let array = new RuntimeArrayObject<int>(4);
/*CHECK:
        ^^^^^ unsupported builtin type
        ^^^^^ 'RuntimeArrayObject<int>' is not a supported builtin type for the target.
*/
    return array.getCount();
}
