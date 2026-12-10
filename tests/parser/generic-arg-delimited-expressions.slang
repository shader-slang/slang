//TEST:SIMPLE:

struct Flag<bool B> {}
struct Number<int N> { static const int value = N; }
struct Type<T> {}

static const int values[] = { 3, 7 };

static Flag<true> grouped = Flag<(2 > 1)>();
static Number<7> subscript = Number<values[2 > 1]>();
static Number<1> call = Number<int(2 >= 1)>();
static Number<sizeof(bool)> builtin = Number<sizeof(2 > 1)>();
static Number<1> initializer = Number<{2 > 1}>();

struct DefaultType<T = int[2 > 1 ? 1 : 2]> {}
static DefaultType<int[1]> arrayExtent = DefaultType<>();

static Type<row_major float2x2[1]> modifiedArrayType =
    Type<row_major float2x2[2 > 1 ? 1 : 2]>();

// The comparison follows an inner generic application inside the parentheses.
static Flag<true> afterInnerGeneric = Flag<(Number<2>.value > 1)>();

// Inside the parentheses, `>>` shifts. After `)`, `>>` closes two generic applications.
static Type<Number<2>> nested = Type<Number<(8 >> 2)>>();

// The conditional folds to `true` after parsing the lambda's parameter initializer and body.
static Flag<true> lambda = Flag<true ? true : (bool enabled = 2 > 1) =>
{
    return enabled && 2 > 1;
}()>();
