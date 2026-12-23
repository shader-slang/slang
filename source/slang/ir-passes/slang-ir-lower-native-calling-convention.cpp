// slang-ir-lower-native-calling-convention.cpp
//
// Consider this example:
//
//     struct Pair { float a; int b; }
//     __extern_cpp float sum(Pair p);
//     export __extern_cpp Pair makePair(float2 v) { ... }
//
// Native code defines `sum` and calls `makePair`, and it passes a `Pair` and a `float2` as the C
// calling convention of the target says: on x86-64 Linux, both of them travel in registers.
// The back end that emits LLVM IR passes a struct as a pointer to memory and a vector as an
// LLVM vector, which is neither. This pass rewrites the two functions, so that the back end only
// has to emit the signatures that it finds. For x86-64 Linux, the module becomes:
//
//     // The symbol `makePair` is now a function that follows the C convention. A `float2` is
//     // a struct of two floats in C, which this target passes as one `double`.
//     func %makePair_native : Func(UInt64, Double, NativeCallingConvention(...))
//     {
//         param %v0 : Double
//         %buffer = var Array<UInt64, 1>            // holds the `float2` in the C layout
//         store(bitCast<Ptr<Double>>(%buffer), %v0)
//         %v = load(bitCast<Ptr<Vector<Float, 2>, CLayout>>(%buffer))
//         %r = call %makePair(%v)                   // the function that the module defined
//         ... store %r in a second buffer, and return the 8 bytes of the buffer ...
//     }
//
//     // The symbol `sum` has the type that the C convention gives it. Slang code uses a second
//     // function instead, which stores `p` in a buffer and passes the 8 bytes of the buffer.
//     func %sum : Func(Float, UInt64, NativeCallingConvention(...))
//     func %sum_slang : Func(Float, Pair)
//     {
//         param %p : Pair
//         ... store %p in a buffer, and return `call %sum(the 8 bytes of the buffer)` ...
//     }
//
// A module can also have only the address of a native function. A `[DllImport]` function has
// a body that loads the address of the function of the library at run time and calls the
// function through it, and the type of the address carries an `IRNativeFuncAttr`:
//
//     %f : Func(Float, Pair, NativeFunc) = load(%sumAddress)
//     %r = call %f(%p)
//
// The pass converts the arguments of each call through such a value where the call is, and
// gives the address the type that the C convention gives the function:
//
//     %f : Func(Float, UInt64, NativeCallingConvention(...)) = load(%sumAddress)
//     ... store %p in a buffer ...
//     %r = call %f(the 8 bytes of the buffer)
//
// A function of the virtual table of a COM interface is a C++ member function, and the type of
// its address carries an `IRNativeMemberFuncAttr`. Consider this example:
//
//     [COM("...")] interface IShape { Pair getPair(); }
//
// On most targets, a member function has the convention of a C function whose first parameter
// is `this`. The Microsoft convention differs for a result of an aggregate type: a member
// function returns it through memory whatever its size is, takes the address of that memory
// after `this`, and returns the address. For 64-bit Windows, the type of `getPair` in the
// virtual table becomes `Func(Ptr(Pair), Ptr(Void), Ptr(Pair))`, where a C function would
// return the 8 bytes of a `Pair` in a register. The pass converts each call through such an
// address as it does for an `IRNativeFuncAttr`, and gives a function that the module stores
// in a virtual table a function with the convention of a member function in its place.
//
// A load or a store through a pointer with the C layout converts between the layout that the
// target gives to memory and the layout of C. The two are the same on a target that generates
// host code, and they differ for a vector on a target that generates a kernel.

#include "slang-ir-lower-native-calling-convention.h"

#include "compiler-core/slang-artifact.h"
#include "compiler-core/slang-target-c-calling-convention.h"
#include "slang-ir-lower-buffer-element-type.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-layout.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"
#include "slang/slang-global-session.h"
#include "slang/slang-rich-diagnostics.h"
#include "slang/slang-target-program.h"
#include "slang/slang-target.h"

namespace Slang
{

bool isVisibleToNativeCode(IRInst* inst)
{
    for (auto decoration : inst->getDecorations())
    {
        switch (decoration->getOp())
        {
        case kIROp_ExternCDecoration:
        case kIROp_ExternCppDecoration:
        case kIROp_DownstreamModuleExportDecoration:
        case kIROp_HLSLExportDecoration:
        case kIROp_DllExportDecoration:
            return true;
        default:
            break;
        }
    }
    return false;
}

bool isNativeBoundaryFunc(IRInst* inst)
{
    return as<IRFunc>(inst) && isVisibleToNativeCode(inst) &&
           !inst->findDecoration<IREntryPointDecoration>();
}

namespace
{

/// A scalar inside an aggregate, at its offset in the C layout of the aggregate.
struct NativeLeaf
{
    IRIntegerValue offset = 0;
    IRIntegerValue size = 0;
    bool isFloat = false;
};

/// A value that holds the bytes of an aggregate from `offset` on, while the aggregate is in
/// registers.
struct NativePiece
{
    IRType* type = nullptr;
    IRIntegerValue offset = 0;
};

/// How one parameter or the result of a function crosses the native boundary.
struct NativeValuePlan
{
    enum class Kind
    {
        /// The value has the same type on both sides of the boundary.
        Unchanged,
        /// An aggregate that is passed by value, as the values of `pieces`.
        Registers,
        /// An aggregate that is passed by value, as the address of a copy in the C layout.
        Memory,
        /// An `out`, `inout` or `borrow in` parameter whose pointee has another layout in C:
        /// native code gets the address of a copy in the C layout.
        CopiedReference,
    };

    Kind kind = Kind::Unchanged;

    /// How the one native value of an `Unchanged` or `Memory` plan is passed.
    NativeParamPassing passing = NativeParamPassing::Direct;

    /// The type of the aggregate, for every kind but `Unchanged`.
    IRType* aggregateType = nullptr;

    ShortList<NativePiece, 2> pieces;

    /// The struct type whose two fields hold, in order, the two `pieces` of a `Registers`
    /// result: a function returns one value, so the two pieces travel as a struct. It is null
    /// for every other plan, which is a result of one piece, a result in memory or a parameter.
    IRStructType* resultPairType = nullptr;
};

/// How a function crosses the native boundary.
struct NativeSignaturePlan
{
    NativeValuePlan result;
    List<NativeValuePlan> params;

    /// Whether the address of a result in memory is the second parameter, after `this`, and is
    /// also what the function returns, which is how the Microsoft convention passes it to a C++
    /// member function. A C function takes the address as a `StructReturn` parameter ahead of
    /// the others.
    bool passesResultAddressAfterThis = false;

    /// Whether a parameter or the result has another type on the native side.
    bool needsConversion = false;

    /// The type of the function on the native side, or null when it is the type that the
    /// function already has.
    IRFuncType* nativeFuncType = nullptr;
};

/// The registers that the parameters after the current one can still use. Only the
/// System V convention needs the count: it passes an aggregate in registers only when all of
/// it fits in the ones that are left.
struct NativeRegisterState
{
    Index freeIntegerRegisters = 0;
    Index freeFloatRegisters = 0;
};

/// The state of one run of the pass over one module: the C calling convention of the target of
/// the compilation, the layout rules of the two sides of the boundary, and the types that the
/// pass has made for the values that travel in registers.
struct NativeCallingConventionContext
{
    IRModule* module;
    TargetProgram* targetProgram;
    TargetRequest* targetReq;
    DiagnosticSink* sink;

    /// Whether the `slang-llvm` library is there, and whether it can tell the convention of a
    /// target. A library that is older than the compiler cannot.
    bool hasLibrary = false;
    bool hasConventionQuery = false;
    TargetCCallingConvention convention = TargetCCallingConvention::Unknown;
    String targetTriple;

    IRTypeLayoutRules* cRules = nullptr;
    /// The layout rules of the target for the memory that Slang code allocates.
    IRTypeLayoutRules* defaultRules = nullptr;

    /// The struct types of two fields that hold a result in two registers. There is one for
    /// each pair of register types that a result of the module has, which are a handful.
    List<IRStructType*> registerPairTypes;

