#pragma once

#include "core/slang-array-view.h"
#include "core/slang-basic.h"
#include "slang-hgbc-format.h"
#include "slang-hgvm-events.h"
#include "slang-hgvm-invocation.h"

#include <atomic>
#include <cstddef>
#include <limits>
#include <type_traits>
#include <utility>

namespace Slang::HGVM
{
static constexpr uint64_t kAddressTagShift = 56;
static constexpr uint64_t kAddressPayloadMask = (uint64_t(1) << kAddressTagShift) - 1;
// Staged offsets remain 32-bit even though the uniform address payload leaves 56 bits available.
static constexpr uint64_t kInstructionPayloadLimit = uint64_t(UINT32_MAX) + 1;
static constexpr uint64_t kFramePayloadLimit = uint64_t(UINT32_MAX) + 1;
static constexpr uint32_t kStorageBaseAlignment = 64;
static constexpr uint32_t kInvalidInstructionWordOffset = 0xffffffffu;

struct ObjectHeader;
struct TypeDescriptor;

/// Identifies how the payload of an `Address` locates its bytes.
///
/// `Native` is the only kind a program value of an address type (`Ptr`, `Out`, `InOut`, `Ref`,
/// `BorrowIn`) may have: its payload is a raw host address that stays valid for the lifetime of
/// the storage it names. The other kinds appear only as staged operands and internal VM handles.
/// Consider `absoluteInstruction(12)`: its kind is `InstructionAbsolute`, and its payload names
/// word 12 in the VM's shared staging storage rather than a host pointer.
enum class AddressKind : uint8_t
{
    Native = 0x00,
    FrameRelative = 0x01,
    ConstHeap = 0x02,
    InstructionRelative = 0x03,
    InstructionAbsolute = 0x04,
    Invalid = 0xfe,
    Forbidden = 0xff,
};

/// Stores one logical interpreter address with its address space in the high byte.
///
/// For example, `Address::makeAbsoluteInstruction(12)` stores the instruction tag in bits 63:56
/// and word offset 12 in bits 55:0. A native address instead has a zero tag and stores the
/// complete host pointer in the payload, so its eight bytes equal the pointer value itself.
struct Address
{
    uint64_t value = 0;

    enum class Tag : uint8_t
    {
        Native = 0x00,
        FrameRelative = 0x01,
        ConstHeap = 0x02,
        InstructionRelative = 0x03,
        InstructionAbsolute = 0x04,
        Forbidden = 0xff,
    };

    static Address makeTagged(Tag tag, uint64_t payload)
    {
        SLANG_RELEASE_ASSERT(payload <= kAddressPayloadMask);
        Address result;
        result.value = (uint64_t(tag) << kAddressTagShift) | payload;
        return result;
    }

    /// Encodes an absolute instruction-stack word address when it fits the staged 32-bit offset.
    ///
    /// For example, word 7 stores 7 below the `InstructionAbsolute` tag.
    static Address makeAbsoluteInstruction(uint32_t wordOffset)
    {
        SLANG_ASSERT(wordOffset < kInstructionPayloadLimit);
        return makeTagged(Tag::InstructionAbsolute, wordOffset);
    }

    /// Encodes a byte offset relative to the current frame when it fits the staged 32-bit offset.
    ///
    /// For example, a scalar slot at byte offset 24 stores 24 below the `FrameRelative` tag; a
    /// callee can use the same embedded value because resolution adds that callee's frame base.
    /// Only staged operands use this form; a program value that names frame storage is the
    /// `Native` address of the frame base plus the offset.
    static Address makeRelativeFrame(uint32_t byteOffset)
    {
        SLANG_ASSERT(byteOffset < kFramePayloadLimit);
        return makeTagged(Tag::FrameRelative, byteOffset);
    }

    /// Encodes the byte offset of one object in the interpreter-local const heap.
    ///
    /// For example, a staged `OpMakeDispatcher` laid out at const offset 16 stores 16 below the
    /// `ConstHeap` tag. Reading it resolves directly to the in-place dispatcher object rather than
    /// first loading a separate heap handle.
    static Address makeConstHeap(uint32_t byteOffset)
    {
        SLANG_ASSERT(byteOffset < kFramePayloadLimit);
        return makeTagged(Tag::ConstHeap, byteOffset);
    }

    /// Encodes one raw host address after proving that its high byte is available for the tag.
    ///
    /// The check is deliberately performed before masking. Architectures or allocator modes that
    /// return tagged pointers must fail here instead of silently changing the host address.
    static Address fromNativePointer(const void* pointer)
    {
        static_assert(sizeof(uintptr_t) <= sizeof(uint64_t));
        uint64_t rawPointer = uint64_t(reinterpret_cast<uintptr_t>(pointer));
        SLANG_RELEASE_ASSERT((rawPointer & ~kAddressPayloadMask) == 0);
        return makeTagged(Tag::Native, rawPointer);
    }

    static Address fromObject(ObjectHeader* object) { return fromNativePointer(object); }

    /// Decodes the address-space tag without inspecting the addressed value.
    ///
    /// For example, a staged `FrameRelative` operand needs the current frame base added, while a
    /// `Native` address already is the host pointer.
    SLANG_FORCE_INLINE AddressKind getKind() const
    {
        if (!value)
            return AddressKind::Invalid;
        uint8_t kind = uint8_t(value >> kAddressTagShift);
        SLANG_ASSERT(
            kind != uint8_t(Tag::Forbidden) && "HGVM rejected a forbidden high-half address");
        SLANG_ASSERT(
            kind <= uint8_t(Tag::InstructionAbsolute) && "HGVM encountered an unknown address tag");
        return AddressKind(kind);
    }

    /// Returns the unsigned payload used by frame, const, and absolute-instruction forms.
    ///
    /// For example, an instruction address with payload 12 returns instruction word offset 12.
    uint64_t getUnsignedPayload() const { return value & kAddressPayloadMask; }

    /// Returns the sign-extended 56-bit displacement from a relative instruction address.
    ///
    /// For example, a displacement of `-1` resolves to the word immediately before the current
    /// function record.
    int32_t getInstructionDisplacement() const
    {
        uint64_t payload = getUnsignedPayload();
        if (payload & (uint64_t(1) << 55))
            payload |= ~kAddressPayloadMask;
        SLANG_RELEASE_ASSERT(
            int64_t(payload) >= std::numeric_limits<int32_t>::min() &&
            int64_t(payload) <= std::numeric_limits<int32_t>::max());
        return int32_t(int64_t(payload));
    }

    /// Returns the raw host pointer without changing the ownership of what it names.
    void* getNativePointer() const
    {
        SLANG_ASSERT(getKind() == AddressKind::Native);
        return reinterpret_cast<void*>(uintptr_t(getUnsignedPayload()));
    }

    ObjectHeader* getObject() const { return static_cast<ObjectHeader*>(getNativePointer()); }

    explicit operator bool() const { return value != 0; }

