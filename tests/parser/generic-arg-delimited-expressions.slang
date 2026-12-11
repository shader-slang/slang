//TEST:SIMPLE:

// These cases exercise operators inside `()`, `[]`, and `{}` within generic arguments.
// Each generic application used as an initializer must match the variable's declared type.

// A generic type for checking folded boolean arguments.
struct Flag<bool B> {}

// A generic type for checking folded integer arguments.
// `Number<2>.value` supplies the left operand of the comparison after the inner application.
struct Number<int N> { static const int value = N; }

// A generic type for checking type arguments, including nested specializations.
struct Type<T> {}

static const int values[] = { 3, 7 };

static Flag<true> grouped = Flag<(2 > 1)>();
static Number<7> subscript = Number<values[2 > 1]>();
static Number<1> call = Number<int(2 >= 1)>();
static Number<sizeof(bool)> builtin = Number<sizeof(2 > 1)>();
static Number<1> initializer = Number<{2 > 1}>();

// The default argument exercises array extent parsing in a generic parameter declaration.
struct DefaultType<T = int[2 > 1 ? 1 : 2]> {}
static DefaultType<int[1]> arrayExtent = DefaultType<>();

static Type<row_major float2x2[1]> modifiedArrayType =
    Type<row_major float2x2[2 > 1 ? 1 : 2]>();

// The comparison follows an inner generic application inside the parentheses.
static Flag<true> afterInnerGeneric = Flag<(Number<2>.value > 1)>();

// Inside the parentheses, `>>` shifts. After `)`, `>>` closes two generic applications.
static Type<Number<2>> nested = Type<Number<(8 >> 2)>>();

// The parser reads the parameter initializer and braced body of the lambda in the second arm.
// The condition selects the first arm so the generic argument folds to the constant `true`.
static Flag<true> lambda = Flag<true ? true : (bool enabled = 2 > 1) =>
{
    return enabled && 2 > 1;
}()>();