    NativeCallingConventionContext(
        IRModule* module,
        TargetProgram* targetProgram,
        DiagnosticSink* sink)
        : module(module)
        , targetProgram(targetProgram)
        , targetReq(targetProgram->getTargetReq())
        , sink(sink)
    {
        cRules = IRTypeLayoutRules::getC();
        IRBuilder builder(module);
        defaultRules =
            getTypeLayoutRuleForBuffer(targetProgram, builder.getPtrType(builder.getVoidType()));
        queryConvention();
    }

    /// Asks the `slang-llvm` library which C calling convention the target of the compilation
    /// has. The library knows what a target triple means, and the default triple of the host.
    void queryConvention()
    {
        ISlangSharedLibrary* library = targetReq->getSession()->getOrLoadSlangLLVM();
        if (!library)
            return;
        hasLibrary = true;

        // The code of a host-callable target runs in this process, whatever triple the options
        // name, so the back end emits it for the host.
        switch (targetReq->getTarget())
        {
        case CodeGenTarget::HostHostCallable:
        case CodeGenTarget::ShaderHostCallable:
            break;
        default:
            targetTriple =
                targetProgram->getOptionSet().getStringOption(CompilerOptionName::LLVMTargetTriple);
            break;
        }

        using ConventionFunc = SlangResult (*)(CharSlice, TargetCCallingConvention*);
        auto conventionFunc =
            (ConventionFunc)library->findFuncByName("getLLVMTargetCCallingConvention_V1");
        if (!conventionFunc)
            return;
        hasConventionQuery = SLANG_SUCCEEDED(conventionFunc(
            CharSlice(targetTriple.getBuffer(), targetTriple.getLength()),
            &convention));
    }

    /// Returns whether the target follows the Microsoft convention for a C++ member function,
    /// which returns every aggregate through memory whose address follows `this`.
    bool hasMicrosoftMemberConvention() const
    {
        return convention == TargetCCallingConvention::X86_64Windows ||
               convention == TargetCCallingConvention::AArch64Windows;
    }

    // ## Types

    static IRType* unwrapType(IRType* type)
    {
        for (;;)
        {
            if (auto attributedType = as<IRAttributedType>(type))
                type = attributedType->getBaseType();
            else if (auto rateQualifiedType = as<IRRateQualifiedType>(type))
                type = rateQualifiedType->getValueType();
            else
                return type;
        }
    }

    /// Returns whether C passes a value of `type` as an aggregate. A vector is one, because
    /// the C type of a Slang vector is a struct of its elements.
    static bool isAggregateType(IRType* type)
    {
        switch (unwrapType(type)->getOp())
        {
        case kIROp_StructType:
        case kIROp_ArrayType:
        case kIROp_UnsizedArrayType:
        case kIROp_VectorType:
        case kIROp_MatrixType:
            return true;
        default:
            return false;
        }
    }

    bool getCSizeAndAlignment(IRType* type, IRSizeAndAlignment& outSizeAndAlignment)
    {
        if (SLANG_FAILED(getSizeAndAlignment(targetReq, cRules, type, &outSizeAndAlignment)))
            return false;
        return outSizeAndAlignment.size != IRSizeAndAlignment::kIndeterminateSize;
    }

    /// Returns the vector of `bool` that `type` is or holds, or null when it holds none.
    ///
    /// The back end keeps a vector of `bool` in memory as packed bits, where C has a byte for
    /// each element, so native code cannot use the memory of one.
    IRType* findBoolVectorType(IRType* type)
    {
        type = unwrapType(type);
        switch (type->getOp())
        {
        case kIROp_StructType:
            for (auto field : as<IRStructType>(type)->getFields())
            {
                if (auto found = findBoolVectorType(field->getFieldType()))
                    return found;
            }
            return nullptr;
        case kIROp_ArrayType:
        case kIROp_UnsizedArrayType:
            return findBoolVectorType(as<IRArrayTypeBase>(type)->getElementType());
        case kIROp_VectorType:
            if (as<IRBoolType>(unwrapType(as<IRVectorType>(type)->getElementType())))
                return type;
            return nullptr;
        default:
            return nullptr;
        }
    }

    /// Returns whether `type` is a `half` or holds one.
    static bool holdsHalf(IRType* type)
    {
        type = unwrapType(type);
        switch (type->getOp())
        {
        case kIROp_HalfType:
            return true;
        case kIROp_StructType:
            for (auto field : as<IRStructType>(type)->getFields())
            {
                if (holdsHalf(field->getFieldType()))
                    return true;
            }
            return false;
        case kIROp_ArrayType:
        case kIROp_UnsizedArrayType:
            return holdsHalf(as<IRArrayTypeBase>(type)->getElementType());
        case kIROp_VectorType:
            return holdsHalf(as<IRVectorType>(type)->getElementType());
        default:
            return false;
        }
    }

    /// Returns the part of `type` that the back end cannot convert to its C layout, or null
    /// when it can convert all of `type`.
    ///
    /// A vector of `bool` has no C image in the memory of the back end, and an array without a
    /// size has no copy.
    IRType* findTypeWithoutCLayout(IRType* type)
    {
        type = unwrapType(type);
        switch (type->getOp())
        {
        case kIROp_StructType:
            for (auto field : as<IRStructType>(type)->getFields())
            {
                if (as<IRVoidType>(field->getFieldType()))
                    continue;
                if (auto found = findTypeWithoutCLayout(field->getFieldType()))
                    return found;
            }
            return nullptr;
        case kIROp_ArrayType:
            if (!as<IRIntLit>(as<IRArrayType>(type)->getElementCount()))
                return type;
            return findTypeWithoutCLayout(as<IRArrayType>(type)->getElementType());
        case kIROp_VectorType:
            if (findBoolVectorType(type))
                return type;
            if (!as<IRIntLit>(as<IRVectorType>(type)->getElementCount()))
                return type;
            return nullptr;
        case kIROp_UnsizedArrayType:
            return type;
        case kIROp_MatrixType:
            // `legalizeMatrixTypes` has turned every matrix into an array of vectors.
            SLANG_UNEXPECTED("a matrix type at the native boundary of an LLVM target");
        default:
            {
                IRSizeAndAlignment sizeAndAlignment;
                return getCSizeAndAlignment(type, sizeAndAlignment) ? nullptr : type;
            }
        }
    }

    /// Adds the scalars of `type`, which is at `offset` in the C layout of an aggregate, to
    /// `leaves`. Returns false when a part of `type` has no C layout.
    bool collectLeaves(IRType* type, IRIntegerValue offset, List<NativeLeaf>& leaves)
    {
        type = unwrapType(type);
        switch (type->getOp())
        {
        case kIROp_StructType:
            for (auto field : as<IRStructType>(type)->getFields())
            {
                if (as<IRVoidType>(field->getFieldType()))
                    continue;
                IRIntegerValue fieldOffset = 0;
                if (SLANG_FAILED(getOffset(targetReq, cRules, field, &fieldOffset)))
                    return false;
                if (!collectLeaves(field->getFieldType(), offset + fieldOffset, leaves))
                    return false;
            }
            return true;
        case kIROp_ArrayType:
        case kIROp_VectorType:
            {
                IRType* elementType = nullptr;
                IRInst* elementCount = nullptr;
                if (auto arrayType = as<IRArrayType>(type))
                {
                    elementType = arrayType->getElementType();
                    elementCount = arrayType->getElementCount();
                }
                else
                {
                    auto vectorType = as<IRVectorType>(type);
                    elementType = vectorType->getElementType();
                    elementCount = vectorType->getElementCount();
                }
                IRSizeAndAlignment elementSizeAndAlignment;
                if (!getCSizeAndAlignment(elementType, elementSizeAndAlignment))
                    return false;
                auto count = getIntVal(elementCount);
                for (IRIntegerValue i = 0; i < count; i++)
                {
                    auto elementOffset = offset + i * elementSizeAndAlignment.getStride();
                    if (!collectLeaves(elementType, elementOffset, leaves))
                        return false;
                }
                return true;
            }
        default:
            {
                // The conventions below know a register for a `float` and for a `double`.
                // `classifyAggregate` reports an aggregate that holds a `half` before it
                // collects the scalars.
                SLANG_ASSERT(type->getOp() != kIROp_HalfType);
                IRSizeAndAlignment sizeAndAlignment;
                if (!getCSizeAndAlignment(type, sizeAndAlignment))
                    return false;
                NativeLeaf leaf;
                leaf.offset = offset;
                leaf.size = sizeAndAlignment.size;
                leaf.isFloat = isFloatingType(type);
                leaves.add(leaf);
                return true;
            }
        }
    }

    /// Returns whether memory that holds a `type` in the layout of the target for Slang code
    /// also holds it in the C layout, so that native code and Slang code can share the memory.
    bool hasSameLayoutInC(IRType* type)
    {
        if (defaultRules == cRules)
            return true;

        type = unwrapType(type);
        IRSizeAndAlignment cSizeAndAlignment;
        IRSizeAndAlignment defaultSizeAndAlignment;
        if (SLANG_FAILED(getSizeAndAlignment(targetReq, cRules, type, &cSizeAndAlignment)) ||
            SLANG_FAILED(
                getSizeAndAlignment(targetReq, defaultRules, type, &defaultSizeAndAlignment)))
        {
            // A type without a layout, such as `void`, has nothing that a copy could convert.
            return true;
        }
        if (cSizeAndAlignment.size != defaultSizeAndAlignment.size ||
            cSizeAndAlignment.alignment != defaultSizeAndAlignment.alignment)
            return false;

        switch (type->getOp())
        {
        case kIROp_StructType:
            for (auto field : as<IRStructType>(type)->getFields())
            {
                if (as<IRVoidType>(field->getFieldType()))
                    continue;
                IRIntegerValue cOffset = 0;
                IRIntegerValue defaultOffset = 0;
                getOffset(targetReq, cRules, field, &cOffset);
                getOffset(targetReq, defaultRules, field, &defaultOffset);
                if (cOffset != defaultOffset || !hasSameLayoutInC(field->getFieldType()))
                    return false;
            }
            return true;
        case kIROp_ArrayType:
        case kIROp_UnsizedArrayType:
            return hasSameLayoutInC(as<IRArrayTypeBase>(type)->getElementType());
        default:
            return true;
        }
    }

    IRType* getCLayoutPtrType(IRBuilder& builder, IRType* type)
    {
        return builder.getPtrType(
            type,
            AccessQualifier::ReadWrite,
            AddressSpace::Generic,
            builder.getCBufferLayoutType());
    }

    /// Returns the unsigned integer type that covers `byteCount` bytes, which are at most 8.
    static IRType* getIntegerPieceType(IRBuilder& builder, IRIntegerValue byteCount)
    {
        if (byteCount <= 1)
            return builder.getUInt8Type();
        if (byteCount <= 2)
            return builder.getUInt16Type();
        if (byteCount <= 4)
            return builder.getUIntType();
        return builder.getUInt64Type();
    }

    /// Returns the struct type of two fields of `first` and `second`, which holds a result
    /// that the System V convention returns in two registers. `builder` inserts the type
    /// where the first function that needs it can refer to it.
    IRStructType* getRegisterPairType(IRBuilder& builder, IRType* first, IRType* second)
    {
        for (auto pairType : registerPairTypes)
        {
            ShortList<IRType*, 2> fieldTypes;
            for (auto field : pairType->getFields())
                fieldTypes.add(field->getFieldType());
            if (fieldTypes[0] == first && fieldTypes[1] == second)
                return pairType;
        }

        auto structType = builder.createStructType();
        builder.createStructField(structType, builder.createStructKey(), first);
        builder.createStructField(structType, builder.createStructKey(), second);
        registerPairTypes.add(structType);
        return structType;
    }

    /// Returns the type of the value that a function returns for a result that `plan` passes
    /// in registers: the type of its one piece, or the struct of its two pieces.
    static IRType* getResultInRegistersType(const NativeValuePlan& plan)
    {
        if (plan.resultPairType)
            return plan.resultPairType;
        SLANG_ASSERT(plan.pieces.getCount() == 1);
        return plan.pieces[0].type;
    }

    // ## Classification

    /// Returns how the convention passes a scalar of `type`, or nothing when the convention
    /// is not one that the pass implements and `type` may need an extension.
    bool tryGetScalarPassing(IRType* type, NativeParamPassing& outPassing)
    {
        outPassing = NativeParamPassing::Direct;
        type = unwrapType(type);

        bool isNarrowSigned = false;
        bool isNarrowUnsigned = false;
        bool isBool = false;
        switch (type->getOp())
        {
        case kIROp_BoolType:
            isBool = true;
            break;
        case kIROp_Int8Type:
        case kIROp_Int16Type:
            isNarrowSigned = true;
            break;
        case kIROp_UInt8Type:
        case kIROp_UInt16Type:
            isNarrowUnsigned = true;
            break;
        default:
            return true;
        }

        switch (convention)
        {
        case TargetCCallingConvention::X86_64Windows:
            // The callee may not rely on the upper bits of a narrow integer, but Clang and MSVC
            // both keep a `bool` extended.
            if (isBool)
                outPassing = NativeParamPassing::ZeroExtend;
            return true;
        case TargetCCallingConvention::AArch64:
        case TargetCCallingConvention::AArch64Windows:
            return true;
        case TargetCCallingConvention::X86_64SystemV:
        case TargetCCallingConvention::AArch64Darwin:
            if (isBool || isNarrowUnsigned)
                outPassing = NativeParamPassing::ZeroExtend;
            else if (isNarrowSigned)
                outPassing = NativeParamPassing::SignExtend;
            return true;
        default:
            return false;
        }
    }

    void setMemoryPlan(NativeValuePlan& plan, bool isResult)
    {
        plan.kind = NativeValuePlan::Kind::Memory;
        plan.pieces.clear();
        if (isResult)
            plan.passing = NativeParamPassing::StructReturn;
        else if (convention == TargetCCallingConvention::X86_64SystemV)
            plan.passing = NativeParamPassing::ByValue;
        else
            plan.passing = NativeParamPassing::Direct;
    }

    /// The Microsoft x64 convention passes an aggregate of 1, 2, 4 or 8 bytes as an integer
    /// of that size, and any other aggregate as the address of a copy.
    void classifyForWindowsX64(
        IRBuilder& builder,
        IRIntegerValue size,
        bool isResult,
        NativeValuePlan& plan)
    {
        if (size == 1 || size == 2 || size == 4 || size == 8)
        {
            plan.kind = NativeValuePlan::Kind::Registers;
            plan.pieces.add(NativePiece{getIntegerPieceType(builder, size), 0});
            return;
        }
        setMemoryPlan(plan, isResult);
    }

    /// The System V x86-64 convention splits an aggregate of at most 16 bytes into 8-byte
    /// parts. A part goes in a general-purpose register if it holds an integer or a pointer,
    /// and in a vector register if it only holds floating-point values. A parameter is passed
    /// in registers only if there is a free register for each part.
    void classifyForSystemV(
        IRBuilder& builder,
        const List<NativeLeaf>& leaves,
        IRIntegerValue size,
        bool isResult,
        NativeRegisterState& registers,
        NativeValuePlan& plan)
    {
        if (size > 16 || leaves.getCount() == 0)
        {
            setMemoryPlan(plan, isResult);
            return;
        }

        Index integerPartCount = 0;
        Index floatPartCount = 0;
        for (IRIntegerValue begin = 0; begin < size; begin += 8)
        {
            auto end = Math::Min(size, begin + 8);
            Index leafCount = 0;
            bool hasInteger = false;
            bool isOneFloatAtBegin = false;
            // The part ends where its last scalar ends, so that it leaves out the padding at
            // the end of the aggregate.
            IRIntegerValue usedEnd = begin;
            for (const auto& leaf : leaves)
            {
                if (leaf.offset >= end || leaf.offset + leaf.size <= begin)
                    continue;
                leafCount++;
                if (!leaf.isFloat)
                    hasInteger = true;
                isOneFloatAtBegin = leaf.isFloat && leaf.size == 4 && leaf.offset == begin;
                usedEnd = Math::Max(usedEnd, Math::Min(end, leaf.offset + leaf.size));
            }
            if (leafCount == 0)
            {
                // No C type that Slang produces has 8 bytes of padding.
                setMemoryPlan(plan, isResult);
                return;
            }

            NativePiece piece;
            piece.offset = begin;
            if (hasInteger)
            {
                piece.type = getIntegerPieceType(builder, usedEnd - begin);
                integerPartCount++;
            }
            else
            {
                piece.type = (leafCount == 1 && isOneFloatAtBegin)
                                 ? (IRType*)builder.getFloatType()
                                 : (IRType*)builder.getDoubleType();
                floatPartCount++;
            }
            plan.pieces.add(piece);
        }

        if (isResult)
        {
            plan.kind = NativeValuePlan::Kind::Registers;
            if (plan.pieces.getCount() == 2)
            {
                // LLVM returns a struct of two scalars in the two registers that the
                // convention names.
                plan.resultPairType =
                    getRegisterPairType(builder, plan.pieces[0].type, plan.pieces[1].type);
            }
            return;
        }

        if (integerPartCount > registers.freeIntegerRegisters ||
            floatPartCount > registers.freeFloatRegisters)
        {
            // An aggregate that does not fit goes on the stack as a whole and takes no
            // register.
            setMemoryPlan(plan, isResult);
            return;
        }
        registers.freeIntegerRegisters -= integerPartCount;
        registers.freeFloatRegisters -= floatPartCount;
        plan.kind = NativeValuePlan::Kind::Registers;
    }

    /// The AArch64 convention passes an aggregate of one to four floating-point values of the
    /// same type in as many vector registers, another aggregate of at most 16 bytes in one or
    /// two general-purpose registers, and a larger one as the address of a copy. LLVM places an
    /// array of a register type in consecutive registers or on the stack as a whole, as the
    /// convention requires.
    void classifyForAArch64(
        IRBuilder& builder,
        const List<NativeLeaf>& leaves,
        IRIntegerValue size,
        bool isResult,
        NativeValuePlan& plan)
    {
        bool isHomogeneousFloatAggregate = leaves.getCount() >= 1 && leaves.getCount() <= 4;
        for (const auto& leaf : leaves)
        {
            if (!leaf.isFloat || leaf.size != leaves[0].size)
                isHomogeneousFloatAggregate = false;
        }
        if (isHomogeneousFloatAggregate && leaves[0].size * leaves.getCount() != size)
            isHomogeneousFloatAggregate = false;

        auto countType = builder.getIntType();
        if (isHomogeneousFloatAggregate)
        {
            auto elementType = leaves[0].size == 4 ? (IRType*)builder.getFloatType()
                                                   : (IRType*)builder.getDoubleType();
            plan.kind = NativeValuePlan::Kind::Registers;
            plan.pieces.add(NativePiece{
                builder.getArrayType(
                    elementType,
                    builder.getIntValue(countType, leaves.getCount())),
                0});
            return;
        }
        if (leaves.getCount() == 0 || size > 16)
        {
            setMemoryPlan(plan, isResult);
            return;
        }

        plan.kind = NativeValuePlan::Kind::Registers;
        if (size <= 8)
        {
            plan.pieces.add(NativePiece{builder.getUInt64Type(), 0});
        }
        else
        {
            plan.pieces.add(NativePiece{
                builder.getArrayType(builder.getUInt64Type(), builder.getIntValue(countType, 2)),
                0});
        }
    }

    /// Decides how the convention passes a value of the aggregate `type`. Returns false, with
    /// the type that it cannot pass in `outUnsupportedType`, when it cannot.
    bool classifyAggregate(
        IRBuilder& builder,
        IRType* type,
        bool isResult,
        NativeRegisterState& registers,
        NativeValuePlan& plan,
        IRType*& outUnsupportedType)
    {
        plan.aggregateType = type;

        if (auto typeWithoutCLayout = findTypeWithoutCLayout(type))
        {
            outUnsupportedType = typeWithoutCLayout;
            return false;
        }
        if (holdsHalf(type))
        {
            // The conventions below know no register for a `half` inside an aggregate. An
            // aggregate that travels in memory needs none, but we report every aggregate that
            // holds a `half`, so that the rule depends on the type alone: it is the same for
            // every convention, and a field that is added to a struct does not change it.
            outUnsupportedType = type;
            return false;
        }
        IRSizeAndAlignment sizeAndAlignment;
        if (!getCSizeAndAlignment(type, sizeAndAlignment) || sizeAndAlignment.size == 0 ||
            sizeAndAlignment.alignment > 8)
        {
            // C has no aggregate without a member, and a buffer of 64-bit integers, which holds
            // the C layout of a value at the boundary, is aligned to 8 bytes.
            outUnsupportedType = type;
            return false;
        }
        auto size = sizeAndAlignment.size;

        // No convention places an aggregate of more than four 8-byte values in registers, so
        // the scalars of a larger one do not matter.
        const IRIntegerValue kMaxSizeInRegisters = 32;
        List<NativeLeaf> leaves;
        if (size <= kMaxSizeInRegisters && !collectLeaves(type, 0, leaves))
        {
            outUnsupportedType = type;
            return false;
        }

        switch (convention)
        {
        case TargetCCallingConvention::X86_64Windows:
            classifyForWindowsX64(builder, size, isResult, plan);
            return true;
        case TargetCCallingConvention::X86_64SystemV:
            classifyForSystemV(builder, leaves, size, isResult, registers, plan);
            return true;
        case TargetCCallingConvention::AArch64:
        case TargetCCallingConvention::AArch64Darwin:
        case TargetCCallingConvention::AArch64Windows:
            classifyForAArch64(builder, leaves, size, isResult, plan);
            return true;
        default:
            SLANG_UNEXPECTED("classifying an aggregate for an unknown calling convention");
        }
    }

    static void takeRegister(Index& freeRegisters)
    {
        if (freeRegisters > 0)
            freeRegisters--;
    }

    void diagnoseUnsupportedConvention(IRInst* func, SourceLoc location, IRType* type)
    {
        if (!hasConventionQuery)
        {
            // The library of an older release cannot tell the convention of the target, and its
            // builder cannot emit what a convention needs. An older library is a state of the
            // installation, not a defect of the compiler, so we report the error that the back
            // end reports for code that needs a newer builder.
            sink->diagnose(Diagnostics::SlangLlvmLibraryLacksBuilder{
                .functionName = "getLLVMTargetCCallingConvention_V1",
                .neededBy = "the C calling convention of this function",
                .location = location});
            return;
        }
        sink->diagnose(Diagnostics::NativeCallingConventionNotSupportedOnTarget{
            .func = func,
            .type = type,
            .target =
                targetTriple.getLength() ? "target '" + targetTriple + "'" : String("the host"),
            .location = location});
    }

    /// Decides how a parameter that is the address of a `valueType` by the rules of Slang
    /// crosses the boundary. `paramTypeOp` is the direction of the parameter: `out`, `inout`,
    /// `borrow in` or `ref`. Returns the part of `valueType` that native code cannot use, or
    /// null when the parameter can cross.
    IRType* planReferenceParam(IROp paramTypeOp, IRType* valueType, NativeValuePlan& plan)
    {
        // Native code uses the memory of the argument itself where the two layouts agree, so
        // that memory has to hold the image that C has.
        if (auto boolVectorType = findBoolVectorType(valueType))
            return boolVectorType;
        if (hasSameLayoutInC(valueType))
            return nullptr;

        // Where the layouts differ, native code gets a copy in the C layout. A `ref` parameter
        // is the address of the argument itself, which a copy cannot stand for.
        if (paramTypeOp == kIROp_RefParamType)
            return valueType;
        if (auto typeWithoutCLayout = findTypeWithoutCLayout(valueType))
            return typeWithoutCLayout;
        IRSizeAndAlignment sizeAndAlignment;
        if (!getCSizeAndAlignment(valueType, sizeAndAlignment) || sizeAndAlignment.alignment > 8)
            return valueType;
        plan.kind = NativeValuePlan::Kind::CopiedReference;
        plan.aggregateType = valueType;
        return nullptr;
    }

    /// Changes the plan of the aggregate result of a C++ member function of `funcType` to what
    /// the convention of the target gives a member function, where that is not what it gives a
    /// C function.
    void planAggregateResultOfMemberFunc(IRFuncType* funcType, NativeSignaturePlan& plan)
    {
        if (!hasMicrosoftMemberConvention())
            return;

        // The Microsoft convention returns every aggregate of a member function through
        // memory, whatever its size. The caller passes the address after `this` like any other
        // argument, and the function returns it, so the native signature needs no attribute.
        SLANG_RELEASE_ASSERT(
            funcType->getParamCount() != 0 && as<IRPtrTypeBase>(funcType->getParamType(0)));
        setMemoryPlan(plan.result, true);
        plan.result.passing = NativeParamPassing::Direct;
        plan.passesResultAddressAfterThis = true;
    }

    /// Decides how every parameter and the result of a function of `funcType` cross the
    /// boundary, and builds the type of the function on the native side. `func` is the
    /// function itself, or the code that calls it through its address, and `isMemberFunc`
    /// tells whether the function follows the convention for a C++ member function. Returns
    /// false after reporting an error that names `func` at `location` when the function cannot
    /// cross the boundary.
    bool planSignature(
        IRInst* func,
        SourceLoc location,
        IRFuncType* funcType,
        bool isMemberFunc,
        NativeSignaturePlan& plan)
    {
        IRBuilder builder(module);
        builder.setInsertBefore(func);

        const bool isKnownConvention = convention != TargetCCallingConvention::Unknown;

        NativeRegisterState registers;
        if (convention == TargetCCallingConvention::X86_64SystemV)
        {
            registers.freeIntegerRegisters = 6;
            registers.freeFloatRegisters = 8;
        }

        bool needsAttribute = false;
        IRType* unsupportedType = nullptr;

        // The result comes first, because the address of a result in memory takes the first
        // integer register.
        auto resultType = funcType->getResultType();
        if (isAggregateType(resultType))
        {
            if (!isKnownConvention)
            {
                diagnoseUnsupportedConvention(func, location, resultType);
                return false;
            }
            if (!classifyAggregate(
                    builder,
                    resultType,
                    true,
                    registers,
                    plan.result,
                    unsupportedType))
            {
                sink->diagnose(Diagnostics::TypeNotPassableByNativeCallingConvention{
                    .func = func,
                    .type = unsupportedType,
                    .location = location});
                return false;
            }
            if (isMemberFunc)
                planAggregateResultOfMemberFunc(funcType, plan);
            if (plan.result.kind == NativeValuePlan::Kind::Memory)
                takeRegister(registers.freeIntegerRegisters);
        }
        else if (!tryGetScalarPassing(resultType, plan.result.passing))
        {
            diagnoseUnsupportedConvention(func, location, resultType);
            return false;
        }

        for (UInt i = 0; i < funcType->getParamCount(); i++)
        {
            auto paramType = funcType->getParamType(i);
            NativeValuePlan paramPlan;
            if (auto ptrType = as<IRPtrTypeBase>(paramType))
            {
                // A pointer is passed as it is. The parameters that are an address by the
                // rules of Slang, and not by the choice of the user, get a copy when the
                // layout of the pointee differs, so that each side sees its own layout. A
                // `ref` parameter gets no copy, so its pointee has to have the layout of C.
                takeRegister(registers.freeIntegerRegisters);
                switch (paramType->getOp())
                {
                case kIROp_OutParamType:
                case kIROp_BorrowInOutParamType:
                case kIROp_BorrowInParamType:
                case kIROp_RefParamType:
                    if (auto typeWithoutCLayout = planReferenceParam(
                            paramType->getOp(),
                            ptrType->getValueType(),
                            paramPlan))
                    {
                        sink->diagnose(Diagnostics::TypeNotPassableByNativeCallingConvention{
                            .func = func,
                            .type = typeWithoutCLayout,
                            .location = location});
                        return false;
                    }
                    break;
                default:
                    break;
                }
            }
            else if (isAggregateType(paramType))
            {
                if (!isKnownConvention)
                {
                    diagnoseUnsupportedConvention(func, location, paramType);
                    return false;
                }
                if (!classifyAggregate(
                        builder,
                        paramType,
                        false,
                        registers,
                        paramPlan,
                        unsupportedType))
                {
                    sink->diagnose(Diagnostics::TypeNotPassableByNativeCallingConvention{
                        .func = func,
                        .type = unsupportedType,
                        .location = location});
                    return false;
                }
            }
            else
            {
                if (!tryGetScalarPassing(paramType, paramPlan.passing))
                {
                    diagnoseUnsupportedConvention(func, location, paramType);
                    return false;
                }
                if (isFloatingType(unwrapType(paramType)))
                    takeRegister(registers.freeFloatRegisters);
                else
                    takeRegister(registers.freeIntegerRegisters);
            }
            plan.params.add(paramPlan);
        }

        // Build the type of the function on the native side.
        List<IRType*> nativeParamTypes;
        List<IRInst*> passings;
        auto addPassing = [&](NativeParamPassing passing)
        {
            if (passing != NativeParamPassing::Direct)
                needsAttribute = true;
            passings.add(builder.getIntValue(builder.getIntType(), IRIntegerValue(passing)));
        };

        IRType* nativeResultType = resultType;
        switch (plan.result.kind)
        {
        case NativeValuePlan::Kind::Unchanged:
            addPassing(plan.result.passing);
            break;
        case NativeValuePlan::Kind::Registers:
            nativeResultType = getResultInRegistersType(plan.result);
            addPassing(NativeParamPassing::Direct);
            plan.needsConversion = true;
            needsAttribute = true;
            break;
        case NativeValuePlan::Kind::Memory:
            if (plan.passesResultAddressAfterThis)
            {
                // The function returns the address that it received after `this`.
                nativeResultType = getCLayoutPtrType(builder, resultType);
                addPassing(NativeParamPassing::Direct);
            }
            else
            {
                nativeResultType = builder.getVoidType();
                addPassing(NativeParamPassing::Direct);
                nativeParamTypes.add(getCLayoutPtrType(builder, resultType));
                addPassing(plan.result.passing);
                needsAttribute = true;
            }
            plan.needsConversion = true;
            break;
        default:
            SLANG_UNEXPECTED("unexpected plan for a result");
        }

        for (UInt i = 0; i < funcType->getParamCount(); i++)
        {
            const auto& paramPlan = plan.params[i];
            switch (paramPlan.kind)
            {
            case NativeValuePlan::Kind::Unchanged:
                nativeParamTypes.add(funcType->getParamType(i));
                addPassing(paramPlan.passing);
                break;
            case NativeValuePlan::Kind::Registers:
                for (const auto& piece : paramPlan.pieces)
                {
                    nativeParamTypes.add(piece.type);
                    addPassing(NativeParamPassing::Direct);
                }
                plan.needsConversion = true;
                needsAttribute = true;
                break;
            case NativeValuePlan::Kind::Memory:
                nativeParamTypes.add(getCLayoutPtrType(builder, paramPlan.aggregateType));
                addPassing(paramPlan.passing);
                plan.needsConversion = true;
                needsAttribute = true;
                break;
            case NativeValuePlan::Kind::CopiedReference:
                nativeParamTypes.add(getCLayoutPtrType(builder, paramPlan.aggregateType));
                addPassing(NativeParamPassing::Direct);
                plan.needsConversion = true;
                break;
            }

            if (i == 0 && plan.passesResultAddressAfterThis)
            {
                nativeParamTypes.add(getCLayoutPtrType(builder, resultType));
                addPassing(NativeParamPassing::Direct);
            }
        }

        // A signature of scalars that need no extension is the same under both conventions,
        // so such a function keeps its type.
        if (!plan.needsConversion && !needsAttribute)
            return true;

        // A function type holds one attribute, and `lowerErrorHandling` has removed the only
        // other one that a function type can have.
        SLANG_RELEASE_ASSERT(!funcType->getAttr());

        if (!needsAttribute)
        {
            // Only addresses differ: the layout behind a reference, or the address of the
            // result of a member function. Every convention passes an address the way a Slang
            // function does, so the native type carries no attribute, and the function may
            // cross a boundary whose convention the pass does not know.
            plan.nativeFuncType = builder.getFuncType(
                nativeParamTypes.getCount(),
                nativeParamTypes.getBuffer(),
                nativeResultType);
            return true;
        }

        // The attribute makes the back end follow the convention, which it can only do for a
        // convention that the `slang-llvm` library has named.
        SLANG_ASSERT(isKnownConvention);
        auto attribute = builder.getAttr(kIROp_NativeCallingConventionAttr, passings);
        plan.nativeFuncType = builder.getFuncType(
            nativeParamTypes.getCount(),
            nativeParamTypes.getBuffer(),
            nativeResultType,
            attribute);
        return true;
    }

    // ## Conversion

    /// Emits a local variable that can hold a value of `type` in the C layout, and returns
    /// its address as a pointer to `type` in the C layout. `outBuffer` is the same address
    /// as a pointer to the 64-bit integers that the variable is made of.
    IRInst* emitCLayoutVar(IRBuilder& builder, IRType* type, IRInst*& outBuffer)
    {
        IRSizeAndAlignment sizeAndAlignment;
        bool hasSize = getCSizeAndAlignment(type, sizeAndAlignment);
        SLANG_RELEASE_ASSERT(hasSize && sizeAndAlignment.alignment <= 8);

        auto wordCount = Math::Max(IRIntegerValue(1), (sizeAndAlignment.size + 7) / 8);
        outBuffer = builder.emitVar(builder.getArrayType(
            builder.getUInt64Type(),
            builder.getIntValue(builder.getIntType(), wordCount)));
        return builder.emitBitCast(getCLayoutPtrType(builder, type), outBuffer);
    }

    /// Emits the address of the bytes that `piece` holds in the buffer of an aggregate, as a
    /// pointer to the type of the piece.
    IRInst* emitPieceAddress(IRBuilder& builder, IRInst* buffer, const NativePiece& piece)
    {
        SLANG_ASSERT(piece.offset % 8 == 0);
        IRInst* address = buffer;
        if (piece.offset != 0)
            address = builder.emitElementAddress(buffer, piece.offset / 8);
        return builder.emitBitCast(builder.getPtrType(piece.type), address);
    }

    /// Emits the value that a function returns for a result that `plan` passes in registers,
    /// read from `buffer`, which holds the result in the C layout.
    IRInst* emitLoadResultInRegisters(
        IRBuilder& builder,
        IRInst* buffer,
        const NativeValuePlan& plan)
    {
        List<IRInst*> pieceValues;
        for (const auto& piece : plan.pieces)
            pieceValues.add(builder.emitLoad(emitPieceAddress(builder, buffer, piece)));
        if (!plan.resultPairType)
            return pieceValues[0];
        SLANG_ASSERT(plan.pieces.getCount() == 2);

        // Each field of the pair gets the bytes at the offset of its piece, which is not always
        // the offset of the field in the pair. For
        // `struct S { float a; [[vk::offset(8)]] float b; }`, the piece of `b` is at offset 8
        // of the result, and the second float of the pair is at offset 4.
        return builder.emitMakeStruct(plan.resultPairType, pieceValues);
    }

    /// Stores `value`, which a function returned for a result that `plan` passes in registers,
    /// to `buffer`, which then holds the result in the C layout.
    void emitStoreResultInRegisters(
        IRBuilder& builder,
        IRInst* buffer,
        const NativeValuePlan& plan,
        IRInst* value)
    {
        if (!plan.resultPairType)
        {
            builder.emitStore(emitPieceAddress(builder, buffer, plan.pieces[0]), value);
            return;
        }
        SLANG_ASSERT(plan.pieces.getCount() == 2);

        Index pieceIndex = 0;
        for (auto field : plan.resultPairType->getFields())
        {
            const auto& piece = plan.pieces[pieceIndex++];
            builder.emitStore(
                emitPieceAddress(builder, buffer, piece),
                builder.emitFieldExtract(piece.type, value, field->getKey()));
        }
    }

    /// Returns whether the callee reads the value that the caller has behind a parameter of
    /// the type `paramTypeOp`, which is `out`, `inout` or `borrow in`, and whether the caller
    /// reads what the callee left there.
    static bool doesCalleeReadParam(IROp paramTypeOp) { return paramTypeOp != kIROp_OutParamType; }
    static bool doesCalleeWriteParam(IROp paramTypeOp)
    {
        return paramTypeOp != kIROp_BorrowInParamType;
    }

    /// Moves the decorations that give `from` its symbol and make it visible to native code
    /// over to `to`, so that `to` is the function that native code calls.
    void moveSymbolDecorations(IRFunc* from, IRFunc* to)
    {
        List<IRDecoration*> decorations;
        for (auto decoration : from->getDecorations())
        {
            switch (decoration->getOp())
            {
            case kIROp_ExternCDecoration:
            case kIROp_ExternCppDecoration:
            case kIROp_DownstreamModuleExportDecoration:
            case kIROp_HLSLExportDecoration:
            case kIROp_DllExportDecoration:
                decorations.add(decoration);
                break;
            default:
                if (as<IRLinkageDecoration>(decoration))
                    decorations.add(decoration);
                break;
            }
        }
        for (auto decoration : decorations)
        {
            decoration->removeFromParent();
            decoration->insertAtStart(to);
        }
        if (auto nameHint = from->findDecoration<IRNameHintDecoration>())
        {
            IRBuilder builder(module);
            builder.addNameHintDecoration(to, nameHint->getNameOperand());
        }
    }

