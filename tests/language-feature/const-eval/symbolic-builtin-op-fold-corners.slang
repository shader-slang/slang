// Division and remainder by -1 in array sizes that depend on a generic value parameter. The
// front end folds them in `BuiltinOperationIntVal::tryFoldImpl` once the generic is specialized,
// through `MathIntOps::div` and `MathIntOps::rem`, which do not use a host division instruction
// that would trap (SIGFPE) on `INT_MIN / -1`. For `N == INT_MIN`, the quotient does not fit in
// `int`, so both results are target-defined and the front end leaves them unfolded; the arguments
// below avoid that case.
//TEST:INTERPRET(filecheck=CHECK):

int divNeg1<int N>()
{
    int a[N / -1]; // N / -1 == -N, unless N == INT_MIN
    return a.getCount();
}
int modNeg1<int N>()
{
    int a[(N % -1) + 5]; // N % -1 == 0 unless N == INT_MIN  ->  size 5
    return a.getCount();
}

void main()
{
    printf("%d\n", divNeg1<-12>()); // -(-12) = 12
    //CHECK: 12
    printf("%d\n", modNeg1<99>()); // 0 + 5 = 5
    //CHECK: 5
}
