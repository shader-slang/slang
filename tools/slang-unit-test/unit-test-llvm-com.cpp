// unit-test-llvm-com.cpp

#include "core/slang-string.h"
#include "slang-com-helper.h"
#include "slang-com-ptr.h"
#include "slang.h"
#include "unit-test-llvm-dll-import.h"
#include "unit-test/slang-unit-test.h"

#include <stdint.h>

using namespace Slang;

// A reference to a COM interface is a pointer to a pointer to a table of functions. Each
// function has the calling convention of a C++ member function, and the object counts the
// references that the code on both sides of the interface holds. These tests check that the
// code of the LLVM back end and the code of a C++ compiler agree on all of that, in both
// directions: each side calls the methods of objects that the other side implements.
//
// The tests `llvmComProgram` and `llvmComLibrary` build a library and a program from Slang
// code, one with the C++ back end, whose code the C++ compiler of the host compiles, and the
// other one with the LLVM back end. The test `llvmComHostCallable` loads the code of the
// library with the JIT, and exchanges objects with the C++ code of this file, which declares
// the interfaces and implements one of them by hand.

namespace LLVMComTest
{

// The types, the interfaces, and the classes that implement them, which the library and the
// program share. `checkShape` and the functions after it call every method of an object and
// compare what the method returned with the value that the caller makes from the same seed.
static const char kSharedSource[] = R"slang(
__extern_cpp int64_t _slang_rt_get_live_object_count();

// Returns the number of the objects of this image that are alive. The C++ back end counts the
// objects of an image in the image, and the LLVM back end counts them in `slang-rt`.
int64_t liveObjectCount()
{
    __target_switch
    {
    case cpp:
        __intrinsic_asm "slang_getLiveObjectCount()";
    case llvm:
        return _slang_rt_get_live_object_count();
    }
}

// A struct of 8 bytes, a struct of 16 bytes, and a struct that no convention returns in
// registers.
struct Small { float a; int b; }
struct Double2 { double x; double y; }
struct Big { float v[8]; }

Small make_Small(int seed)
{
    Small v = { float(seed) + 0.5f, seed + 1 };
    return v;
}
double checksum_Small(Small v) { return double(v.a) * 3.0 + double(v.b) * 5.0; }

Double2 make_Double2(int seed)
{
    Double2 v = { double(seed) + 0.125, double(seed) * 8.0 };
    return v;
}
double checksum_Double2(Double2 v) { return v.x * 3.0 + v.y * 5.0; }

Big make_Big(int seed)
{
    Big v;
    for (int i = 0; i < 8; i++)
        v.v[i] = float(seed + i) * 0.25f;
    return v;
}
double checksum_Big(Big v)
{
    double sum = 0.0;
    for (int i = 0; i < 8; i++)
        sum += double(v.v[i]) * double(i + 1);
    return sum;
}

float3 make_float3(int seed)
{
    return float3(float(seed) + 0.25f, float(seed) * 2.0f, float(seed) - 1.5f);
}
double checksum_float3(float3 v)
{
    return double(v.x) * 2.0 + double(v.y) * 3.0 + double(v.z) * 5.0;
}

// The checksum of the arguments that `IShape.sum` receives in the object whose id is `id`.
double checksum_sumArguments(Small a, Double2 b, Big c, float3 d, int e, int id)
{
    return checksum_Small(a) + checksum_Double2(b) * 2.0 + checksum_Big(c) * 3.0 +
           checksum_float3(d) * 5.0 + double(e + id) * 7.0;
}

// The interface that both images implement and call, whose methods pass each kind of value in
// each direction.
[COM("3F6A1C52-8B0D-4E97-A1C4-5D2E7F908B16")]
interface IShape
{
    int getId();

    // A method returns a struct of each size and a vector.
    Small getSmall(int seed);
    Double2 getDouble2(int seed);
    Big getBig(int seed);
    float3 getVector(int seed);

    // A method takes structs and a vector by value, and writes through `out` and `inout`
    // parameters.
    double sum(Small a, Double2 b, Big c, float3 d, int e);
    void fill(int seed, out Small small, inout Big big);

    // A method returns a reference that the caller owns, as its result and through an `out`
    // parameter.
    IShape makeShape(int id);
    void makeShapeInto(int id, out IShape result);

    // Keeps a reference to `other` in place of the one that the object kept before, and
    // returns the sum of the ids of the two objects.
    int adopt(IShape other);
    int getAdoptedId();
}

// The second interface of an object, whose pointer is not the first one of the object.
[COM("9C4E7A21-05D3-4B68-B7F1-2A6C8E0D4F39")]
interface ILabel
{
    int getLabel();
    Double2 getLabelPair(int seed);
}

// The class of the objects that an image makes. What a method returns depends on `id`, which
// tells the caller that the object that it meant has answered.
class Shape : IShape, ILabel
{
    int id;
    IShape adopted;