    /// Creates the function that native code calls instead of `func`, and returns it. It
    /// follows the convention of `plan`, converts its parameters to the values that `func`
    /// takes, calls `func`, and converts the result back.
    IRFunc* createNativeWrapper(IRFunc* func, IRFuncType* funcType, NativeSignaturePlan& plan)
    {
        IRBuilder builder(module);

        // The back end names functions in the order of the module and gives a function
        // without a symbol the name of its hint, so the wrapper comes first to get the symbol
        // that it shares the hint with.
        builder.setInsertBefore(func);
        auto wrapper = builder.createFunc();
        wrapper->setFullType(plan.nativeFuncType);
        wrapper->sourceLoc = func->sourceLoc;
        moveSymbolDecorations(func, wrapper);

        builder.setInsertInto(wrapper);
        builder.emitBlock();

        // A block begins with its parameters, so they all come before the code that
        // converts them.
        IRInst* resultAddress = nullptr;
        auto resultType = funcType->getResultType();
        const bool hasResultAddress = plan.result.kind == NativeValuePlan::Kind::Memory;
        if (hasResultAddress && !plan.passesResultAddressAfterThis)
            resultAddress = builder.emitParam(getCLayoutPtrType(builder, resultType));

        List<List<IRInst*>> nativeParams;
        auto originalParam = func->getFirstParam();
        for (UInt i = 0; i < funcType->getParamCount(); i++)
        {
            const auto& paramPlan = plan.params[i];
            List<IRInst*> params;
            switch (paramPlan.kind)
            {
            case NativeValuePlan::Kind::Unchanged:
                params.add(builder.emitParam(funcType->getParamType(i)));
                break;
            case NativeValuePlan::Kind::Registers:
                for (const auto& piece : paramPlan.pieces)
                    params.add(builder.emitParam(piece.type));
                break;
            case NativeValuePlan::Kind::Memory:
            case NativeValuePlan::Kind::CopiedReference:
                params.add(builder.emitParam(getCLayoutPtrType(builder, paramPlan.aggregateType)));
                break;
            }
            if (originalParam)
            {
                if (auto nameHint = originalParam->findDecoration<IRNameHintDecoration>();
                    nameHint && params.getCount() == 1)
                    builder.addNameHintDecoration(params[0], nameHint->getNameOperand());
                originalParam = originalParam->getNextParam();
            }
            nativeParams.add(params);

            if (i == 0 && hasResultAddress && plan.passesResultAddressAfterThis)
                resultAddress = builder.emitParam(getCLayoutPtrType(builder, resultType));
        }

        struct CopyBack
        {
            IRInst* nativeAddress;
            IRInst* slangAddress;
        };
        List<IRInst*> args;
        List<CopyBack> copyBacks;
        for (UInt i = 0; i < funcType->getParamCount(); i++)
        {
            const auto& paramPlan = plan.params[i];
            const auto& params = nativeParams[i];
            switch (paramPlan.kind)
            {
            case NativeValuePlan::Kind::Unchanged:
                args.add(params[0]);
                break;
            case NativeValuePlan::Kind::Registers:
                {
                    IRInst* buffer = nullptr;
                    auto address = emitCLayoutVar(builder, paramPlan.aggregateType, buffer);
                    for (Index p = 0; p < paramPlan.pieces.getCount(); p++)
                    {
                        builder.emitStore(
                            emitPieceAddress(builder, buffer, paramPlan.pieces[p]),
                            params[p]);
                    }
                    args.add(builder.emitLoad(address));
                }
                break;
            case NativeValuePlan::Kind::Memory:
                args.add(builder.emitLoad(params[0]));
                break;
            case NativeValuePlan::Kind::CopiedReference:
                {
                    auto paramTypeOp = funcType->getParamType(i)->getOp();
                    auto slangAddress = builder.emitVar(paramPlan.aggregateType);
                    if (doesCalleeReadParam(paramTypeOp))
                        builder.emitStore(slangAddress, builder.emitLoad(params[0]));
                    if (doesCalleeWriteParam(paramTypeOp))
                        copyBacks.add(CopyBack{params[0], slangAddress});
                    args.add(slangAddress);
                }
                break;
            }
        }

        auto result = builder.emitCallInst(resultType, func, args);
        for (const auto& copyBack : copyBacks)
            builder.emitStore(copyBack.nativeAddress, builder.emitLoad(copyBack.slangAddress));

        switch (plan.result.kind)
        {
        case NativeValuePlan::Kind::Unchanged:
            if (as<IRVoidType>(resultType))
                builder.emitReturn();
            else
                builder.emitReturn(result);
            break;
        case NativeValuePlan::Kind::Registers:
            {
                IRInst* buffer = nullptr;
                auto address = emitCLayoutVar(builder, resultType, buffer);
                builder.emitStore(address, result);
                builder.emitReturn(emitLoadResultInRegisters(builder, buffer, plan.result));
            }
            break;
        case NativeValuePlan::Kind::Memory:
            builder.emitStore(resultAddress, result);
            if (plan.passesResultAddressAfterThis)
                builder.emitReturn(resultAddress);
            else
                builder.emitReturn();
            break;
        default:
            SLANG_UNEXPECTED("unexpected plan for a result");
        }
        return wrapper;
    }

    /// Emits a call of `func`, a function that native code defines or the address of one,
    /// which passes `args` and takes the result as the convention of `plan` says. Returns
    /// the result as a value of the result type of `funcType`, the type that the function has
    /// for Slang code. The call gets the source location `loc`.
    IRInst* emitNativeCall(
        IRBuilder& builder,
        IRInst* func,
        IRFuncType* funcType,
        NativeSignaturePlan& plan,
        const List<IRInst*>& args,
        SourceLoc loc)
    {
        struct CopyBack
        {
            IRInst* slangAddress;
            IRInst* nativeAddress;
        };
        List<IRInst*> nativeArgs;
        List<CopyBack> copyBacks;

        auto resultType = funcType->getResultType();
        IRInst* resultAddress = nullptr;
        if (plan.result.kind == NativeValuePlan::Kind::Memory)
        {
            IRInst* buffer = nullptr;
            resultAddress = emitCLayoutVar(builder, resultType, buffer);
            if (!plan.passesResultAddressAfterThis)
                nativeArgs.add(resultAddress);
        }

        SLANG_RELEASE_ASSERT(UInt(args.getCount()) == funcType->getParamCount());
        for (UInt i = 0; i < funcType->getParamCount(); i++)
        {
            const auto& paramPlan = plan.params[i];
            auto arg = args[i];
            switch (paramPlan.kind)
            {
            case NativeValuePlan::Kind::Unchanged:
                nativeArgs.add(arg);
                break;
            case NativeValuePlan::Kind::Registers:
                {
                    IRInst* buffer = nullptr;
                    auto address = emitCLayoutVar(builder, paramPlan.aggregateType, buffer);
                    builder.emitStore(address, arg);
                    for (const auto& piece : paramPlan.pieces)
                    {
                        nativeArgs.add(builder.emitLoad(emitPieceAddress(builder, buffer, piece)));
                    }
                }
                break;
            case NativeValuePlan::Kind::Memory:
                {
                    IRInst* buffer = nullptr;
                    auto address = emitCLayoutVar(builder, paramPlan.aggregateType, buffer);
                    if (convention == TargetCCallingConvention::X86_64Windows)
                    {
                        // The Microsoft x64 convention requires the caller to align the copy
                        // of an aggregate that it passes by address to 16 bytes, whatever the
                        // alignment of the type is. The Microsoft compiler does so, and the
                        // callee may rely on it.
                        builder.addAlignedAddressDecoration(
                            buffer,
                            builder.getIntValue(builder.getIntType(), 16));
                    }
                    builder.emitStore(address, arg);
                    nativeArgs.add(address);
                }
                break;
            case NativeValuePlan::Kind::CopiedReference:
                {
                    auto paramTypeOp = funcType->getParamType(i)->getOp();
                    IRInst* buffer = nullptr;
                    auto address = emitCLayoutVar(builder, paramPlan.aggregateType, buffer);
                    if (doesCalleeReadParam(paramTypeOp))
                        builder.emitStore(address, builder.emitLoad(arg));
                    if (doesCalleeWriteParam(paramTypeOp))
                        copyBacks.add(CopyBack{arg, address});
                    nativeArgs.add(address);
                }
                break;
            }

            if (i == 0 && resultAddress && plan.passesResultAddressAfterThis)
                nativeArgs.add(resultAddress);
        }

        IRInst* result = nullptr;
        IRCall* nativeCall = nullptr;
        switch (plan.result.kind)
        {
        case NativeValuePlan::Kind::Unchanged:
            nativeCall = builder.emitCallInst(resultType, func, nativeArgs);
            result = nativeCall;
            break;
        case NativeValuePlan::Kind::Registers:
            {
                nativeCall =
                    builder.emitCallInst(getResultInRegistersType(plan.result), func, nativeArgs);
                IRInst* buffer = nullptr;
                auto address = emitCLayoutVar(builder, resultType, buffer);
                emitStoreResultInRegisters(builder, buffer, plan.result, nativeCall);
                result = builder.emitLoad(address);
            }
            break;
        case NativeValuePlan::Kind::Memory:
            // A member function also returns the address of the result, which the caller has
            // already.
            nativeCall = builder.emitCallInst(
                plan.passesResultAddressAfterThis ? resultAddress->getDataType()
                                                  : builder.getVoidType(),
                func,
                nativeArgs);
            result = builder.emitLoad(resultAddress);
            break;
        default:
            SLANG_UNEXPECTED("unexpected plan for a result");
        }
        nativeCall->sourceLoc = loc;

        for (const auto& copyBack : copyBacks)
            builder.emitStore(copyBack.slangAddress, builder.emitLoad(copyBack.nativeAddress));

        return result;
    }

