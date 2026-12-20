//TEST:EXECUTABLE(targets=llvm, filecheck=ARGV): -DARGV_IS_NOT_NATIVE_STRING
//TEST:EXECUTABLE(targets=llvm, filecheck=RESULT): -DRESULT_IS_NOT_INT
//TEST:EXECUTABLE(targets=llvm, filecheck=COUNT): -DONE_PARAMETER
//TEST:EXECUTABLE(targets=llvm, filecheck=THREE): -DTHREE_PARAMETERS
//TEST:EXECUTABLE(targets=llvm, filecheck=ARGC): -DARGC_IS_NOT_INT

// The startup code of an executable calls `main` as `int main()` or as
// `int main(int argc, NativeString* argv)`. The LLVM backend reports any other signature as an
// error on every platform, and it does not link the executable. The test of each line fails to
// build its executable, so it checks the output of the compiler. The lines run on `llvm` only,
// because the C++ backend does not check the signature of `main`.

#if defined(ARGV_IS_NOT_NATIVE_STRING)

// ARGV: error[E55220]: unsupported signature of 'main' in an executable
// ARGV: ^^^^ the function 'main' of an executable that the LLVM backend emits must be 'int main()' or 'int main(int argc, NativeString* argv)'
// ARGV-NOT: error
export __extern_cpp int main(int argc, Ptr<int> argv)
{
    return argc + argv[0];
}

#elif defined(RESULT_IS_NOT_INT)

// RESULT: error[E55220]: unsupported signature of 'main' in an executable
// RESULT-NOT: error
export __extern_cpp float main()
{
    return 0.0f;
}

#elif defined(ONE_PARAMETER)

// COUNT: error[E55220]: unsupported signature of 'main' in an executable
// COUNT-NOT: error
export __extern_cpp int main(int argc)
{
    return argc;
}

#elif defined(THREE_PARAMETERS)

// THREE: error[E55220]: unsupported signature of 'main' in an executable
// THREE-NOT: error
export __extern_cpp int main(int argc, NativeString* argv, NativeString* environment)
{
    return argc;
}

#elif defined(ARGC_IS_NOT_INT)

// ARGC: error[E55220]: unsupported signature of 'main' in an executable
// ARGC-NOT: error
export __extern_cpp int main(uint argc, NativeString* argv)
{
    return int(argc);
}

#endif