    __init(int i) { id = i; }

    int getId() { return id; }
    Small getSmall(int seed) { return make_Small(seed + id); }
    Double2 getDouble2(int seed) { return make_Double2(seed + id); }
    Big getBig(int seed) { return make_Big(seed + id); }
    float3 getVector(int seed) { return make_float3(seed + id); }

    double sum(Small a, Double2 b, Big c, float3 d, int e)
    {
        return checksum_sumArguments(a, b, c, d, e, id);
    }

    void fill(int seed, out Small small, inout Big big)
    {
        small = make_Small(seed + id);
        big.v[3] = big.v[3] + float(id);
    }

    IShape makeShape(int newId) { return new Shape(newId); }
    void makeShapeInto(int newId, out IShape result) { result = new Shape(newId); }

    int adopt(IShape other)
    {
        adopted = other;
        return id + other.getId();
    }
    int getAdoptedId() { return adopted.getId(); }

    int getLabel() { return id * 3; }
    Double2 getLabelPair(int seed) { return make_Double2(seed + id * 3); }
}

// Calls the methods of `shape`, which the other image may implement, and returns the number of
// the first check that failed, or 0.
int checkShape(IShape shape, int seed)
{
    let id = shape.getId();
    if (checksum_Small(shape.getSmall(seed)) != checksum_Small(make_Small(seed + id)))
        return 1;
    if (checksum_Double2(shape.getDouble2(seed)) != checksum_Double2(make_Double2(seed + id)))
        return 2;
    if (checksum_Big(shape.getBig(seed)) != checksum_Big(make_Big(seed + id)))
        return 3;
    if (checksum_float3(shape.getVector(seed)) != checksum_float3(make_float3(seed + id)))
        return 4;

    let sum = shape.sum(
        make_Small(seed), make_Double2(seed + 1), make_Big(seed + 2), make_float3(seed + 3),
        seed + 4);
    if (sum != checksum_sumArguments(
            make_Small(seed), make_Double2(seed + 1), make_Big(seed + 2), make_float3(seed + 3),
            seed + 4, id))
        return 5;

    Small small;
    Big big = make_Big(seed);
    shape.fill(seed, small, big);
    if (checksum_Small(small) != checksum_Small(make_Small(seed + id)))
        return 6;
    if (big.v[3] != make_Big(seed).v[3] + float(id) || big.v[7] != make_Big(seed).v[7])
        return 7;

    // The object makes objects of its own image, whose references this image owns. The second
    // call with `madeInto` releases the object that the first call made.
    IShape made = shape.makeShape(id + 100);
    if (made.getId() != id + 100)
        return 8;
    IShape madeInto;
    shape.makeShapeInto(id + 200, madeInto);
    if (madeInto.getId() != id + 200)
        return 9;
    shape.makeShapeInto(id + 250, madeInto);
    if (madeInto.getId() != id + 250)
        return 10;

    // The object keeps a reference to an object of its own image, and then to an object of this
    // image in its place. The object of this image keeps a reference to an object of the other
    // image in turn, which it releases when the last reference to it goes away.
    if (shape.adopt(made) != id + id + 100)
        return 11;
    if (shape.getAdoptedId() != id + 100)
        return 12;
    IShape local = new Shape(id + 300);
    if (shape.adopt(local) != id + id + 300)
        return 13;
    if (shape.getAdoptedId() != id + 300)
        return 14;
    if (local.adopt(madeInto) != id + 300 + id + 250)
        return 15;
    return 0;
}

// Calls the methods of `label`, the second interface of an object, and returns the number of the
// first check that failed, or 0.
int checkLabel(ILabel label, int seed)
{
    let value = label.getLabel();
    if (checksum_Double2(label.getLabelPair(seed)) != checksum_Double2(make_Double2(seed + value)))
        return 1;
    return 0;
}
)slang";

static const char kLibraryFuncs[] = R"slang(
// The library makes objects that the program calls.
[DllExport] export IShape libraryMakeShape(int id) { return new Shape(id); }
[DllExport] export void libraryMakeShapeInto(int id, out IShape result) { result = new Shape(id); }
[DllExport] export ILabel libraryMakeLabel(int id) { return new Shape(id); }

// The library calls the methods of an object that the program implements.
[DllExport] export int libraryCheckShape(IShape shape, int seed) { return checkShape(shape, seed); }
[DllExport] export int libraryCheckLabel(ILabel label, int seed) { return checkLabel(label, seed); }

[DllExport] export int libraryLiveObjectCount() { return int(liveObjectCount()); }
)slang";

// The text in front of `kProgramFuncs` defines `LIBRARY`, the path of the library.
static const char kProgramFuncs[] = R"slang(
[DllImport(LIBRARY, "libraryMakeShape")]
IShape libraryMakeShape(int id);

[DllImport(LIBRARY, "libraryMakeShapeInto")]
void libraryMakeShapeInto(int id, out IShape result);