    /// Adds a byte displacement without changing the address kind.
    ///
    /// Consider a native address for `value` and a staged field offset of eight bytes: this
    /// returns the native address for `value.field`, whether `value` lives in a frame, a class
    /// object, or any other host storage. A staged frame-relative cleanup operand stays
    /// frame-relative. Instruction-stack addresses remain word-addressed, so their byte
    /// displacements are passed separately to `resolveAddressAt`.
    Address addByteOffset(uint32_t byteOffset) const
    {
        AddressKind kind = getKind();
        if (kind == AddressKind::Native)
        {
            uint8_t* pointer = static_cast<uint8_t*>(getNativePointer());
            return fromNativePointer(pointer + byteOffset);
        }
        SLANG_ASSERT(kind == AddressKind::FrameRelative);
        uint64_t payload = getUnsignedPayload();
        SLANG_RELEASE_ASSERT(byteOffset <= kAddressPayloadMask - payload);
        return makeTagged(Tag::FrameRelative, payload + byteOffset);
    }
};

static_assert(sizeof(Address) == sizeof(uint64_t));
static_assert(uint8_t(AddressKind::Native) == uint8_t(Address::Tag::Native));
static_assert(uint8_t(AddressKind::FrameRelative) == uint8_t(Address::Tag::FrameRelative));
static_assert(uint8_t(AddressKind::ConstHeap) == uint8_t(Address::Tag::ConstHeap));
static_assert(
    uint8_t(AddressKind::InstructionRelative) == uint8_t(Address::Tag::InstructionRelative));
static_assert(
    uint8_t(AddressKind::InstructionAbsolute) == uint8_t(Address::Tag::InstructionAbsolute));
static_assert(uint8_t(AddressKind::Forbidden) == uint8_t(Address::Tag::Forbidden));

/// Stores the fixed-width interpreter representation of every source-language `String`.
///
/// Consider the literal `"hello"`: `literalBytes` is the native address of five NUL-terminated
/// bytes in the program's literal segment, `byteCount` is five, and `owner` is null. The result
/// of `format("{}", value)` instead leaves `literalBytes` invalid and owns a `StringObject`.
/// Keeping both cases in the same trivial value lets calls, returns, aggregate construction,
/// loads, and stores copy exactly 24 bytes.
struct StringValue
{
    Address literalBytes;
    uint32_t byteCount = 0;
    Address owner;
};

static_assert(sizeof(StringValue) == 24);
static_assert(offsetof(StringValue, owner) == 16);
static_assert(std::is_trivially_copyable_v<StringValue>);

/// Classifies the interpreter representation of a managed HGVM type without C++ RTTI.
///
/// Consider a staged buffer-dimensions operation: its record already says `StructuredBuffer`, so
/// execution checks the object's `TypeDescriptor::kind` in debug builds and casts directly to the
/// corresponding C++ type instead of looking up an HGBC type. The same classification describes
/// the static type of a managed value slot for staging and the debugger.
enum class HeapObjectKind : uint32_t
{
    StructuredBuffer,
    Texture2D,
    String,
    ByteStream,
    DeferredReadback,
    Timer,
    Window,
    Surface,
    Class,
    RuntimeArray,
    Box,
    RaytracingPipeline,
    RayAccelerationStructure,
};

static constexpr uint32_t kHeapObjectKindCount =
    uint32_t(HeapObjectKind::RayAccelerationStructure) + 1;

class ManagedHeap;

/// Begins every HGVM heap object, so that any engine finds the reference count and the dynamic
/// type of an object at the same offsets from its address.
///
/// Consider a class instance referenced from two frame slots: both slots hold the native address
/// of this header, `rc` is two, and `type` names the class's descriptor. When the second
/// reference is released, `rc` reaches zero and the descriptor's `destroy` releases the
/// instance's managed fields and frees its storage.
///
/// A positive count is a local-mode count that only the owning thread touches, so it changes
/// through a relaxed load and a relaxed store rather than an atomic read-modify-write; both compile
/// to ordinary loads and stores. Negative counts are reserved for a shared mode that stores `-n`
/// and changes only through atomic read-modify-write, and zero is reserved as well. Keeping the
/// field a `std::atomic` makes both modes well-defined C++ without an atomic view of a plain
/// integer.
struct ObjectHeader
{
    explicit ObjectHeader(const TypeDescriptor* objectType)
        : rc(1), type(objectType)
    {
    }
    ObjectHeader(const ObjectHeader&) = delete;
    ObjectHeader& operator=(const ObjectHeader&) = delete;

    std::atomic<int64_t> rc;
    const TypeDescriptor* type;
};

static_assert(std::is_standard_layout_v<ObjectHeader>);
static_assert(std::atomic<int64_t>::is_always_lock_free);
static_assert(offsetof(ObjectHeader, rc) == 0);
static_assert(offsetof(ObjectHeader, type) == 8);
static_assert(sizeof(ObjectHeader) == 16);

/// Releases everything an object owns and frees its storage after its count reaches zero.
using DestroyObjectFunc = void (*)(ObjectHeader* object) noexcept;

/// Lists the offsets of the fields inside an object that each hold one owning reference.
///
/// The offsets live in the owning `ManagedHeap`'s descriptor storage, so a descriptor stays a
/// trivially copyable value.
struct ManagedFieldOffsets
{
    const uint32_t* offsets;
    uint32_t count;

    ConstArrayView<uint32_t> getView() const { return makeConstArrayView(offsets, Index(count)); }
};

/// Describes the fields of a class instance, which follow the header in the same allocation.
struct ClassObjectLayout
{
    /// Object-relative offsets of the reference-holding fields.
    ManagedFieldOffsets managedFields;
};

/// Describes the payload of a box, which follows the header in the same allocation.
struct BoxObjectLayout
{
    uint32_t payloadByteOffset;
    uint32_t payloadByteSize;
    /// Payload-relative offsets of the reference-holding fields.
    ManagedFieldOffsets managedFields;
};

/// Describes the elements of a runtime array, which follow the header in the same allocation.
struct RuntimeArrayObjectLayout
{
    /// Places the first element after the header, aligned for the element type.
    uint32_t payloadByteOffset;
    uint32_t elementByteStride;
    /// Element-relative offsets of the reference-holding fields.
    ManagedFieldOffsets elementManagedFields;
};

/// Describes one dynamic object type for operations that receive only an object reference.
///
/// Consider `class Holder { Counter child; uint count; }`: every `Holder` instance points at the
/// same descriptor, whose class layout lists the offset of `child`, so destroying an instance
/// releases `child` without per-object metadata. A texture instead points at a descriptor whose
/// `destroy` runs the C++ destructor of its interpreter wrapper and has no layout. Only classes,
/// boxes, and runtime arrays have a layout, and `kind` selects which member of the layout union
/// is active; the accessors assert that selection. Every descriptor belongs to one VM's
/// `ManagedHeap`, which outlives all objects of that VM.
struct TypeDescriptor
{
    DestroyObjectFunc destroy = nullptr;
    HeapObjectKind kind = HeapObjectKind::Class;
    ManagedHeap* heap = nullptr;
    /// Names the canonical staged type of a class or runtime array, or the payload type of a box.
    /// Programs that load the same type share it; host objects leave it null.
    Address typeAddress;

    const ClassObjectLayout& getClassLayout() const
    {
        SLANG_ASSERT(kind == HeapObjectKind::Class);
        return classLayout;
    }
    const BoxObjectLayout& getBoxLayout() const
    {
        SLANG_ASSERT(kind == HeapObjectKind::Box);
        return boxLayout;
    }
    const RuntimeArrayObjectLayout& getRuntimeArrayLayout() const
    {
        SLANG_ASSERT(kind == HeapObjectKind::RuntimeArray);
        return runtimeArrayLayout;
    }

    union
    {
        ClassObjectLayout classLayout = {};
        BoxObjectLayout boxLayout;
        RuntimeArrayObjectLayout runtimeArrayLayout;
    };
};

/// Destroys an object whose count has reached zero, deferring deep chains to a worklist.
void destroyObject(ObjectHeader* object) noexcept;

// The VM does not run on multiple threads yet, so every object is in local mode and reference
// counting needs no atomic read-modify-write. In local mode the count is positive and only the
// thread that owns the object changes it, through a relaxed load followed by a relaxed store,
// which compile to ordinary loads and stores. The negative shared mode is reserved and not yet
// enabled; see `ObjectHeader` for the encoding. The assertions below catch any count outside
// local mode.

/// Adds one reference to a local-mode object.
SLANG_FORCE_INLINE void retainObject(ObjectHeader* object)
{
    int64_t count = object->rc.load(std::memory_order_relaxed);
    SLANG_ASSERT(count > 0 && "HGVM retained an object that is not in local mode");
    object->rc.store(count + 1, std::memory_order_relaxed);
}

/// Drops one reference to a local-mode object and destroys the object at the last reference.
SLANG_FORCE_INLINE void releaseObject(ObjectHeader* object)
{
    int64_t count = object->rc.load(std::memory_order_relaxed);
    SLANG_ASSERT(count > 0 && "HGVM released an object that is not in local mode");
    object->rc.store(count - 1, std::memory_order_relaxed);
    if (count == 1)
        destroyObject(object);
}

/// Holds one counted reference to a heap object from C++ code, such as a pending GPU batch.
///
/// For example, `HeapRef<Texture2DObject>(texture)` retains `texture` until the reference is
/// destroyed, while `HeapRef<Texture2DObject>::adopt(allocateTexture())` takes over the
/// allocation's initial reference without retaining it again. As with `RefPtr`, a raw pointer
/// converts implicitly and is retained, so `leases.add(buffer)` keeps `buffer` alive.
template<typename T = ObjectHeader>
class HeapRef
{
public:
    HeapRef() = default;
    HeapRef(T* object)
        : m_object(object)
    {
        if (m_object)
            retainObject(m_object);
    }
    HeapRef(const HeapRef& other)
        : HeapRef(other.m_object)
    {
    }
    HeapRef(HeapRef&& other) noexcept
        : m_object(other.m_object)
    {
        other.m_object = nullptr;
    }
    ~HeapRef() { reset(); }

