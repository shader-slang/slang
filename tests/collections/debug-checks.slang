//TEST:SIMPLE(filecheck=DEBUG):-target host-cpp -stage compute -entry computeMain -experimental-feature -g
//TEST:SIMPLE(filecheck=PLAIN):-target host-cpp -stage compute -entry computeMain -experimental-feature

// Checks which operations of the containers check their arguments. A program that is compiled
// with debug information ends with an error when an index is out of range, when an empty list
// is asked for its last element, or when a dictionary is read at a key that it does not have.
// A program without debug information has no code for these checks.

import slang.collections;

int readElement(ArrayList<int> list, int index)
{
    return list[index];
}

void writeElement(inout ArrayList<int> list, int index)
{
    list[index] = 7;
}

void insertElement(inout ArrayList<int> list, int index)
{
    list.insert(index, 7);
}

int removeLastElement(inout ArrayList<int> list)
{
    return list.removeLast();
}

int removeElement(inout ArrayList<int> list, int index)
{
    return list.removeAt(index);
}

int readValue(Dictionary<int, int> table, int key)
{
    return table[key];
}

int readEntryKey(Dictionary<int, int> table, int index)
{
    return table.getKey(index);
}

int readEntryValue(Dictionary<int, int> table, int index)
{
    return table.getValue(index);
}

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    var list = ArrayList<int>();
    list.add(1);
    list.add(2);
    writeElement(list, 1);
    insertElement(list, 2);
    printf("%d %d\n", readElement(list, 0), removeLastElement(list));
    printf("%d\n", removeElement(list, 0));

    var table = Dictionary<int, int>();
    table[3] = 30;
    printf("%d %d %d\n", readValue(table, 3), readEntryKey(table, 0), readEntryValue(table, 0));
}

// Every operation has a message of its own, so a message in the generated code shows that the
// check of its operation is there.

// DEBUG-DAG: slang_endProgramWithError({{.*}}"`ArrayList` was read at index %d, which is out of range for count %d"
// DEBUG-DAG: slang_endProgramWithError({{.*}}"`ArrayList` was written at index %d, which is out of range for count %d"
// DEBUG-DAG: slang_endProgramWithError({{.*}}"`ArrayList.insert` was called with index %d, which is out of range for count %d"
// DEBUG-DAG: slang_endProgramWithError({{.*}}"`ArrayList.removeLast` was called on an empty list"
// DEBUG-DAG: slang_endProgramWithError({{.*}}"`ArrayList.removeAt` was called with index %d, which is out of range for count %d"
// DEBUG-DAG: slang_endProgramWithError({{.*}}"`Dictionary` was read at a key that it has no entry for"
// DEBUG-DAG: slang_endProgramWithError({{.*}}"`Dictionary.getKey` was called with entry %d, which is out of range for count %d"
// DEBUG-DAG: slang_endProgramWithError({{.*}}"`Dictionary.getValue` was called with entry %d, which is out of range for count %d"

// The messages share these three endings. The first directive that is not a `-NOT` splits the
// generated code in two parts, and each part is searched.

// PLAIN-NOT: which is out of range for count
// PLAIN-NOT: was called on an empty list
// PLAIN-NOT: was read at a key that it has no entry for
// PLAIN: static void writeElement_0(
// PLAIN-NOT: which is out of range for count
// PLAIN-NOT: was called on an empty list
// PLAIN-NOT: was read at a key that it has no entry for