[DllImport(LIBRARY, "libraryMakeLabel")]
ILabel libraryMakeLabel(int id);

[DllImport(LIBRARY, "libraryCheckShape")]
int libraryCheckShape(IShape shape, int seed);

[DllImport(LIBRARY, "libraryCheckLabel")]
int libraryCheckLabel(ILabel label, int seed);

[DllImport(LIBRARY, "libraryLiveObjectCount")]
int libraryLiveObjectCount();

// The program calls the methods of objects that the library implements, and returns the number
// of the first check that failed, or 0. The function is not inlined, so that it has released
// every reference when `main` counts the objects.
[noinline]
int checkObjectsOfLibrary(int seed)
{
    IShape shape = libraryMakeShape(seed + 10);
    if (libraryLiveObjectCount() != 1)
        return 101;
    let failedShapeCheck = checkShape(shape, seed);
    if (failedShapeCheck != 0)
        return failedShapeCheck;

    IShape other;
    libraryMakeShapeInto(seed + 20, other);
    if (other.getId() != seed + 20)
        return 102;

    ILabel label = libraryMakeLabel(seed + 30);
    let failedLabelCheck = checkLabel(label, seed);
    if (failedLabelCheck != 0)
        return 200 + failedLabelCheck;
    return 0;
}

// The library calls the methods of objects that the program implements. Returns the number of
// the first check that failed, or 0.
[noinline]
int checkObjectsOfProgram(int seed)
{
    IShape shape = new Shape(seed + 50);
    let failedShapeCheck = libraryCheckShape(shape, seed);
    if (failedShapeCheck != 0)
        return failedShapeCheck;

    ILabel label = new Shape(seed + 60);
    let failedLabelCheck = libraryCheckLabel(label, seed);
    if (failedLabelCheck != 0)
        return 200 + failedLabelCheck;
    return 0;
}

// Prints the check that failed, if one did, and returns the number of failures.
int report(NativeString name, int seed, int failedCheck)
{
    if (failedCheck == 0)
        return 0;
    printf("%s: check %d failed for seed %d\n", name, failedCheck, seed);
    return 1;
}

export __extern_cpp int main()
{
    int failures = 0;
    for (int seed = 1; seed <= 3 && failures == 0; seed++)
    {
        failures += report("objects of the library", seed, checkObjectsOfLibrary(seed));
        failures += report("objects of the program", seed, checkObjectsOfProgram(seed));
    }
    printf("%d checks failed\n", failures);
    printf("%d objects alive in the program\n", int(liveObjectCount()));
    printf("%d objects alive in the library\n", libraryLiveObjectCount());
    return failures;
}
)slang";

// An interface with a base interface and with a method that returns an array, and a class that
// implements it. Only the code that the JIT loads has them: for a class that implements an
// interface with a base interface, the C++ back end generates C++ code that not every C++
// compiler accepts, and for a method that returns an array, C++ code that none accepts.
static const char kInheritanceSource[] = R"slang(
// The base interface of `IScaledValue`.
[COM("D2B85F04-6E19-47A3-8C50-F31A9B7E2C6D")]
interface IValue
{
    int getValue();
    Small getSmallValue(int seed);

    // Native code sees the array result as a struct that holds the array.
    int[4] getValues(int seed);
}

// An interface whose virtual table begins with the methods of its base interface.
[COM("71E0D9B6-2F4A-4C85-93D7-B8A51C6E0F42")]
interface IScaledValue : IValue
{
    int scale(int factor);
    float3 getScaledVector(int factor);
}

// The class that implements `IScaledValue`, and with it the methods of `IValue`.
class ScaledValue : IScaledValue
{
    int value;

    __init(int v) { value = v; }

    int getValue() { return value; }
    Small getSmallValue(int seed) { return make_Small(seed + value); }
    int[4] getValues(int seed)
    {
        int[4] values = { value, value + seed, value + seed * 2, value + seed * 3 };
        return values;
    }
    int scale(int factor) { return value * factor; }
    float3 getScaledVector(int factor) { return make_float3(value * factor); }
}

[DllExport]
export IScaledValue libraryMakeScaledValue(int value)
{
    return new ScaledValue(value);
}

// Calls the methods of `scaled` and of its base interface, and returns the number of the first
// check that failed, or 0.
[DllExport]
export int libraryCheckScaledValue(IScaledValue scaled, int seed)
{
    let value = scaled.getValue();
    if (checksum_Small(scaled.getSmallValue(seed)) != checksum_Small(make_Small(seed + value)))
        return 1;
    if (scaled.scale(seed + 2) != value * (seed + 2))
        return 2;
    if (checksum_float3(scaled.getScaledVector(seed)) != checksum_float3(make_float3(value * seed)))
        return 3;
    let values = scaled.getValues(seed);
    for (int i = 0; i < 4; i++)
    {
        if (values[i] != value + seed * i)
            return 4;
    }
    return 0;
}
)slang";

// What the program prints when every method passed its values and every object was destroyed.
static const char kExpectedOutput[] = "0 checks failed\n"
                                      "0 objects alive in the program\n"
                                      "0 objects alive in the library\n";

// Builds the library and the program, of which the LLVM back end builds `imageFromLLVM`, and
// checks that the objects of each image work in the other one.
static void testProgramAndLibraryObjects(
    UnitTestContext* unitTestContext,
    const char* name,
    LLVMDllImportTest::ImageFromLLVM imageFromLLVM)
{
    StringBuilder librarySource;
    librarySource << kSharedSource << kLibraryFuncs;

    StringBuilder programSource;
    programSource << kSharedSource << kProgramFuncs;

    // These tests have no shared library that the program loads.
    LLVMDllImportTest::testProgramAndLibrary(
        unitTestContext,
        name,
        imageFromLLVM,
        librarySource.produceString(),
        programSource.produceString(),
        String(),
        kExpectedOutput);
}

// ## The C++ declarations of the types and interfaces of the Slang code
//
// Each declaration has the layout of the Slang declaration with the same name, and each
// interface declares its methods in the same order, which is their order in the virtual table.

// `Small` of `kSharedSource`: a struct of 8 bytes.
struct Small
{
    float a;
    int32_t b;
};

// `Double2` of `kSharedSource`: a struct of 16 bytes.
struct Double2
{
    double x;
    double y;
};

// `Big` of `kSharedSource`: a struct that no convention returns in registers.
struct Big
{
    float v[8];
};

// The struct of the elements of a `float3`, which is what native code sees of the vector.
struct Float3
{
    float x;
    float y;
    float z;
};

// The struct that holds the elements of an `int[4]`, which is what native code sees of the
// array.
struct Int4
{
    int32_t v[4];
};

static Small makeSmall(int32_t seed)
{
    return Small{float(seed) + 0.5f, seed + 1};
}

static double checksum(Small v)
{
    return double(v.a) * 3.0 + double(v.b) * 5.0;
}

static Double2 makeDouble2(int32_t seed)
{
    return Double2{double(seed) + 0.125, double(seed) * 8.0};
}

static double checksum(Double2 v)
{
    return v.x * 3.0 + v.y * 5.0;
}

static Big makeBig(int32_t seed)
{
    Big v;
    for (int i = 0; i < 8; i++)
        v.v[i] = float(seed + i) * 0.25f;
    return v;
}

static double checksum(const Big& v)
{
    double sum = 0.0;
    for (int i = 0; i < 8; i++)
        sum += double(v.v[i]) * double(i + 1);
    return sum;
}

static Float3 makeFloat3(int32_t seed)
{
    return Float3{float(seed) + 0.25f, float(seed) * 2.0f, float(seed) - 1.5f};
}

static double checksum(Float3 v)
{
    return double(v.x) * 2.0 + double(v.y) * 3.0 + double(v.z) * 5.0;
}

static double checksumSumArguments(
    Small a,
    Double2 b,
    const Big& c,
    Float3 d,
    int32_t e,
    int32_t id)
{
    return checksum(a) + checksum(b) * 2.0 + checksum(c) * 3.0 + checksum(d) * 5.0 +
           double(e + id) * 7.0;
}

// `IShape` of `kSharedSource`, whose methods pass each kind of value in each direction.
class IShape : public ISlangUnknown
{
public:
    SLANG_COM_INTERFACE(
        0x3f6a1c52,
        0x8b0d,
        0x4e97,
        {0xa1, 0xc4, 0x5d, 0x2e, 0x7f, 0x90, 0x8b, 0x16});

    virtual SLANG_NO_THROW int32_t SLANG_MCALL getId() = 0;
    virtual SLANG_NO_THROW Small SLANG_MCALL getSmall(int32_t seed) = 0;
    virtual SLANG_NO_THROW Double2 SLANG_MCALL getDouble2(int32_t seed) = 0;
    virtual SLANG_NO_THROW Big SLANG_MCALL getBig(int32_t seed) = 0;
    virtual SLANG_NO_THROW Float3 SLANG_MCALL getVector(int32_t seed) = 0;
    virtual SLANG_NO_THROW double SLANG_MCALL
    sum(Small a, Double2 b, Big c, Float3 d, int32_t e) = 0;
    virtual SLANG_NO_THROW void SLANG_MCALL fill(int32_t seed, Small* small, Big* big) = 0;
    virtual SLANG_NO_THROW IShape* SLANG_MCALL makeShape(int32_t id) = 0;
    virtual SLANG_NO_THROW void SLANG_MCALL makeShapeInto(int32_t id, IShape** result) = 0;
    virtual SLANG_NO_THROW int32_t SLANG_MCALL adopt(IShape* other) = 0;
    virtual SLANG_NO_THROW int32_t SLANG_MCALL getAdoptedId() = 0;
};

// `ILabel` of `kSharedSource`, the second interface of an object of the class `Shape`.
class ILabel : public ISlangUnknown
{
public:
    SLANG_COM_INTERFACE(
        0x9c4e7a21,
        0x05d3,
        0x4b68,
        {0xb7, 0xf1, 0x2a, 0x6c, 0x8e, 0x0d, 0x4f, 0x39});

    virtual SLANG_NO_THROW int32_t SLANG_MCALL getLabel() = 0;
    virtual SLANG_NO_THROW Double2 SLANG_MCALL getLabelPair(int32_t seed) = 0;
};

// `IValue` of `kInheritanceSource`, the base interface of `IScaledValue`.
class IValue : public ISlangUnknown
{
public:
    SLANG_COM_INTERFACE(
        0xd2b85f04,
        0x6e19,
        0x47a3,
        {0x8c, 0x50, 0xf3, 0x1a, 0x9b, 0x7e, 0x2c, 0x6d});

    virtual SLANG_NO_THROW int32_t SLANG_MCALL getValue() = 0;
    virtual SLANG_NO_THROW Small SLANG_MCALL getSmallValue(int32_t seed) = 0;
    virtual SLANG_NO_THROW Int4 SLANG_MCALL getValues(int32_t seed) = 0;
};

// `IScaledValue` of `kInheritanceSource`, whose virtual table begins with the methods of
// `IValue`.
class IScaledValue : public IValue
{
public:
    SLANG_COM_INTERFACE(
        0x71e0d9b6,
        0x2f4a,
        0x4c85,
        {0x93, 0xd7, 0xb8, 0xa5, 0x1c, 0x6e, 0x0f, 0x42});

    virtual SLANG_NO_THROW int32_t SLANG_MCALL scale(int32_t factor) = 0;
    virtual SLANG_NO_THROW Float3 SLANG_MCALL getScaledVector(int32_t factor) = 0;
};

// An implementation of `IShape` in C++ that does what the class `Shape` of `kSharedSource`
// does. A new object has one reference, which the code that made the object owns.
class NativeShape : public IShape
{
public:
    // The number of objects of this class that are alive.
    static int32_t s_liveCount;

    explicit NativeShape(int32_t id)
        : m_id(id)
    {
        s_liveCount++;
    }

    virtual ~NativeShape() { s_liveCount--; }

    SLANG_NO_THROW SlangResult SLANG_MCALL queryInterface(SlangUUID const& uuid, void** outObject)
        SLANG_OVERRIDE
    {
        if (uuid != ISlangUnknown::getTypeGuid() && uuid != IShape::getTypeGuid())
            return SLANG_E_NO_INTERFACE;
        addRef();
        *outObject = static_cast<IShape*>(this);
        return SLANG_OK;
    }

    SLANG_NO_THROW uint32_t SLANG_MCALL addRef() SLANG_OVERRIDE { return ++m_referenceCount; }

    SLANG_NO_THROW uint32_t SLANG_MCALL release() SLANG_OVERRIDE
    {
        const uint32_t count = --m_referenceCount;
        if (count == 0)
            delete this;
        return count;
    }

    SLANG_NO_THROW int32_t SLANG_MCALL getId() SLANG_OVERRIDE { return m_id; }

    SLANG_NO_THROW Small SLANG_MCALL getSmall(int32_t seed) SLANG_OVERRIDE
    {
        return makeSmall(seed + m_id);
    }

    SLANG_NO_THROW Double2 SLANG_MCALL getDouble2(int32_t seed) SLANG_OVERRIDE
    {
        return makeDouble2(seed + m_id);
    }

    SLANG_NO_THROW Big SLANG_MCALL getBig(int32_t seed) SLANG_OVERRIDE
    {
        return makeBig(seed + m_id);
    }

    SLANG_NO_THROW Float3 SLANG_MCALL getVector(int32_t seed) SLANG_OVERRIDE
    {
        return makeFloat3(seed + m_id);
    }

    SLANG_NO_THROW double SLANG_MCALL sum(Small a, Double2 b, Big c, Float3 d, int32_t e)
        SLANG_OVERRIDE
    {
        return checksumSumArguments(a, b, c, d, e, m_id);
    }

    SLANG_NO_THROW void SLANG_MCALL fill(int32_t seed, Small* small, Big* big) SLANG_OVERRIDE
    {
        *small = makeSmall(seed + m_id);
        big->v[3] += float(m_id);
    }

    SLANG_NO_THROW IShape* SLANG_MCALL makeShape(int32_t id) SLANG_OVERRIDE
    {
        return new NativeShape(id);
    }

    // The caller has released the reference that `*result` held, so the method only stores.
    SLANG_NO_THROW void SLANG_MCALL makeShapeInto(int32_t id, IShape** result) SLANG_OVERRIDE
    {
        *result = new NativeShape(id);
    }

