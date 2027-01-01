// shader.slang

// Example of using 'NativeString'

[DllExport]
NativeString getString(NativeString in)
{
    return in;
}

export __extern_cpp __global int intGlobal = 10;

[DllExport]
void setGlobal(int v)
{
    intGlobal = v;
}

[DllExport]
int getGlobal()
{
    return intGlobal;
}

[COM("9E0FCAF0-DE40-4CF1-A6A4-FF24814D32F2")]
interface IDoThings
{
    int doThing(int a, int b);
    int calcHash(NativeString in);
}

[COM("4CEA3168-819E-4E79-987B-8C4FDE6C697D")]
interface ICountGood
{
    int nextCount();
}

export __extern_cpp __global ICountGood globalCounter;

[DllExport]
void setCounter(ICountGood counter)
{
    globalCounter = counter;
}

[DllExport]
int nextCount()
{
    return globalCounter.nextCount();
}

[DllExport]
int calcHash(NativeString text, IDoThings doThings)
{
    return doThings.calcHash(text);
}
