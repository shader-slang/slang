// slang-serialize-ir.cpp
#include "slang-serialize-ir.h"

#include "core/slang-blob-builder.h"
#include "core/slang-common.h"
#include "core/slang-dictionary.h"
#include "core/slang-performance-profiler.h"
#include "core/slang-riff.h"
#include "slang-serialize-fossil.h"
#include "slang-serialize-source-loc.h"
#include "slang-serialize.h"
#include "slang-tag-version.h"
#include "slang.h"
#include "slang/ir/slang-ir-insts-stable-names.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-validate.h"
#include "slang/slang-builtin-ir.h"

#include <atomic>
#include <memory>
#include <mutex>
#include <set>

//
#include "serialization/slang-serialize-ir.cpp.fiddle"

FIDDLE()
namespace Slang
{

//
// We wrap everything up in an IRModuleInfo, to prepare for the case in which
// we want to serialize some sidecar information to help with on-demand loading
// or backwards compat
//
// For all the aggregate structs here we'll use Fiddle to generate the
// deserialization code.
//
FIDDLE()
struct IRModuleInfo
{
    FIDDLE(...)
    // Include this here so that if we need to change the way we serialize
    // things and maintain backwards compat we can increment this value, for
    // example if we introduce more instructions with weird payloads like
    // IRModuleInst or IRConstants.
    // If we want to support back compat we'll need to change this to a list of
    // accepted values, and branch on that later down.
    // Only this value is accepted, and mismatches are rejected before deserialization.
    // Version 2 deliberately invalidates version 1 so modules written before
    // format-version validation was added are rebuilt.
    const static UInt64 kSupportedSerializationVersion = 2;
    FIDDLE() UInt64 serializationVersion = kSupportedSerializationVersion;
    // Include the specific compiler version in serialized output, in case we
    // ever need to do any version specific workarounds.
    FIDDLE() String fullVersion = SLANG_TAG_VERSION;
    FIDDLE() RefPtr<IRModule> module;
};

//
// All the information necessary to allocate an ordinary instruction, if it's a
// string constant we need to get the length of the string from another list
// later on.
//
FIDDLE()
struct InstAllocInfo
{
    FIDDLE(...)
    FIDDLE() IROp op;
    FIDDLE() uint32_t operandCount;
};

FIDDLE()
struct FlatInstTable
{
    FIDDLE(...)

    // Each IR instruction has:
    //
    // * An opcode
    // * A result type
    // * Zero or more operands
    // * Zero or more children
    //
    // Most instructions are entirely defined by those properties.
    //
    // The instructions that represent simple constants (integers, strings, etc.) are
    // unique in that they have "payload" data that holds their value, instead of having
    // any operands.
    //
    // The deserialization logic doesn't interact with any
    // systems for deduplication or simplification of instructions.

    // All these lists are a flattened representation of these properties of
    // instructions as traversed in preorder.

    // These are the same length, the number of instructions in the module
    // The instAllocInfo list is all that's necessary to allocate an instruction
    FIDDLE() List<InstAllocInfo> instAllocInfo;
    FIDDLE() List<Int64> childCounts;
    FIDDLE() List<SourceLoc> sourceLocs;

    // The length of operandIndices is the number of instructions in the module
    // (for typeUse) + the number of operands in the module
    //
    // a nullptr operand is encoded as -1
    FIDDLE() List<Int64> operandIndices;

    // The length is equal to the number of strings and blobs in the module
    FIDDLE() List<Int64> stringLengths;

    // The length is the sum of all stringLengths, the contents is the
    // concatenation of all their data
    FIDDLE() List<uint8_t> stringChars;