    SLANG_NO_THROW int32_t SLANG_MCALL adopt(IShape* other) SLANG_OVERRIDE
    {
        m_adopted = other;
        return m_id + other->getId();
    }

    SLANG_NO_THROW int32_t SLANG_MCALL getAdoptedId() SLANG_OVERRIDE { return m_adopted->getId(); }

private:
    uint32_t m_referenceCount = 1;
    int32_t m_id;
    ComPtr<IShape> m_adopted;
};

int32_t NativeShape::s_liveCount = 0;

// An implementation of `IScaledValue` in C++ that does what the class `ScaledValue` of
// `kInheritanceSource` does.
class NativeScaledValue : public IScaledValue
{
public:
    explicit NativeScaledValue(int32_t value)
        : m_value(value)
    {
    }

    virtual ~NativeScaledValue() {}

    SLANG_NO_THROW SlangResult SLANG_MCALL queryInterface(SlangUUID const& uuid, void** outObject)
        SLANG_OVERRIDE
    {
        if (uuid != ISlangUnknown::getTypeGuid() && uuid != IValue::getTypeGuid() &&
            uuid != IScaledValue::getTypeGuid())
            return SLANG_E_NO_INTERFACE;
        addRef();
        *outObject = static_cast<IScaledValue*>(this);
        return SLANG_OK;
    }

    SLANG_NO_THROW uint32_t SLANG_MCALL addRef() SLANG_OVERRIDE { return ++m_referenceCount; }

    SLANG_NO_THROW uint32_t SLANG_MCALL release() SLANG_OVERRIDE
    {
        const uint32_t count = --m_referenceCount;
        if (count == 0)
            delete this;
        return count;
    }

    SLANG_NO_THROW int32_t SLANG_MCALL getValue() SLANG_OVERRIDE { return m_value; }

    SLANG_NO_THROW Small SLANG_MCALL getSmallValue(int32_t seed) SLANG_OVERRIDE
    {
        return makeSmall(seed + m_value);
    }

    SLANG_NO_THROW Int4 SLANG_MCALL getValues(int32_t seed) SLANG_OVERRIDE
    {
        return Int4{{m_value, m_value + seed, m_value + seed * 2, m_value + seed * 3}};
    }

    SLANG_NO_THROW int32_t SLANG_MCALL scale(int32_t factor) SLANG_OVERRIDE
    {
        return m_value * factor;
    }

    SLANG_NO_THROW Float3 SLANG_MCALL getScaledVector(int32_t factor) SLANG_OVERRIDE
    {
        return makeFloat3(m_value * factor);
    }

private:
    uint32_t m_referenceCount = 1;
    int32_t m_value;
};

