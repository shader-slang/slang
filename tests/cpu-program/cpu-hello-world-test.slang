//TEST:EXECUTABLE(targets=cpu+llvm):

export __extern_cpp int main()
{
    printf("Hello World.\n");
    return 0;
}
