//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -target host-cpp -entry main -stage compute

// A `[DllImport]` or `[DllExport]` signature, and a `[COM]` interface method implemented in Slang,
// rejects managed types, whose lifetime native code cannot honor: a `String` where no call
// converts it, and any class, resource, ordinary interface, unsized array, or aggregate or
// pointer that contains a managed type. A `String` is converted as a by-value input parameter,
// and in a call of native code also as the result and as an `out`, `inout` or `__constref`
// parameter, which `native-marshal-by-reference.slang` covers. A `[COM]` interface is accepted
// on its own, but not inside an aggregate, where copying its bytes would skip its reference
// count. Each diagnostic points at the function's declaration line, which follows its attribute.
// `dll-import-plain-data-signature.slang` and `dll-export-com-interface-cpp-target.slang` cover
// the accepted forms.

struct Named
{
    String name;
    int id;
}

class Node
{
    int value;
}

// `next` refers back to `ListNode` before the managed `name` is reached, so classifying it
// revisits the type that is already being classified.
struct ListNode
{
    ListNode* next;
    String name;
}

interface IValue
{
    int getValue();
}

struct ValueImpl : IValue
{
    int getValue() { return 1; }
}

[COM("6F1B2C3D-4E5F-4A6B-8C7D-9E0F1A2B3C4D")]
interface IThing
{
    int getValue();
}

struct ThingHolder
{
    IThing thing;
    int id;
}

enum ImportError
{
    Missing = 1,
}

[COM("7A2C3D4E-5F60-4B7C-9D8E-0F1A2B3C4D5E")]
interface INamed
{
    String getName();
}

class NamedObject : INamed
{
    // CHECK-DAG: dll-signature-managed-types.slang:[[# @LINE+2]]:
    // CHECK-DAG: 'NamedObject.getName' cannot use 'string' as a result;
    String getName()
    {
        return "x";
    }
}

// CHECK-DAG: dll-signature-managed-types.slang:[[# @LINE+3]]:
// CHECK-DAG: 'exportString' cannot use 'string' as a result;
[DllExport]
export String exportString()
{
    return "x";
}

// CHECK-DAG: dll-signature-managed-types.slang:[[# @LINE+3]]:
// CHECK-DAG: 'exportOutString' cannot use 'string' as a by-reference parameter;
[DllExport]
export void exportOutString(out String text)
{
    text = "x";
}

// CHECK-DAG: dll-signature-managed-types.slang:[[# @LINE+3]]:
// CHECK-DAG: 'exportNamed' cannot use 'Named' as a parameter;
[DllExport]
export int exportNamed(Named value)
{
    return value.id;
}

// CHECK-DAG: dll-signature-managed-types.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importNamedArray' cannot use 'array<Named,2>' as a parameter;
[DllImport("native", "importNamedArray")]
int importNamedArray(Named values[2]);

// CHECK-DAG: dll-signature-managed-types.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importClass' cannot use 'Node' as a parameter;
[DllImport("native", "importClass")]
void importClass(Node node);

// CHECK-DAG: dll-signature-managed-types.slang:[[# @LINE+3]]:
// CHECK-DAG: 'exportInOutString' cannot use 'string' as a by-reference parameter;
[DllExport]
export void exportInOutString(inout String text)
{
    text = "x";
}

// CHECK-DAG: dll-signature-managed-types.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importStringPointer' cannot use '{{.*}}' as a parameter;
[DllImport("native", "importStringPointer")]
void importStringPointer(String* text);

// A `ref` parameter is the variable of the caller itself, and a conversion gives native code a
// copy.
//
// CHECK-DAG: dll-signature-managed-types.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importRefString' cannot use 'string' as a 'ref' parameter;
[DllImport("native", "importRefString")]
void importRefString(__ref String text);

// The direction of the call makes no difference to a `ref` parameter.
//
// CHECK-DAG: dll-signature-managed-types.slang:[[# @LINE+3]]:
// CHECK-DAG: 'exportRefString' cannot use 'string' as a 'ref' parameter;
[DllExport]
export void exportRefString(__ref String text)
{
    text = "x";
}

// A function that `throws` returns its value and its error in one struct, so its `String`
// result is a `String` inside another type, which no call converts.
//
// CHECK-DAG: dll-signature-managed-types.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importStringOrThrow' cannot use '{{.*}}' as a result;
[DllImport("native", "importStringOrThrow")]
String importStringOrThrow() throws ImportError;

// CHECK-DAG: dll-signature-managed-types.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importBuffer' cannot use '{{.*}}StructuredBuffer{{.*}}' as a parameter;
[DllImport("native", "importBuffer")]
void importBuffer(RWStructuredBuffer<int> buffer);

// CHECK-DAG: dll-signature-managed-types.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importNamedTuple' cannot use '{{.*}}' as a parameter;
[DllImport("native", "importNamedTuple")]
void importNamedTuple(Tuple<int, Named> value);

// CHECK-DAG: dll-signature-managed-types.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importUnsized' cannot use '{{.*}}' as a by-reference parameter;
[DllImport("native", "importUnsized")]
void importUnsized(inout int values[]);

// CHECK-DAG: dll-signature-managed-types.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importList' cannot use '{{.*}}' as a parameter;
[DllImport("native", "importList")]
void importList(ListNode* head);

// CHECK-DAG: dll-signature-managed-types.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importValue' cannot use 'IValue' as a parameter;
[DllImport("native", "importValue")]
int importValue(IValue value);

// CHECK-DAG: dll-signature-managed-types.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importThingHolder' cannot use '{{.*}}' as a parameter;
[DllImport("native", "importThingHolder")]
int importThingHolder(ThingHolder* holder);

[DllImport("native", "importNamedObject")]
void importNamedObject(INamed named);

RWStructuredBuffer<int> gBuffer;

export __extern_cpp int main()
{
    Named values[2];
    values[0].id = 0;
    values[1].id = 1;
    String text = "a";
    int unsized[] = { 1, 2 };
    importNamedArray(values);
    importClass(new Node());
    importStringPointer(&text);
    importRefString(text);
    do
    {
        text = try importStringOrThrow();
    }
    catch (error: ImportError)
    {
    }
    importBuffer(gBuffer);
    importNamedTuple(makeTuple(1, values[0]));
    importUnsized(unsized);
    importList(nullptr);
    ValueImpl value;
    importValue(value);
    importThingHolder(nullptr);
    importNamedObject(new NamedObject());
    return 0;
}