// Compiles the code of the library at `optimizationLevel`, loads it with the JIT, and exchanges
// objects with it.
static void checkHostCallableObjects(
    slang::IGlobalSession* globalSession,
    SlangOptimizationLevel optimizationLevel)
{
    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_HOST_HOST_CALLABLE;

    slang::CompilerOptionEntry options[2] = {};
    options[0].name = slang::CompilerOptionName::EmitCPUMethod;
    options[0].value.kind = slang::CompilerOptionValueKind::Int;
    options[0].value.intValue0 = int(SLANG_EMIT_CPU_VIA_LLVM);
    options[1].name = slang::CompilerOptionName::Optimization;
    options[1].value.kind = slang::CompilerOptionValueKind::Int;
    options[1].value.intValue0 = int(optimizationLevel);

    slang::SessionDesc sessionDesc = {};
    sessionDesc.targetCount = 1;
    sessionDesc.targets = &targetDesc;
    sessionDesc.compilerOptionEntries = options;
    sessionDesc.compilerOptionEntryCount = SLANG_COUNT_OF(options);

    ComPtr<slang::ISession> session;
    SLANG_CHECK_ABORT(globalSession->createSession(sessionDesc, session.writeRef()) == SLANG_OK);

    StringBuilder source;
    source << kSharedSource << kLibraryFuncs << kInheritanceSource;

    ComPtr<slang::IBlob> diagnostics;
    ComPtr<slang::IModule> module(session->loadModuleFromSourceString(
        "llvmComHostCallable",
        "llvmComHostCallable.slang",
        source.getBuffer(),
        diagnostics.writeRef()));
    if (!module && diagnostics)
    {
        getTestReporter()->message(
            TestMessageType::TestFailure,
            (const char*)diagnostics->getBufferPointer());
    }
    SLANG_CHECK_ABORT(module != nullptr);

    ComPtr<slang::IComponentType> linked;
    SLANG_CHECK_ABORT(module->link(linked.writeRef(), diagnostics.writeRef()) == SLANG_OK);

    ComPtr<slang::IComponentType2> linked2;
    SLANG_CHECK_ABORT(linked->queryInterface(SLANG_IID_PPV_ARGS(linked2.writeRef())) == SLANG_OK);

    ComPtr<ISlangSharedLibrary> library;
    const SlangResult loadResult =
        linked2->getTargetHostCallable(0, library.writeRef(), diagnostics.writeRef());
    if (SLANG_FAILED(loadResult) && diagnostics)
    {
        getTestReporter()->message(
            TestMessageType::TestFailure,
            (const char*)diagnostics->getBufferPointer());
    }
    SLANG_CHECK_ABORT(loadResult == SLANG_OK);

    auto makeShape = (IShape * (*)(int32_t)) library->findFuncByName("libraryMakeShape");
    auto makeScaledValue =
        (IScaledValue * (*)(int32_t)) library->findFuncByName("libraryMakeScaledValue");
    auto checkShape = (int32_t(*)(IShape*, int32_t))library->findFuncByName("libraryCheckShape");
    auto checkScaledValue =
        (int32_t(*)(IScaledValue*, int32_t))library->findFuncByName("libraryCheckScaledValue");
    auto liveObjectCount = (int32_t(*)())library->findFuncByName("libraryLiveObjectCount");
    SLANG_CHECK_ABORT(makeShape && makeScaledValue && checkShape && checkScaledValue);
    SLANG_CHECK_ABORT(liveObjectCount != nullptr);

    // Other tests may have left objects of JIT-compiled code alive, which `slang-rt` counts
    // together with the objects of this module.
    const int32_t liveObjectCountAtStart = liveObjectCount();

    // The C++ code calls the methods of an object that the module implements.
    {
        ComPtr<IShape> shape;
        shape.attach(makeShape(7));
        SLANG_CHECK(liveObjectCount() == liveObjectCountAtStart + 1);

        SLANG_CHECK(shape->getId() == 7);
        SLANG_CHECK(checksum(shape->getSmall(2)) == checksum(makeSmall(9)));
        SLANG_CHECK(checksum(shape->getDouble2(2)) == checksum(makeDouble2(9)));
        SLANG_CHECK(checksum(shape->getBig(2)) == checksum(makeBig(9)));
        SLANG_CHECK(checksum(shape->getVector(2)) == checksum(makeFloat3(9)));
        SLANG_CHECK(
            shape->sum(makeSmall(1), makeDouble2(2), makeBig(3), makeFloat3(4), 5) ==
            checksumSumArguments(makeSmall(1), makeDouble2(2), makeBig(3), makeFloat3(4), 5, 7));

        Small small = {};
        Big big = makeBig(1);
        shape->fill(2, &small, &big);
        SLANG_CHECK(checksum(small) == checksum(makeSmall(9)));
        SLANG_CHECK(big.v[3] == makeBig(1).v[3] + 7.0f && big.v[7] == makeBig(1).v[7]);

        // `addRef` and `release` return the new count of the object.
        SLANG_CHECK(shape->addRef() == 2);
        SLANG_CHECK(shape->release() == 1);

        // The object has one identity: a query on either of its interfaces finds the other
        // one, a query for `ISlangUnknown` yields the same pointer from both, and a query for
        // an interface that the class does not implement fails.
        ComPtr<ILabel> label;
        SLANG_CHECK(
            shape->queryInterface(ILabel::getTypeGuid(), (void**)label.writeRef()) == SLANG_OK);
        SLANG_CHECK_ABORT(label != nullptr);
        SLANG_CHECK((void*)label.get() != (void*)shape.get());
        SLANG_CHECK(label->getLabel() == 21);
        SLANG_CHECK(checksum(label->getLabelPair(2)) == checksum(makeDouble2(23)));

        ComPtr<IShape> shapeOfLabel;
        SLANG_CHECK(
            label->queryInterface(IShape::getTypeGuid(), (void**)shapeOfLabel.writeRef()) ==
            SLANG_OK);
        SLANG_CHECK(shapeOfLabel.get() == shape.get());

        ComPtr<ISlangUnknown> unknownOfShape;
        ComPtr<ISlangUnknown> unknownOfLabel;
        SLANG_CHECK(
            shape->queryInterface(
                ISlangUnknown::getTypeGuid(),
                (void**)unknownOfShape.writeRef()) == SLANG_OK);
        SLANG_CHECK(
            label->queryInterface(
                ISlangUnknown::getTypeGuid(),
                (void**)unknownOfLabel.writeRef()) == SLANG_OK);
        SLANG_CHECK(unknownOfShape != nullptr && unknownOfShape.get() == unknownOfLabel.get());

        // A failed query leaves its output as it was, as the query of the host C++ prelude
        // does, so the output starts with a value that the check can tell from a stored one.
        void* missing = shape.get();
        SLANG_CHECK(
            shape->queryInterface(IScaledValue::getTypeGuid(), &missing) == SLANG_E_NO_INTERFACE);
        SLANG_CHECK(missing == shape.get());

        // The references that the queries returned are counted in the one object.
        SLANG_CHECK(shape->addRef() == 6);
        SLANG_CHECK(shape->release() == 5);
        SLANG_CHECK(liveObjectCount() == liveObjectCountAtStart + 1);

        // The object keeps a reference to a C++ object, which it releases when the last
        // reference to it goes away at the end of this block.
        ComPtr<IShape> native;
        native.attach(new NativeShape(30));
        SLANG_CHECK(shape->adopt(native) == 37);
        SLANG_CHECK(shape->getAdoptedId() == 30);
        native.setNull();
        SLANG_CHECK(NativeShape::s_liveCount == 1);
    }
    SLANG_CHECK(liveObjectCount() == liveObjectCountAtStart);
    SLANG_CHECK(NativeShape::s_liveCount == 0);

    // The virtual table of an interface begins with the methods of its base interface, and a
    // query for the base interface yields an interface with those methods.
    {
        ComPtr<IScaledValue> scaled;
        scaled.attach(makeScaledValue(6));
        SLANG_CHECK(scaled->getValue() == 6);
        SLANG_CHECK(checksum(scaled->getSmallValue(2)) == checksum(makeSmall(8)));
        const Int4 values = scaled->getValues(3);
        SLANG_CHECK(values.v[0] == 6 && values.v[1] == 9 && values.v[2] == 12 && values.v[3] == 15);
        SLANG_CHECK(scaled->scale(5) == 30);
        SLANG_CHECK(checksum(scaled->getScaledVector(3)) == checksum(makeFloat3(18)));

        ComPtr<IValue> value;
        SLANG_CHECK(
            scaled->queryInterface(IValue::getTypeGuid(), (void**)value.writeRef()) == SLANG_OK);
        SLANG_CHECK_ABORT(value != nullptr);
        SLANG_CHECK(value->getValue() == 6);
        SLANG_CHECK(checksum(value->getSmallValue(3)) == checksum(makeSmall(9)));
        SLANG_CHECK(value->getValues(2).v[3] == 12);
    }
    SLANG_CHECK(liveObjectCount() == liveObjectCountAtStart);

    // The module calls the methods of an object that the C++ code implements. Each call leaves
    // the object with a reference to an object of the module, which holds one to another C++
    // object.
    {
        ComPtr<IShape> native;
        native.attach(new NativeShape(11));
        for (int32_t seed = 1; seed <= 3; seed++)
        {
            SLANG_CHECK(checkShape(native, seed) == 0);
            SLANG_CHECK(native->addRef() == 2);
            SLANG_CHECK(native->release() == 1);
            SLANG_CHECK(liveObjectCount() == liveObjectCountAtStart + 1);
            SLANG_CHECK(NativeShape::s_liveCount == 2);
        }
    }
    SLANG_CHECK(liveObjectCount() == liveObjectCountAtStart);
    SLANG_CHECK(NativeShape::s_liveCount == 0);

    // The module calls the methods of a C++ object through an interface with a base interface.
    {
        ComPtr<IScaledValue> native;
        native.attach(new NativeScaledValue(9));
        for (int32_t seed = 1; seed <= 3; seed++)
            SLANG_CHECK(checkScaledValue(native, seed) == 0);
        SLANG_CHECK(native->addRef() == 2);
        SLANG_CHECK(native->release() == 1);
    }
}

} // namespace LLVMComTest

