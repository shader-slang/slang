// TODO: Remove `no-downstream-validation` when FXC accepts the output. FXC: downstream compiler 'fxc' doesn't support whole program compilation
//TEST:SIMPLE(filecheck=DEFAULT,no-downstream-validation): -target hlsl -whole-program
// TODO: Remove `no-downstream-validation` when DXC accepts the output. DXC cannot validate `lib_6_2` output: "Must disable validation for unsupported lib_6_1 or lib_6_2 targets".
//TEST:SIMPLE(filecheck=SM62,no-downstream-validation): -target hlsl -profile sm_6_2 -whole-program
//TEST:SIMPLE(filecheck=SM63): -target hlsl -profile sm_6_3 -whole-program

// E41026 reports switch fall-through restructuring, expected only for the SM5.1 fallback.

// DEFAULT: warning[E41026]
// DEFAULT-NOT: {{^export$}}
// DEFAULT: case int(0):
// DEFAULT: x_{{.*}} = 100L
// DEFAULT: result_{{.*}} = x_{{.*}} + value_{{.*}}
// DEFAULT: break
// DEFAULT: case 1L:

// SM62-NOT: warning[E41026]
// SM62-NOT: {{^export$}}
// SM62: exportedSwitch
// SM62: case int(0):
// SM62: x_{{.*}} = 100L
// SM62-NOT: break
// SM62: case 1L:
// SM62: result_{{.*}} = x_{{.*}} + value_{{.*}}
// SM62: break

// SM63-NOT: warning[E41026]
// SM63: {{^export$}}
// SM63: exportedSwitch
// SM63: case int(0):
// SM63: x_{{.*}} = 100L
// SM63-NOT: break
// SM63: case 1L:
// SM63: result_{{.*}} = x_{{.*}} + value_{{.*}}
// SM63: break

export int exportedSwitch(int value)
{
    int result = 0;
    int x = 10;

    switch (value)
    {
    case 0:
        x = 100;
    case 1:
        result = x + value;
        break;
    default:
        result = -1;
        break;
    }

    return result;
}
