//TEST:EXECUTABLE(targets=cpu+llvm, filecheck=CHECK):-experimental-feature

// Checks a struct that holds a dictionary whose values are the struct, together with the
// recursive functions that build and walk it. A dictionary refers to its entries through a
// pointer, so the struct has a finite size, and the generated C++ has to declare the struct
// before the dictionary and define it afterwards. `main` prints the number of objects that
// are still alive at the end, which must be zero.

import slang.collections;

__extern_cpp int64_t _slang_rt_get_live_object_count();

int64_t liveObjectCount()
{
    __target_switch
    {
    case cpp:
        __intrinsic_asm "slang_getLiveObjectCount()";
    case llvm:
        return _slang_rt_get_live_object_count();
    }
}

struct Scope
{
    int value;
    Dictionary<int, Scope> children;
}

Scope makeScope(int depth)
{
    var scope = Scope(depth, Dictionary<int, Scope>());
    if (depth > 0)
    {
        scope.children[1] = makeScope(depth - 1);
        scope.children[2] = makeScope(depth - 1);
    }
    return scope;
}

int sumScope(Scope scope)
{
    int result = scope.value;
    if (let child = scope.children[1])
        result += sumScope(child);
    if (let child = scope.children[2])
        result += sumScope(child);
    return result;
}

// A copy of a scope is a value of its own: replacing a child of the copy leaves the scope as
// it was.
int testCopy()
{
    var scope = makeScope(2);
    var copy = scope;
    copy.children[1] = Scope(100, Dictionary<int, Scope>());
    return sumScope(scope) * 1000 + sumScope(copy);
}

export __extern_cpp int main()
{
    // CHECK: result code = 0
    // CHECK-NEXT: standard error = {
    // CHECK-NEXT: }
    // CHECK-NEXT: standard output = {
    printf("dictionary of the struct: %d\n", sumScope(makeScope(3)));
    // CHECK-NEXT: dictionary of the struct: 11
    printf("copy: %d\n", testCopy());
    // CHECK-NEXT: copy: 4103
    printf("live objects: %d\n", int(liveObjectCount()));
    // CHECK-NEXT: live objects: 0
    return 0;
    // CHECK-NEXT: }
}