// The LLVM back end builds the program, and the C++ back end the library.
SLANG_UNIT_TEST(llvmComProgram, NoRenderApi)
{
    using namespace LLVMComTest;
    testProgramAndLibraryObjects(
        unitTestContext,
        "llvm-com-program",
        LLVMDllImportTest::ImageFromLLVM::Program);
}

// The LLVM back end builds the library, and the C++ back end the program.
SLANG_UNIT_TEST(llvmComLibrary, NoRenderApi)
{
    using namespace LLVMComTest;
    testProgramAndLibraryObjects(
        unitTestContext,
        "llvm-com-library",
        LLVMDllImportTest::ImageFromLLVM::Library);
}

SLANG_UNIT_TEST(llvmComHostCallable, NoRenderApi)
{
    using namespace LLVMComTest;

    slang::IGlobalSession* globalSession = unitTestContext->slangGlobalSession;
    if (SLANG_FAILED(globalSession->checkPassThroughSupport(SLANG_PASS_THROUGH_LLVM)))
    {
        SLANG_IGNORE_TEST;
    }

    // Without optimization, a method of a virtual table calls the function that converts the
    // arguments, which calls the method of the class. With optimization, LLVM inlines them.
    checkHostCallableObjects(globalSession, SLANG_OPTIMIZATION_LEVEL_NONE);
    checkHostCallableObjects(globalSession, SLANG_OPTIMIZATION_LEVEL_HIGH);
}