    // The length is number of integer/floating constants in the module, and
    // the contents are the bits of those constants
    FIDDLE() List<UInt64> literals;
};

// For debugging
[[maybe_unused]] static void dumpFlatInstTableStats(
    const FlatInstTable& table,
    const char* label = nullptr)
{
    if (label)
    {
        fprintf(stderr, "=== FlatInstTable Stats: %s ===\n", label);
    }
    else
    {
        fprintf(stderr, "=== FlatInstTable Stats ===\n");
    }

    // Basic instruction counts
    auto instCount = table.instAllocInfo.getCount();
    fprintf(stderr, "Instruction count: %zu\n", (size_t)instCount);

    // Verify consistency
    if (table.childCounts.getCount() != instCount)
    {
        fprintf(
            stderr,
            "WARNING: childCounts size (%zu) != instruction count (%zu)\n",
            (size_t)table.childCounts.getCount(),
            (size_t)instCount);
    }
    if (table.sourceLocs.getCount() != instCount)
    {
        fprintf(
            stderr,
            "WARNING: sourceLocs size (%zu) != instruction count (%zu)\n",
            (size_t)table.sourceLocs.getCount(),
            (size_t)instCount);
    }

    // Count string/blob instructions
    Int64 stringBlobInstCount = 0;
    for (const auto& allocInfo : table.instAllocInfo)
    {
        const IROp op = allocInfo.op;
        if (op == kIROp_StringLit || op == kIROp_BlobLit)
        {
            stringBlobInstCount++;
        }
    }

    fprintf(stderr, "String/blob instruction count: %zu\n", (size_t)stringBlobInstCount);
    fprintf(stderr, "stringLengths array size: %zu\n", (size_t)table.stringLengths.getCount());

    // Verify string/blob consistency
    if (stringBlobInstCount != table.stringLengths.getCount())
    {
        fprintf(
            stderr,
            "ERROR: String/blob instruction count (%zu) != stringLengths size (%zu)\n",
            (size_t)stringBlobInstCount,
            (size_t)table.stringLengths.getCount());
    }

    // Verify string data consistency
    Int64 expectedStringDataSize = 0;
    for (auto len : table.stringLengths)
    {
        expectedStringDataSize += len;
    }

    fprintf(stderr, "Expected string data size: %zu bytes\n", (size_t)expectedStringDataSize);
    fprintf(stderr, "Actual stringChars size: %zu bytes\n", (size_t)table.stringChars.getCount());

    if (expectedStringDataSize != table.stringChars.getCount())
    {
        fprintf(
            stderr,
            "ERROR: Expected string data size (%zu) != actual stringChars size (%zu)\n",
            (size_t)expectedStringDataSize,
            (size_t)table.stringChars.getCount());
    }

    // Operand statistics
    auto operandCount = table.operandIndices.getCount() - instCount;
    fprintf(stderr, "Total operands: %zu\n", (size_t)operandCount);
    if (instCount > 0)
    {
        fprintf(
            stderr,
            "Average operands per instruction: %.2f\n",
            (double)operandCount / instCount);
    }

    // Count null operands
    Int64 nullOperandCount = 0;
    for (auto idx : table.operandIndices)
    {
        if (idx == -1)
            nullOperandCount++;
    }
    fprintf(
        stderr,
        "Null operands: %zu (%.1f%%)\n",
        (size_t)nullOperandCount,
        table.operandIndices.getCount() > 0
            ? 100.0 * nullOperandCount / table.operandIndices.getCount()
            : 0.0);

    // String/blob statistics
    if (table.stringLengths.getCount() > 0)
    {
        Int64 maxLength = 0;
        for (auto len : table.stringLengths)
        {
            if (len > maxLength)
                maxLength = len;
        }
        fprintf(
            stderr,
            "Average string length: %.1f bytes\n",
            (double)expectedStringDataSize / table.stringLengths.getCount());
        fprintf(stderr, "Max string length: %zu bytes\n", (size_t)maxLength);
    }

    // Literal constants
    fprintf(stderr, "Literal constants: %zu\n", (size_t)table.literals.getCount());

    // Memory usage estimation
    size_t totalMemory = 0;
    totalMemory += table.instAllocInfo.getCount() * sizeof(InstAllocInfo);
    totalMemory += table.childCounts.getCount() * sizeof(Int64);
    totalMemory += table.sourceLocs.getCount() * sizeof(SourceLoc);
    totalMemory += table.operandIndices.getCount() * sizeof(Int64);
    totalMemory += table.stringLengths.getCount() * sizeof(Int64);
    totalMemory += table.stringChars.getCount() * sizeof(uint8_t);
    totalMemory += table.literals.getCount() * sizeof(UInt64);

    fprintf(
        stderr,
        "Estimated memory usage: %zu bytes (%.2f MB)\n",
        totalMemory,
        totalMemory / (1024.0 * 1024.0));

    fprintf(stderr, "===========================\n");
}


//
// We need some small amount of additional context to serialize IR Modules, keep track of that here
//
struct BuiltinInstTable;
struct IRSerialReadContext;
struct IRSerialWriteContext;

// Specialize to the reader/writer for the specific backend we're targeting
// instead of ISerializerImpl to avoid some virtual function calls
using IRWriteSerializer = Serializer<Fossil::SerialWriter, IRSerialWriteContext>;
using IRReadSerializer = Serializer<Fossil::SerialReader, IRSerialReadContext>;

struct IRSerialWriteContext : SourceLocSerialContext
{
    IRSerialWriteContext(SerialSourceLocWriter* sourceLocWriter)
        : _sourceLocWriter(sourceLocWriter)
    {
    }

    virtual void handleIRModule(IRWriteSerializer const& serializer, IRModule*& value);
    virtual void handleName(IRWriteSerializer const& serializer, Name*& value);
    virtual SerialSourceLocWriter* getSourceLocWriter() override { return _sourceLocWriter; }

    SerialSourceLocWriter* _sourceLocWriter;
};

struct IRSerialReadContext : SourceLocSerialContext, RefObject
{
    IRSerialReadContext(Session* session, SerialSourceLocReader* sourceLocReader)
        : _session(session), _sourceLocReader(sourceLocReader)
    {
    }
    virtual void handleIRModule(IRReadSerializer const& serializer, IRModule*& value);
    virtual void handleName(IRReadSerializer const& serializer, Name*& value);
    virtual SerialSourceLocReader* getSourceLocReader() override { return _sourceLocReader; }

    // Incremental reads deserialize all globals with a given name together,
    // in the same order as IRModule::buildMangledNameToGlobalInstMap. Register
    // them only after decoding the name literals, which can be forward refs.
    static void registerGlobal(IRModule* module, IRInst* inst)
    {
        auto linkage = inst->findDecoration<IRLinkageDecoration>();
        SLANG_ASSERT(linkage);
        module->m_mapMangledNameToGlobalInst[linkage->getMangledName()].add(inst);
    }

    // Used to allocate an IRModule
    Session* _session;

    //
    SerialSourceLocReader* _sourceLocReader;

    // The module in which we will allocate our instructions
    RefPtr<IRModule> _module;

    //
    bool _foundUnrecognizedInstructions = false;
    BuiltinInstTable* _builtinTable = nullptr;
};

SLANG_DECLARE_FOSSILIZED_AS(Name, String);

/// Fossilized representation of a `IRModule`
struct Fossilized_IRModule;

SLANG_DECLARE_FOSSILIZED_TYPE(IRModule, Fossilized_IRModule);

// IROps are serialized as integers, and given a stable name
SLANG_DECLARE_FOSSILIZED_AS(IROp, FossilUInt);

template<typename S>
void serialize(S const& serializer, IROp& value)
{
    auto stableName = isWriting(serializer) ? getOpcodeStableName(value) : kInvalidStableName;
    serializeEnum(serializer, stableName);
    // if we're reading
    if constexpr (std::is_same_v<S, IRReadSerializer>)
    {
        value = getStableNameOpcode(stableName);
        // It's possible we're reading a module serialized by a future version of
        // Slang with as-yet unknown instructions.
        // if this is the case, return IRUnrecognized and we can handle it later
        if (value == kIROp_Invalid)
        {
            value = kIROp_Unrecognized;
            serializer.getContext()->_foundUnrecognizedInstructions = true;
        }
    }
}

//
// Serialize Names via the name pool on the session, this is used just for the
// IRModule name member.
//
template<typename S>
void serializeObject(S const& serializer, Name*& value, Name*)
{
    serializer.getContext()->handleName(serializer, value);
}

void IRSerialWriteContext::handleName(IRWriteSerializer const& serializer, Name*& value)
{
    serialize(serializer, value->text);
}

void IRSerialReadContext::handleName(IRReadSerializer const& serializer, Name*& value)
{
    String text;
    serialize(serializer, text);
    value = _session->getNamePool()->getName(text);
}

//
// This splice handles any aggregate types, a similar splice is well documented
// in slang-serialize-ast.cpp
//
#if 0 // FIDDLE TEMPLATE:
% irStructTypes = {
%   Slang.IRModuleInfo,
%   Slang.FlatInstTable,
%   Slang.InstAllocInfo,
% }
%
% for _,T in ipairs(irStructTypes) do

/// Fossilized representation of a `$T`
struct Fossilized_$T;

SLANG_DECLARE_FOSSILIZED_TYPE($T, Fossilized_$T);

/// Serialize a `$T`
template<typename S>
void serialize(S const& serializer, $T& value);
%end
%for _,T in ipairs(irStructTypes) do
/// Fossilized representation of a value of type `$T`
struct Fossilized_$T
%   if T.directSuperClass then
    : public Fossilized<$(T.directSuperClass)>
%   else
    : public FossilizedRecordVal
%   end
{
%   for i,f in ipairs(T.directFields) do
    Fossilized<decltype($T::$f)> $f;
    const static Index $(f)_fieldIndex = $(i-1);
%   end
};

namespace Fossil{
template<>
struct ValRef<Fossilized_$T> : ValRefBase<Fossilized_$T>
{
public:
    using ValRefBase<Fossilized_$T>::ValRefBase;

%   for i,f in ipairs(T.directFields) do
    AnyValRef get$(tostring(f):gsub("^%l", string.upper))() const
    {
        return as<FossilizedRecordVal>(getAddress(*this))->getField($(i-1));
    }
%   end
};
}
%end

% for _,T in ipairs(irStructTypes) do
/// Serialize a `value` of type `$T`
template<typename S>
void serialize(S const& serializer, $T& value)
{
    SLANG_UNUSED(value);
    SLANG_SCOPED_SERIALIZER_STRUCT(serializer);
%   if T.directSuperClass then
    serialize(serializer, static_cast<$(T.directSuperClass)&>(value));
%   end
%   for _,f in ipairs(T.directFields) do
    serialize(serializer, value.$f);
%   end
}
% end
#else // FIDDLE OUTPUT:
#define FIDDLE_GENERATED_OUTPUT_ID 0
#include "serialization/slang-serialize-ir.cpp.fiddle"
#endif // FIDDLE END

struct Fossilized_IRModule : public FossilizedRecordVal
{
    Fossilized<String> m_name;
    Fossilized<decltype(IRModule::m_version)> m_version;
    Fossilized<FlatInstTable> m_moduleInst;
};

////
//
// After that preamble, this is the interesting stuff now
//
////

//
// Handlers for IRModule, there is a little extra setup to do once top level
// entries are deserialized to set up m_mapMangledNameToGlobalInst, this is
// done at the end of readSerializedModuleIR
//
template<typename S>
void serializeObject(S const& serializer, IRModule*& value, IRModule*)
{
    serializer.getContext()->handleIRModule(serializer, value);
}

static void serializeAsFlatModule(const IRWriteSerializer& serializer, IRModuleInst* moduleInst)
{
    FlatInstTable flat;
    Dictionary<IRInst*, Int64> instMap;
    instMap.add(nullptr, -1);
    List<IRInst*> insts;

    traverseInstsInSerializationOrder(
        moduleInst,
        [&](IRInst* inst)
        {
            const auto thisInstIndex = flat.instAllocInfo.getCount();
            instMap.add(inst, thisInstIndex);
            insts.add(inst);
            flat.instAllocInfo.add(InstAllocInfo{
                .op = inst->m_op,
                .operandCount = inst->operandCount,
            });
            flat.childCounts.add(0);
            flat.sourceLocs.add(inst->sourceLoc);
            inst->scratchData = thisInstIndex; // Store index for child counting

            // Update parent's child count
            if (inst->parent)
            {
                flat.childCounts[inst->parent->scratchData]++;
            }
        });

    for (const auto inst : insts)
    {
        flat.operandIndices.add(instMap.getValue(inst->typeUse.get()));
        for (UInt i = 0; i < inst->getOperandCount(); ++i)
        {
            const auto& operand = inst->getOperand(i);
            flat.operandIndices.add(instMap.getValue(operand));
        }

        if (const auto& c = as<IRConstant>(inst))
        {
            switch (inst->m_op)
            {
            case kIROp_BoolLit:
            case kIROp_IntLit:
                flat.literals.add(bitCast<UInt64>(c->value.intVal));
                break;
            case kIROp_FloatLit:
                flat.literals.add(bitCast<UInt64>(c->value.floatVal));
                break;
            case kIROp_PtrLit:
                // to avoid complaints on 32 bit wasm
                flat.literals.add(UInt64(bitCast<uintptr_t>(c->value.ptrVal)));
                break;
            case kIROp_StringLit:
            case kIROp_BlobLit:
                const auto slice = c->getStringSlice();
                const auto len = slice.getLength();
                flat.stringLengths.add(len);
                flat.stringChars.addRange(reinterpret_cast<const uint8_t*>(slice.begin()), len);
                break;
            }
        }
    }
    // dumpFlatInstTableStats(flat, "serializing");
    serialize(serializer, flat);
}

// The flat tables use parallel preorder streams. A cursor can start either at
// the module root or at a builtin global recorded by the index below.
struct FlatIRCursor
{
    Index instIndex = 0;
    Index operandIndex = 0;
    Index litIndex = 0;
    Index stringLengthIndex = 0;
    Index stringDataIndex = 0;
};

// Decode borrowed flat tables into module-owned instructions. Allocate the entire
// selected dependency closure before wiring operands so forward references are valid.
template<typename Table>
struct FlatIRDecoder : FlatIRCursor
{
    FlatIRDecoder(const Table& table, IRModule* output)
        : flat(table), module(output)
    {
        const Index count = flat.instAllocInfo.getCount();
        SLANG_RELEASE_ASSERT(count > 0 && flat.childCounts.getCount() == count);
        SLANG_RELEASE_ASSERT(flat.sourceLocs.getCount() == count);
        storage.setCount(count + 1);
        insts = storage.getBuffer() + 1;
        insts[-1] = nullptr;
    }

    const Table& flat;
    IRModule* module;
    List<IRInst*> storage;
    IRInst** insts;

    // Allocate before wiring operands, since branch targets and mutually
    // recursive definitions may be forward references.
    void allocateRange(FlatIRCursor start, Index end)
    {
        for (Index i = start.instIndex; i < end; ++i)
        {
            const auto& a = flat.instAllocInfo[i];
            // Every instruction needs an index for its type and each operand.
            // Check the file-provided tail size before allocating the IRUses,
            // including on 32-bit hosts where the byte count could overflow.
            SLANG_RELEASE_ASSERT(
                uint64_t(a.operandCount) <
                uint64_t(flat.operandIndices.getCount() - start.operandIndex));
            start.operandIndex += Index(a.operandCount) + 1;
            const IROp op = a.op;
            size_t minSizeInBytes = 0;
            switch (op)
            {
            [[unlikely]] case kIROp_ModuleInst:
                minSizeInBytes = offsetof(IRModuleInst, module) +
                                 sizeof(IRModuleInst::module); // NOLINT(bugprone-sizeof-expression)
                break;
            case kIROp_BoolLit:
            case kIROp_IntLit:
            case kIROp_FloatLit:
            case kIROp_PtrLit:
            case kIROp_VoidLit:
                minSizeInBytes = offsetof(IRConstant, value) + sizeof(IRConstant::value);
                break;
            // About 5% of instructions in the core module are strings!
            case kIROp_StringLit:
            case kIROp_BlobLit:
                {
                    SLANG_RELEASE_ASSERT(start.stringLengthIndex < flat.stringLengths.getCount());
                    const auto len = flat.stringLengths[start.stringLengthIndex++];
                    SLANG_RELEASE_ASSERT(len >= 0);
                    SLANG_RELEASE_ASSERT(uint64_t(len) <= uint64_t(UINT32_MAX));

                    const size_t headerSize =
                        offsetof(IRConstant, value) + offsetof(IRConstant::StringValue, chars);
                    SLANG_RELEASE_ASSERT(size_t(len) <= size_t(-1) - headerSize);

                    minSizeInBytes = headerSize + size_t(len);
                    break;
                }
            }

            insts[i] = module->_allocateInst(op, a.operandCount, minSizeInBytes);
        }
    }

    IRInst* readInstRef()
    {
        SLANG_RELEASE_ASSERT(operandIndex < flat.operandIndices.getCount());
        const auto index = flat.operandIndices[operandIndex++];
        SLANG_RELEASE_ASSERT(index >= -1 && index < flat.instAllocInfo.getCount());
        return insts[index];
    }

    IRInst* decodeInst(IRInst* parent, Int64 depth)
    {
        SLANG_RELEASE_ASSERT(depth < kMaxIRSerializationDepth);
        SLANG_RELEASE_ASSERT(instIndex < flat.instAllocInfo.getCount());
        const auto thisInstIndex = instIndex++;
        IRInst* inst = insts[thisInstIndex];
        // operands and sourcelocs
        inst->sourceLoc = flat.sourceLocs[thisInstIndex];
        inst->typeUse.init(inst, readInstRef());
        for (Int64 o = 0; o < inst->operandCount; ++o)
            inst->getOperands()[o].init(inst, readInstRef());

        // Handle special instructions
        switch (inst->m_op)
        {
        [[unlikely]] case kIROp_ModuleInst:
            cast<IRModuleInst>(inst)->module = module;
            break;
        case kIROp_BoolLit:
        case kIROp_IntLit:
            {
                SLANG_RELEASE_ASSERT(litIndex < flat.literals.getCount());
                const auto bits = flat.literals[litIndex++];
                cast<IRConstant>(inst)->value.intVal = bitCast<IRIntegerValue>(bits);
                break;
            }
        case kIROp_FloatLit:
            {
                SLANG_RELEASE_ASSERT(litIndex < flat.literals.getCount());
                const auto bits = flat.literals[litIndex++];
                cast<IRConstant>(inst)->value.floatVal = bitCast<double>(bits);
                break;
            }
        case kIROp_PtrLit:
            {
                SLANG_RELEASE_ASSERT(litIndex < flat.literals.getCount());
                const auto bits = flat.literals[litIndex++];
                // Keep the compiler happy on 32 bit builds
                cast<IRConstant>(inst)->value.ptrVal = (void*)(uintptr_t(bits));
                break;
            }
        case kIROp_StringLit:
        case kIROp_BlobLit:
            {
                const auto c = cast<IRConstant>(inst);
                SLANG_RELEASE_ASSERT(stringLengthIndex < flat.stringLengths.getCount());
                const auto len = flat.stringLengths[stringLengthIndex++];
                SLANG_RELEASE_ASSERT(len >= 0);
                SLANG_RELEASE_ASSERT(uint64_t(len) <= uint64_t(UINT32_MAX));

                const auto stringCharsCount = flat.stringChars.getCount();
                SLANG_RELEASE_ASSERT(stringDataIndex <= stringCharsCount);
                SLANG_RELEASE_ASSERT(len <= stringCharsCount - stringDataIndex);

                char* const dstChars = c->value.stringVal.chars;
                c->value.stringVal.numChars = uint32_t(len);
                if (len != 0)
                    memcpy(dstChars, flat.stringChars.begin() + stringDataIndex, size_t(len));
                stringDataIndex += len;
                break;
            }
        }

        // Read in children, and fix up pointers
        inst->parent = parent;
        IRInst* prev = nullptr;
        IRInst* first = nullptr;
        IRInst* last = nullptr;
        const auto childCount = flat.childCounts[thisInstIndex];
        SLANG_RELEASE_ASSERT(childCount >= 0);
        for (Int64 i = 0; i < childCount; ++i)
        {
            auto c = decodeInst(inst, depth + 1);
            if (i == 0)
                first = c;
            last = c;
            c->prev = prev;
            if (prev)
                prev->next = c;
            prev = c;
        }
        if (last)
            last->next = nullptr;
        inst->m_decorationsAndChildren.first = first;
        inst->m_decorationsAndChildren.last = last;

        return inst;
    }

    IRInst* decodeGlobal(FlatIRCursor start)
    {
        static_cast<FlatIRCursor&>(*this) = start;
        return decodeInst(nullptr, 1);
    }
};

static IRModuleInst* decodeFlatModule(
    const FlatInstTable& flat,
    IRModule* module,
    bool hasUnknownOps)
{
    FlatIRDecoder<FlatInstTable> decoder(flat, module);
    decoder.allocateRange({}, flat.instAllocInfo.getCount());
    auto root = decoder.decodeInst(nullptr, 0);
    SLANG_RELEASE_ASSERT(decoder.instIndex == flat.instAllocInfo.getCount());
    SLANG_RELEASE_ASSERT(decoder.operandIndex == flat.operandIndices.getCount());
    if (!hasUnknownOps)
    {
        SLANG_RELEASE_ASSERT(decoder.litIndex == flat.literals.getCount());
        SLANG_RELEASE_ASSERT(decoder.stringLengthIndex == flat.stringLengths.getCount());
        SLANG_RELEASE_ASSERT(decoder.stringDataIndex == flat.stringChars.getCount());
    }
    SLANG_RELEASE_ASSERT(as<IRModuleInst>(root));
    return cast<IRModuleInst>(root);
}

void IRSerialWriteContext::handleIRModule(IRWriteSerializer const& serializer, IRModule*& value)
{
    SLANG_SCOPED_SERIALIZER_STRUCT(serializer);
    serialize(serializer, value->m_name);
    serialize(serializer, value->m_version);
    serializeAsFlatModule(serializer, value->m_moduleInst);
}

// The three large scalar streams in a builtin archive have the same layout
// in memory and on disk. Keep the module file alive when borrowing them.
// Other fields need decoding (in particular, source locations are remapped).
struct BuiltinInstTable
{
    ComPtr<ISlangBlob> backingBlob;
    List<InstAllocInfo> instAllocInfo;
    ConstArrayView<Int64> childCounts;
    List<SourceLoc> sourceLocs;
    ConstArrayView<Int64> operandIndices;
    List<Int64> stringLengths;
    ConstArrayView<uint8_t> stringChars;
    List<UInt64> literals;

    List<Int64> ownedChildCounts;
    List<Int64> ownedOperandIndices;
    List<uint8_t> ownedStringChars;

    template<typename T>
    void readArray(const IRReadSerializer& serializer, ConstArrayView<T>& view, List<T>& owned)
    {
        SLANG_SCOPED_SERIALIZER_ARRAY(serializer);
        if (backingBlob && serializer->tryBorrowScalarArray(view))
            return;

        owned.reserve(serializer->getArraySizeHint(sizeof(T)));
        while (hasElements(serializer))
        {
            T element;
            serialize(serializer, element);
            owned.add(element);
        }
        view = owned.getArrayView();
    }

    void read(const IRReadSerializer& serializer)
    {
        SLANG_SCOPED_SERIALIZER_STRUCT(serializer);
        // Follow the same field order as the generated FlatInstTable serializer.
#if 0 // FIDDLE TEMPLATE:
% for _,f in ipairs(Slang.FlatInstTable.directFields) do
%   local name = tostring(f)
%   if name == "childCounts" or name == "operandIndices" or name == "stringChars" then
        readArray(serializer, $f, owned$(name:gsub("^%l", string.upper)));
%   else
        serialize(serializer, $f);
%   end
% end
#else // FIDDLE OUTPUT:
#define FIDDLE_GENERATED_OUTPUT_ID 1
#include "serialization/slang-serialize-ir.cpp.fiddle"
#endif // FIDDLE END
    }
};

void IRSerialReadContext::handleIRModule(IRReadSerializer const& serializer, IRModule*& value)
{
    SLANG_SCOPED_SERIALIZER_STRUCT(serializer);
    SLANG_ASSERT(!_module);
    if (_builtinTable)
        _module = IRModule::create(_session);
    else
        _module = new IRModule{_session};
    value = _module;
    serialize(serializer, value->m_name);
    serialize(serializer, value->m_version);
    if (_builtinTable)
    {
        _builtinTable->read(serializer);
        return;
    }
    FlatInstTable table;
    serialize(serializer, table);
    value->m_moduleInst = decodeFlatModule(table, value, _foundUnrecognizedInstructions);
}

//
// {write,read}SerializedModuleIR()
//

void writeSerializedModuleIR(
    RIFF::BuildCursor& cursor,
    IRModule* irModule,
    SerialSourceLocWriter* sourceLocWriter)
{
    SLANG_PROFILE;

    // The flow here is very similar to writeSerializedModuleAST which is very
    // well documented.

    IRModuleInfo moduleInfo;
    moduleInfo.fullVersion = SLANG_TAG_VERSION;
    moduleInfo.module = irModule;

    BlobBuilder blobBuilder;
    {
        // Note: `context` must be declared before `writer` so that it outlives
        // it; ~SerialWriter flushes deferred writes that call back into the
        // context.
        IRSerialWriteContext context{sourceLocWriter};
        Fossil::SerialWriter writer(blobBuilder);
        IRWriteSerializer serializer(&writer, &context);
        serialize(serializer, moduleInfo);
    }

    ComPtr<ISlangBlob> blob;
    blobBuilder.writeToBlob(blob.writeRef());

    void const* data = blob->getBufferPointer();
    size_t size = blob->getBufferSize();
    cursor.addDataChunk(PropertyKeys<IRModule>::IRModule, data, size);
}

Result readSerializedModuleInfo(
    RIFF::Chunk const* chunk,
    String* compilerVersion,
    UInt64& moduleVersion,
    String* name,
    UInt64* serializationVersion)
{
    auto dataChunk = as<RIFF::DataChunk>(chunk);
    if (!dataChunk)
    {
        SLANG_UNEXPECTED("invalid format for serialized module IR");
    }

    Fossil::AnyValPtr rootValPtr =
        Fossil::getRootValue(dataChunk->getPayload(), dataChunk->getPayloadSize());
    if (!rootValPtr)
    {
        SLANG_UNEXPECTED("invalid format for serialized module IR");
    }

    Fossilized<IRModuleInfo>* fossilizedModuleInfo = cast<Fossilized<IRModuleInfo>>(rootValPtr);
    if (serializationVersion)
        *serializationVersion = fossilizedModuleInfo->serializationVersion;
    if (fossilizedModuleInfo->serializationVersion != IRModuleInfo::kSupportedSerializationVersion)
        return SLANG_E_NOT_AVAILABLE;

    Fossilized<IRModule>* fossilizedModule = fossilizedModuleInfo->module;
    if (!fossilizedModule)
        return SLANG_FAIL;

    moduleVersion = fossilizedModule->m_version;
    if (compilerVersion)
        *compilerVersion = fossilizedModuleInfo->fullVersion.get();
    if (name)
        *name = fossilizedModule->m_name.get();
    return SLANG_OK;
}

// A helper to make profiling the actual deserialization work
// easier.
[[nodiscard]] static Result readSerializedModuleIR_(
    RIFF::Chunk const* chunk,
    Session* session,
    SerialSourceLocReader* sourceLocReader,
    RefPtr<IRModule>& outIRModule,
    BuiltinInstTable* builtinTable = nullptr)
{
    auto dataChunk = as<RIFF::DataChunk>(chunk);
    if (!dataChunk)
    {
        SLANG_UNEXPECTED("invalid format for serialized module IR");
    }

    if (builtinTable && builtinTable->backingBlob)
    {
        auto blob = builtinTable->backingBlob.get();
        auto offset = uintptr_t(dataChunk->getPayload()) - uintptr_t(blob->getBufferPointer());
        if (offset > blob->getBufferSize() ||
            dataChunk->getPayloadSize() > blob->getBufferSize() - offset)
            return SLANG_FAIL;
    }

    Fossil::AnyValPtr rootValPtr =
        Fossil::getRootValue(dataChunk->getPayload(), dataChunk->getPayloadSize());
    if (!rootValPtr)
    {
        SLANG_UNEXPECTED("invalid format for serialized module IR");
    }

    Fossilized<IRModuleInfo>* fossilizedModuleInfo = cast<Fossilized<IRModuleInfo>>(rootValPtr);

    // Only one version supported so far, if we had multiple versions to
    // support this is where we might branch
    if (fossilizedModuleInfo->serializationVersion != IRModuleInfo::kSupportedSerializationVersion)
        return SLANG_FAIL;

    Fossilized<IRModule>* fossilizedModule = fossilizedModuleInfo->module;
    if (!fossilizedModule)
        return SLANG_FAIL;

    if (!IRModule::isModuleVersionSupported(fossilizedModule->m_version))
        return SLANG_FAIL;

    IRModuleInfo info;
    auto sharedDecodingContext = RefPtr(new IRSerialReadContext(session, sourceLocReader));
    sharedDecodingContext->_builtinTable = builtinTable;
    {
        // `operandIndices` holds one index for each instruction's result type
        // and one for each operand. We pass the chunk bounds so the reader can
        // reserve space for the whole list up front and avoid copying it as it grows.
        Fossil::ReadContext readContext(dataChunk->getPayload(), dataChunk->getPayloadSize());
        Fossil::SerialReader reader(
            readContext,
            rootValPtr,
            Fossil::SerialReader::InitialStateType::Root);

        IRReadSerializer serializer(&reader, sharedDecodingContext);
        serialize(serializer, info);
    }
    if (!info.module)
        return SLANG_FAIL;
    outIRModule = info.module;
    if (sharedDecodingContext->_foundUnrecognizedInstructions)
        return SLANG_FAIL;
    return SLANG_OK;
}

Result readSerializedModuleIR(
    RIFF::Chunk const* chunk,
    Session* session,
    SerialSourceLocReader* sourceLocReader,
    RefPtr<IRModule>& outIRModule)
{
    SLANG_PROFILE;

    SLANG_RETURN_ON_FAIL(readSerializedModuleIR_(chunk, session, sourceLocReader, outIRModule));

    //
    // Module is finally valid (or at least as much as it was going it) and
    // ready to be used
    //
    outIRModule->buildMangledNameToGlobalInstMap();

    return SLANG_OK;
}

// All offsets refer to the archive's flat table. No cursor into the
// source-location deserializer survives construction of the index.
struct BuiltinIRIndex
{
    BuiltinInstTable flat;

    // One half-open range per module child, plus an end cursor. A reference to
    // any nested instruction requires the entire enclosing global.
    List<FlatIRCursor> starts;
    List<Index> owner;
    List<Index> linkageNames;
    Dictionary<UnownedStringSlice, List<Index>> symbols;
    Dictionary<Index, List<Index>> annotations;
    List<Index> roots;

    // A module's linking info identifies one stable version of its globals. Keep
    // the identity alive (not the input IRModule) so an invalidation or address
    // reuse cannot hit a stale entry. Values are ordinals in this archive only.
    std::mutex inputMutex;
    Dictionary<RefPtr<ModuleLinkingInfo>, List<Index>> inputSymbols;
    size_t nextSweep = 0;

    void collectInputSymbols(IRModule* input, List<Index>& requested)
    {
        RefPtr<ModuleLinkingInfo> info = input->_getOrCreateLinkingInfo();
        {
            std::lock_guard<std::mutex> lock(inputMutex);
            if (auto cached = inputSymbols.tryGetValue(info))
            {
                requested.addRange(*cached);
                return;
            }
        }

        // Use the names collected by the existing linker scan. A concurrent
        // miss on the same immutable input finds the same ordinals.
        List<Index> ordinals;
        for (auto name : info->getLinkageNames())
            if (auto matches = symbols.tryGetValue(name))
                ordinals.add((*matches)[0]);
        requested.addRange(ordinals);

        std::lock_guard<std::mutex> lock(inputMutex);
        if (inputSymbols.getCount() >= nextSweep)
        {
            // Drop retired inputs, including transient layout modules. Amortize
            // the sweep across insertions as the set of live modules grows.
            inputSymbols.removeIf([](const auto& entry)
                                  { return entry.first->isUniquelyReferenced(); });
            nextSweep = 2 * inputSymbols.getCount() + 1;
        }
        inputSymbols.addIfNotExists(_Move(info), _Move(ordinals));
    }

    // Each global advances at most twice. The second transition only discovers
    // reverse annotation edges that a previous, non-autodiff link could skip.
    enum class State : uint8_t
    {
        Unloaded,
        Loaded,
        WithAnnotations,
    };
    List<State> states;
    std::set<Index> order;
    using Decoder = FlatIRDecoder<BuiltinInstTable>;
    std::unique_ptr<Decoder> decoder;

    IRInst* getGlobal(Index g) const { return decoder->insts[starts[g].instIndex]; }

    // Always called with exclusive access. Discover the entire closure before
    // allocating, then wire operands only after all forward targets exist.
    void extend(IRModule* module, ArrayView<Index> requested, State target, bool all = false)
    {
        List<Index> work;
        List<Index> pending;
        auto include = [&](Index g)
        {
            if (states[g] >= target)
                return;
            if (states[g] == State::Unloaded)
                pending.add(g);
            states[g] = target;
            work.add(g);
        };

        if (all)
        {
            for (Index g = 0; g < states.getCount(); ++g)
                include(g);
        }
        else
        {
            for (auto g : requested)
                include(g);
            for (Index i = 0; i < work.getCount(); ++i)
            {
                auto g = work[i];
                for (Index j = starts[g].operandIndex; j < starts[g + 1].operandIndex; ++j)
                {
                    auto ref = flat.operandIndices[j];
                    if (ref > 0)
                        include(owner[ref]);
                }
                if (linkageNames[g] >= 0)
                    for (auto sibling : *symbols.tryGetValue(getName(linkageNames[g])))
                        include(sibling);
                if (target == State::WithAnnotations)
                    if (auto reverse = annotations.tryGetValue(g))
                        for (auto annotation : *reverse)
                            include(annotation);
            }
        }

        if (!pending.getCount())
            return;
        if (!decoder)
        {
            decoder = std::make_unique<Decoder>(flat, module);
            decoder->insts[0] = module->getModuleInst();
        }

        module->_invalidateLinkingInfo();
        pending.sort();
        for (auto g : pending)
            decoder->allocateRange(starts[g], starts[g + 1].instIndex);

        // Maintain serialization order regardless of request order. Existing
        // instructions stay at their original addresses, including their uses.
        for (auto g : pending)
        {
            auto inst = decoder->decodeGlobal(starts[g]);
            auto next = order.insert(g).first;
            if (++next == order.end())
                inst->insertAtEnd(module->getModuleInst());
            else
                inst->insertBefore(getGlobal(*next));
        }

        for (auto g : pending)
            if (linkageNames[g] >= 0)
                IRSerialReadContext::registerGlobal(module, getGlobal(g));
    }

    UnownedStringSlice getName(Index literal) const
    {
        auto& start = starts[owner[literal]];
        SLANG_RELEASE_ASSERT(start.instIndex == literal);
        SLANG_RELEASE_ASSERT(flat.instAllocInfo[literal].op == kIROp_StringLit);
        return UnownedStringSlice(
            (const char*)flat.stringChars.begin() + start.stringDataIndex,
            Index(flat.stringLengths[start.stringLengthIndex]));
    }

    // Start at the next instruction in all flat tables. Record its subtree's
    // owning global and linkage information, advancing the cursor past the subtree.
    void indexInst(FlatIRCursor& cursor, Index global, Index depth)
    {
        SLANG_RELEASE_ASSERT(depth < kMaxIRSerializationDepth);
        Index i = cursor.instIndex++;
        SLANG_RELEASE_ASSERT(i < owner.getCount());
        owner[i] = global;
        auto& info = flat.instAllocInfo[i];
        SLANG_RELEASE_ASSERT(
            uint64_t(info.operandCount) <
            uint64_t(flat.operandIndices.getCount() - cursor.operandIndex));
        Index firstOperand = cursor.operandIndex + 1;
        cursor.operandIndex = firstOperand + info.operandCount;

        switch (info.op)
        {
        case kIROp_BoolLit:
        case kIROp_IntLit:
        case kIROp_FloatLit:
        case kIROp_PtrLit:
            ++cursor.litIndex;
            break;
        case kIROp_StringLit:
        case kIROp_BlobLit:
            {
                SLANG_RELEASE_ASSERT(cursor.stringLengthIndex < flat.stringLengths.getCount());
                auto length = flat.stringLengths[cursor.stringLengthIndex++];
                SLANG_RELEASE_ASSERT(length >= 0 && uint64_t(length) <= UINT32_MAX);
                SLANG_RELEASE_ASSERT(
                    length <= flat.stringChars.getCount() - cursor.stringDataIndex);
                cursor.stringDataIndex += Index(length);
                break;
            }
        default:
            break;
        }

        // Match buildMangledNameToGlobalInstMap and the module-wide roots
        // visited by the linker. Nested definitions aren't global symbols.
        if (depth == 2)
        {
            if (IRLinkageDecoration::isaImpl(info.op) && linkageNames[global] < 0)
            {
                SLANG_RELEASE_ASSERT(
                    info.operandCount > 0 && flat.operandIndices[firstOperand] > 0);
                linkageNames[global] = Index(flat.operandIndices[firstOperand]);
            }
            if (info.op == kIROp_HLSLExportDecoration ||
                info.op == kIROp_DownstreamModuleExportDecoration ||
                info.op == kIROp_KnownBuiltinDecoration)
                roots.add(global);
        }
        else if (depth == 1 && info.op == kIROp_GlobalParam)
            roots.add(global);

        auto count = flat.childCounts[i];
        SLANG_RELEASE_ASSERT(count >= 0);
        for (Int64 child = 0; child < count; ++child)
            indexInst(cursor, global, depth + 1);
    }

    // Run once on populated flat tables. Skip the module root, walk each global
    // in order, then resolve names and reverse annotations using the recorded boundaries.
    void buildIndex(IRModule* module)
    {
        Index count = flat.instAllocInfo.getCount();
        SLANG_RELEASE_ASSERT(count > 0 && flat.childCounts.getCount() == count);
        SLANG_RELEASE_ASSERT(flat.sourceLocs.getCount() == count);
        SLANG_RELEASE_ASSERT(flat.instAllocInfo[0].op == kIROp_ModuleInst);
        SLANG_RELEASE_ASSERT(!flat.instAllocInfo[0].operandCount && flat.operandIndices.getCount());
        SLANG_RELEASE_ASSERT(flat.operandIndices[0] == -1);
        for (auto operand : flat.operandIndices)
            SLANG_RELEASE_ASSERT(operand >= -1 && operand < count);

        auto globals = flat.childCounts[0];
        SLANG_RELEASE_ASSERT(globals >= 0 && globals < count);
        auto root = module->getModuleInst();
        root->sourceLoc = flat.sourceLocs[0];
        root->typeUse.init(root, nullptr);
        states = List<State>::makeRepeated(State::Unloaded, Index(globals));
        owner.setCount(count);
        starts.reserve(Index(globals) + 1);
        linkageNames.reserve(Index(globals));
        FlatIRCursor cursor;
        cursor.instIndex = cursor.operandIndex = 1;
        for (Index g = 0; g < globals; ++g)
        {
            starts.add(cursor);
            linkageNames.add(-1);
            indexInst(cursor, g, 1);
        }
        starts.add(cursor);
        SLANG_RELEASE_ASSERT(cursor.instIndex == count);
        SLANG_RELEASE_ASSERT(cursor.operandIndex == flat.operandIndices.getCount());
        SLANG_RELEASE_ASSERT(cursor.litIndex == flat.literals.getCount());
        SLANG_RELEASE_ASSERT(cursor.stringLengthIndex == flat.stringLengths.getCount());
        SLANG_RELEASE_ASSERT(cursor.stringDataIndex == flat.stringChars.getCount());

        // Resolve forward references only after all global boundaries are known.
        for (Index g = 0; g < globals; ++g)
        {
            if (linkageNames[g] >= 0)
                symbols[getName(linkageNames[g])].add(g);
            auto& start = starts[g];
            auto& info = flat.instAllocInfo[start.instIndex];
            if (info.op == kIROp_Annotation)
            {
                SLANG_RELEASE_ASSERT(info.operandCount > 0);
                auto target = flat.operandIndices[start.operandIndex + 1];
                SLANG_RELEASE_ASSERT(target > 0);
                annotations[owner[target]].add(g);
            }
        }
    }
};

// Keep one module while its definitions accumulate. The index owns the serialized
// tables until the full module is published. Once complete, lookups use the module alone.
struct IndexedBuiltinIR : BuiltinIR
{
    using State = BuiltinIRIndex::State;
    RefPtr<IRModule> module;
    std::unique_ptr<BuiltinIRIndex> index = std::make_unique<BuiltinIRIndex>();
    std::atomic<bool> complete = false;

    bool isFullyLoaded() override { return complete.load(std::memory_order_acquire); }

    // The caller holds a read lock and owns the requested ordinals. Never keep
    // pointers into the index across an unlock: a full read can release it.
    void ensureLoaded(ReadLock& read, ArrayView<Index> requested, State target)
    {
        for (auto g : requested)
        {
            if (index->states[g] >= target)
                continue;

            // Upgrading in place would deadlock simultaneous misses. extend()
            // rechecks each ordinal under exclusive access. Loads are monotonic,
            // so the request stays satisfied while we reacquire the read lock.
            read.unlock();
            {
                std::unique_lock<std::shared_mutex> write(m_mutex);
                if (index)
                    index->extend(module, requested, target);
            }
            read.lock();
            break;
        }
    }

    ReadLock findSymbols(UnownedStringSlice name, List<IRInst*>& result) override
    {
        auto read = lockForRead();
        if (index)
        {
            auto matches = index->symbols.tryGetValue(name);
            if (!matches)
                return {};
            Index first = (*matches)[0];
            ensureLoaded(read, ArrayView<Index>(&first, 1), State::WithAnnotations);
        }
        result.addRange(module->findSymbolByMangledName(name));
        return read;
    }

    ReadLock loadForLink(ArrayView<IRModule*> inputs, bool includeAnnotations, IRModule*& outModule)
        override
    {
        auto read = lockForRead();
        if (index)
        {
            List<Index> requested;
            requested.addRange(index->roots);
            for (auto input : inputs)
                index->collectInputSymbols(input, requested);
            ensureLoaded(
                read,
                requested.getArrayView(),
                includeAnnotations ? State::WithAnnotations : State::Loaded);
        }
        outModule = module;
        return read;
    }

    IRModule* getFullModule() override
    {
        if (!isFullyLoaded())
        {
            std::unique_lock<std::shared_mutex> write(m_mutex);
            if (index)
            {
                index->extend(module, {}, State::WithAnnotations, true);
                index.reset();
                complete.store(true, std::memory_order_release);
            }
        }
        return module;
    }
};

Result readSerializedBuiltinIR(
    RIFF::Chunk const* chunk,
    Session* session,
    SerialSourceLocReader* sourceLocReader,
    Name* name,
    RefPtr<BuiltinIR>& outBuiltin,
    ISlangBlob* backingBlob)
{
    SLANG_PROFILE;
    RefPtr<IndexedBuiltinIR> archive = new IndexedBuiltinIR;
    archive->index->flat.backingBlob = backingBlob;
    SLANG_RETURN_ON_FAIL(readSerializedModuleIR_(
        chunk,
        session,
        sourceLocReader,
        archive->module,
        &archive->index->flat));
    archive->module->setName(name);
    archive->index->buildIndex(archive->module);
    outBuiltin = archive;
    return SLANG_OK;
}

} // namespace Slang