    HeapRef& operator=(HeapRef other) noexcept
    {
        std::swap(m_object, other.m_object);
        return *this;
    }

    /// Takes over one existing reference to `object`.
    static HeapRef adopt(T* object)
    {
        HeapRef result;
        result.m_object = object;
        return result;
    }

    void reset()
    {
        if (T* object = m_object)
        {
            m_object = nullptr;
            releaseObject(object);
        }
    }

    T* get() const { return m_object; }
    T* operator->() const { return m_object; }
    explicit operator bool() const { return m_object != nullptr; }

private:
    T* m_object = nullptr;
};

/// Distinguishes fixed-width scalar and aggregate data from variable-sized binary literal bytes.
///
/// For example, `OpFloatLit` is `Scalar`, a fixed-size array is `Array`, and every source `String`
/// is a fixed-width `StringValue`. Only `Binary` names raw variable-sized bytes directly.
enum class ValueKind : uint32_t
{
    Scalar,
    Vector,
    Matrix,
    Struct,
    Array,
    Address,
    HeapObject,
    ConstObject,
    String,
    Binary,
};

/// Identifies the execution layout stored in a staged type descriptor.
///
/// For example, `uint` is `Scalar`, `struct Pair { uint x; float y; }` is `Struct`,
/// `Array<Pair, 3>` is `Array`, and `Ptr<Pair>` is `Address`. Resources, classes, streams, and
/// deferred values use `HeapObject`; their ownership is expressed by managed-leaf offsets rather
/// than additional type kinds.
enum class TypeKind : uint32_t
{
    Scalar,
    Vector,
    Matrix,
    Struct,
    Array,
    Address,
    HeapObject,
    String,
    TaggedUnion,
};

/// Stores an initialized case and one owning payload handle without overlapping payload bytes.
/// Zeroed frame storage has no active case, including when zero is a declared case tag.
struct TaggedUnionValue
{
    uint32_t caseIndexPlusOne = 0;
    uint32_t caseTag = 0;
    Address payload;
};

/// Records whether a managed buffer reference is exposed to a shader through a descriptor heap.
enum class DescriptorAccess : uint32_t
{
    None,
    Read,
    ReadWrite,
};

/// Describes the packed scalar lanes used by scalar, vector, and matrix values.
///
/// Consider `float3x2`: it has three rows, two columns, and six `Float32` lanes in row-major
/// logical order. The source matrix-layout decoration is retained separately because it affects
/// GPU marshalling, not arithmetic on the interpreter's canonical value representation.
struct NumericLayout
{
    ScalarType scalarType = ScalarType::UInt32;
    uint32_t rowCount = 1;
    uint32_t columnCount = 1;
    uint32_t laneCount = 1;
    uint32_t laneByteStride = 0;
};

/// Identifies which embedded HGBC operation realizes one const-heap object.
/// The lazy path uses this kind once on first access; later dispatches borrow the resolved object.
enum class LazyObjectKind : uint32_t
{
    SlangModule,
    SlangEntryPoint,
    ComputeDispatcher,
    GraphicsPipeline,
    TypeLayout,
    LayoutConverter,
};

/// Selects the shader resource/result scalar family used by a staged texture blit.
///
/// For example, RGBA32Uint to RGBA16Float uses `UInt` source loads and `Float` fragment output;
/// this decision is made from the explicit endpoint types once during staging.
enum class TextureScalarClass : uint32_t
{
    Float,
    Int,
    UInt,
};


} // namespace Slang::HGVM