    /// Creates the function that Slang code uses instead of `func`, a function that native
    /// code defines. It has the type that `func` had, and calls `func` as the C convention
    /// of `plan` says.
    void createSlangWrapper(IRFunc* func, IRFuncType* funcType, NativeSignaturePlan& plan)
    {
        IRBuilder builder(module);

        // The declaration keeps the symbol that it shares the name hint with: the back end
        // names functions in the order of the module, so the wrapper comes second.
        builder.setInsertAfter(func);
        auto wrapper = builder.createFunc();
        wrapper->setFullType(funcType);
        wrapper->sourceLoc = func->sourceLoc;
        if (auto nameHint = func->findDecoration<IRNameHintDecoration>())
            builder.addNameHintDecoration(wrapper, nameHint->getNameOperand());

        // The wrapper only converts values, so the back end inlines it where it can.
        builder.addForceInlineDecoration(wrapper);

        // Every use of the function now refers to the wrapper. A use is not always a call in
        // the body of a function: the initializer of a constant calls the function at the
        // scope of the module, and the instructions of a conversion would not run there.
        func->replaceUsesWith(wrapper);
        func->setFullType(plan.nativeFuncType);

        builder.setInsertInto(wrapper);
        builder.emitBlock();
        List<IRInst*> args;
        for (UInt i = 0; i < funcType->getParamCount(); i++)
            args.add(builder.emitParam(funcType->getParamType(i)));

        auto result = emitNativeCall(builder, func, funcType, plan, args, func->sourceLoc);
        if (as<IRVoidType>(funcType->getResultType()))
            builder.emitReturn();
        else
            builder.emitReturn(result);
    }

    void processFunc(IRFunc* func)
    {
        auto funcType = as<IRFuncType>(func->getDataType());
        if (!funcType)
            return;

        NativeSignaturePlan plan;
        if (!planSignature(func, func->sourceLoc, funcType, false, plan))
            return;
        if (!plan.nativeFuncType)
            return;

        if (!plan.needsConversion)
        {
            // Only the extension of a narrow integer differs, which is a property of the
            // type of the function and changes no value.
            func->setFullType(plan.nativeFuncType);
            return;
        }

        if (func->isDefinition())
        {
            createNativeWrapper(func, funcType, plan);
            return;
        }

        if (func->hasUses())
            createSlangWrapper(func, funcType, plan);
        else
            func->setFullType(plan.nativeFuncType);
    }

    /// Returns the calls whose callee is a value of the type `funcType`.
    static List<IRCall*> collectCallsThroughValuesOfType(IRFuncType* funcType)
    {
        List<IRCall*> calls;
        for (auto typeUse = funcType->firstUse; typeUse; typeUse = typeUse->nextUse)
        {
            // A use of the type is either the type of a value, or an operand of another type.
            auto value = typeUse->getUser();
            if (typeUse != &value->typeUse)
                continue;
            for (auto use = value->firstUse; use; use = use->nextUse)
            {
                if (auto call = as<IRCall>(use->getUser()); call && call->getCalleeUse() == use)
                    calls.add(call);
            }
        }
        return calls;
    }

    /// Returns the functions that the module defines with the type `funcType`.
    static List<IRFunc*> collectDefinitionsOfType(IRFuncType* funcType)
    {
        List<IRFunc*> funcs;
        for (auto typeUse = funcType->firstUse; typeUse; typeUse = typeUse->nextUse)
        {
            auto func = as<IRFunc>(typeUse->getUser());
            if (func && typeUse == &func->typeUse && func->isDefinition())
                funcs.add(func);
        }
        return funcs;
    }

    /// Returns the function or the global variable whose code `inst` belongs to.
    static IRInst* getGlobalValueWithCodeOf(IRInst* inst)
    {
        while (!as<IRModuleInst>(inst->getParent()))
            inst = inst->getParent();
        return inst;
    }

    /// Makes `func`, a function that the module defines for native code to call through its
    /// address, follow the convention of `plan`: every value that held the address of `func`
    /// holds the address of a wrapper with the native signature, and `func` keeps `funcType`,
    /// the type that it has for Slang code.
    void replaceDefinitionWithNativeWrapper(
        IRFunc* func,
        IRFuncType* funcType,
        NativeSignaturePlan& plan)
    {
        // The wrapper calls `func`, so we list the values that hold the address before the
        // wrapper exists.
        List<IRUse*> uses;
        for (auto use = func->firstUse; use; use = use->nextUse)
            uses.add(use);

        func->setFullType(funcType);
        auto wrapper = createNativeWrapper(func, funcType, plan);
        for (auto use : uses)
            use->set(wrapper);
    }

    /// Rewrites the calls through a value of `nativeFuncType` and the functions that the module
    /// defines with that type to the convention of the target, and replaces the type by the one
    /// that the convention gives the function. `nativeFuncType` is the type of the address of
    /// a function that native code defines or calls: a C function, or a C++ member function
    /// when the type has an `IRNativeMemberFuncAttr`.
    void processNativeFuncType(IRFuncType* nativeFuncType)
    {
        IRBuilder builder(module);
        builder.setInsertBefore(nativeFuncType);
        const bool isMemberFunc = nativeFuncType->findAttr<IRNativeMemberFuncAttr>() != nullptr;

        // The parameters and the result are the ones that Slang code passes, so the type
        // without the attribute is the type that the function has for Slang code.
        List<IRType*> paramTypes;
        for (UInt i = 0; i < nativeFuncType->getParamCount(); i++)
            paramTypes.add(nativeFuncType->getParamType(i));
        auto funcType = builder.getFuncType(paramTypes, nativeFuncType->getResultType());

        // An address crosses no boundary until code calls through it or native code receives
        // it, so the calls and the definitions decide whether the signature has to be one that
        // the target can pass.
        IRFuncType* loweredFuncType = funcType;
        auto calls = collectCallsThroughValuesOfType(nativeFuncType);
        auto definitions = collectDefinitionsOfType(nativeFuncType);
        if (calls.getCount() != 0 || definitions.getCount() != 0)
        {
            // A call that the compiler has inlined from the body of an import has the location
            // of the call of the import in the program, which an error then points at. The call
            // in the body of an import has no location, so that an error points at the import.
            IRInst* user = nullptr;
            SourceLoc location;
            if (calls.getCount() != 0)
            {
                user = getGlobalValueWithCodeOf(calls[0]);
                location = calls[0]->sourceLoc.isValid() ? calls[0]->sourceLoc : user->sourceLoc;
            }
            else
            {
                user = definitions[0];
                location = user->sourceLoc;
            }
            NativeSignaturePlan plan;
            if (!planSignature(user, location, funcType, isMemberFunc, plan))
                return;
            if (plan.nativeFuncType)
                loweredFuncType = plan.nativeFuncType;
            if (plan.needsConversion)
            {
                for (auto call : calls)
                {
                    builder.setInsertBefore(call);
                    List<IRInst*> args;
                    for (auto arg : call->getArgsList())
                        args.add(arg);
                    auto result = emitNativeCall(
                        builder,
                        call->getCallee(),
                        funcType,
                        plan,
                        args,
                        call->sourceLoc);
                    call->replaceUsesWith(result);
                    call->removeAndDeallocate();
                }
                for (auto definition : definitions)
                    replaceDefinitionWithNativeWrapper(definition, funcType, plan);
            }
        }

        // Every value of the type, such as the variable that holds the address, now has the
        // type that the back end emits calls for.
        nativeFuncType->replaceUsesWith(loweredFuncType);
        nativeFuncType->removeAndDeallocate();
    }

    void processModule()
    {
        // Without the library, the back end reports that it cannot generate code.
        if (!hasLibrary)
            return;

        List<IRFunc*> funcs;
        List<IRFuncType*> nativeFuncTypes;
        for (auto inst : module->getGlobalInsts())
        {
            if (isNativeBoundaryFunc(inst))
                funcs.add(as<IRFunc>(inst));
            else if (auto funcType = as<IRFuncType>(inst);
                     funcType && (funcType->findAttr<IRNativeFuncAttr>() ||
                                  funcType->findAttr<IRNativeMemberFuncAttr>()))
                nativeFuncTypes.add(funcType);
        }
        for (auto func : funcs)
            processFunc(func);
        for (auto nativeFuncType : nativeFuncTypes)
            processNativeFuncType(nativeFuncType);
    }
};

} // namespace

void lowerNativeCallingConvention(
    IRModule* module,
    TargetProgram* targetProgram,
    DiagnosticSink* sink)
{
    NativeCallingConventionContext context(module, targetProgram, sink);
    context.processModule();
}

} // namespace Slang
