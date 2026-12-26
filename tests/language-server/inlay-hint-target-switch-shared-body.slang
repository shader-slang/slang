//TEST:LANG_SERVER(filecheck=CHECK):

// Several cases of a `__target_switch` can share one body: the labels of `case hlsl: case glsl:`
// share theirs, and so do the two cases that semantic checking expands `case cpp:` into, one for
// each C++ target. The language server reports the inlay hints of a shared body once, not once
// per case.

int takeAliasCase(int aliasCaseArg)
{
    return aliasCaseArg;
}
int takeTwoLabels(int twoLabelsArg)
{
    return twoLabelsArg;
}
int takeDefault(int defaultArg)
{
    return defaultArg;
}

int useAliasCase()
{
    __target_switch
    {
    case cpp:
        return takeAliasCase(1);
    default:
        return takeDefault(2);
    }
}

int useTwoLabels()
{
    __target_switch
    {
    case hlsl:
    case glsl:
        return takeTwoLabels(3);
    default:
        return takeDefault(4);
    }
}

//CONFIG:slang.inlayHints.parameterNames=true
//INLAY

// CHECK: inlay hints:
// CHECK-NEXT: aliasCaseArg:
// CHECK-NEXT: defaultArg:
// CHECK-NEXT: twoLabelsArg:
// CHECK-NEXT: defaultArg:
// CHECK-NOT: Arg:
