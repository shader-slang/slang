// slang-emit-c-like.h
#ifndef SLANG_EMIT_C_LIKE_H
#define SLANG_EMIT_C_LIKE_H

#include "core/slang-basic.h"
#include "slang-emit-base.h"
#include "slang-emit-precedence.h"
#include "slang-emit-source-writer.h"
#include "slang/ir-passes/slang-ir-restructure.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir.h"
#include "slang/slang-compiler.h"

namespace Slang
{

class CLikeSourceEmitter : public SourceEmitterBase
{
public:
    enum class EmitLayoutSemanticOption
    {
        kPreType,
        kPostType
    };

    struct Desc
    {
        CodeGenContext* codeGenContext = nullptr;

        /// The stage for the entry point we are being asked to compile
        Stage entryPointStage = Stage::Unknown;

        /// The "effective" profile that is being used to emit code,
        /// combining information from the target and entry point.
        Profile effectiveProfile = Profile::RawEnum::Unknown;

        /// The source writer to use
        SourceWriter* sourceWriter = nullptr;
    };

    enum
    {
        kThreadGroupAxisCount = 3,
    };

    typedef unsigned int ESemanticMask;
    enum
    {
        kESemanticMask_None = 0,
        kESemanticMask_NoPackOffset = 1 << 0,
        kESemanticMask_Default = kESemanticMask_NoPackOffset,
    };

    /// A C-style declarator, used for emitting types and declarations.
    ///
    /// A C-style declaration typically has a *type specifier* (like
    /// `int` or `MyType`) and a *declarator* (like `myVar` or
    /// `myArray[]` or `*myPtr`).
    ///
    /// The type of a declaration depends on both the type specifier
    /// the declarator, and we already have logic to "unwrap" the
    /// syntax of a declarator as part of the parser.
    ///
    /// A `DeclaratorInfo` is used for the inverse process: taking
    /// a complete type and splitting out the parts that need to be
    /// handled as declarators when emitting code in a C-like language.
    ///
    struct DeclaratorInfo
    {
    public:
        enum class Flavor
        {
            Name,
            Ptr,
            Ref,
            SizedArray,
            UnsizedArray,
            LiteralSizedArray,
            Attributed,
        };
        Flavor flavor;

    protected:
        DeclaratorInfo(Flavor flavor)
            : flavor(flavor)
        {
        }
    };

    /// A simple declarator that only includes a name
    struct NameDeclaratorInfo : DeclaratorInfo
    {
        const StringSliceLoc* nameAndLoc;

        NameDeclaratorInfo(StringSliceLoc const* nameAndLoc)
            : DeclaratorInfo(Flavor::Name), nameAndLoc(nameAndLoc)
        {
        }
    };

    /// A "chained" declarator that may a nested declarator.
    struct ChainedDeclaratorInfo : DeclaratorInfo
    {
        DeclaratorInfo* next = nullptr;

    protected:
        ChainedDeclaratorInfo(Flavor flavor, DeclaratorInfo* next)
            : DeclaratorInfo(flavor), next(next)
        {
        }
    };

    struct PtrDeclaratorInfo : ChainedDeclaratorInfo
    {
        PtrDeclaratorInfo(DeclaratorInfo* next)
            : ChainedDeclaratorInfo(Flavor::Ptr, next)
        {
        }
    };

    struct RefDeclaratorInfo : ChainedDeclaratorInfo
    {
        RefDeclaratorInfo(DeclaratorInfo* next)
            : ChainedDeclaratorInfo(Flavor::Ref, next)
        {
        }
    };

    struct SizedArrayDeclaratorInfo : ChainedDeclaratorInfo
    {
        IRInst* elementCount;

        SizedArrayDeclaratorInfo(DeclaratorInfo* next, IRInst* elementCount)
            : ChainedDeclaratorInfo(Flavor::SizedArray, next), elementCount(elementCount)
        {
        }
    };

    struct UnsizedArrayDeclaratorInfo : ChainedDeclaratorInfo
    {
        UnsizedArrayDeclaratorInfo(DeclaratorInfo* next)
            : ChainedDeclaratorInfo(Flavor::UnsizedArray, next)
        {
        }
    };

    struct LiteralSizedArrayDeclaratorInfo : ChainedDeclaratorInfo
    {
        IRIntegerValue elementCount;

        LiteralSizedArrayDeclaratorInfo(DeclaratorInfo* next, IRIntegerValue elementCount)
            : ChainedDeclaratorInfo(Flavor::LiteralSizedArray, next), elementCount(elementCount)
        {
        }
    };

    struct AttributedDeclaratorInfo : ChainedDeclaratorInfo
    {
        AttributedDeclaratorInfo(DeclaratorInfo* next, IRInst* instWithAttributes)
            : ChainedDeclaratorInfo(Flavor::Attributed, next)
            , instWithAttributes(instWithAttributes)
        {
        }

        IRInst* instWithAttributes;
    };

    struct FuncTypeDeclaratorInfo : ChainedDeclaratorInfo
    {
        FuncTypeDeclaratorInfo(DeclaratorInfo* next, IRFuncType* funcTypeInst)
            : ChainedDeclaratorInfo(Flavor::Attributed, next), funcType(funcTypeInst)
        {
        }

        IRFuncType* funcType;
    };

    struct ComputeEmitActionsContext;

    // An action to be performed during code emit.
    struct EmitAction
    {
        enum Level
        {
            ForwardDeclaration,
            Definition,
        };
        Level level;
        IRInst* inst;
    };

    // A chain of variables to use for emitting semantic/layout info
    struct EmitVarChain
    {
        IRVarLayout* varLayout;
        EmitVarChain* next;

        EmitVarChain()
            : varLayout(nullptr), next(nullptr)
        {
        }

        EmitVarChain(IRVarLayout* varLayout)
            : varLayout(varLayout), next(nullptr)
        {
        }

        EmitVarChain(IRVarLayout* varLayout, EmitVarChain* next)
            : varLayout(varLayout), next(next)
        {
        }
    };


    /// Must be called before used
    virtual SlangResult init();

    /// Ctor
    CLikeSourceEmitter(const Desc& desc);


    /// Get the source manager
    SourceManager* getSourceManager() { return m_codeGenContext->getSourceManager(); }

    /// Get the source writer used
    SourceWriter* getSourceWriter() const { return m_writer; }

    /// Get the diagnostic sink
    DiagnosticSink* getSink() { return m_codeGenContext->getSink(); }

    /// Diagnose a diagnostic only once per diagnostic ID and all parameters
    template<typename... Args>
    void diagnoseOnce(SourceLoc loc, DiagnosticInfo const& diagnostic, Args&&... args)
    {
        // For diagnostics with parameters, we'll use all parameters to create a unique key
        // This prevents duplicate diagnostics while allowing different parameter combinations
        if constexpr (sizeof...(args) > 0)
        {
            String key = String(diagnostic.id);
            ((key = key + "|" + String(args)), ...); // Fold expression to append all args
            if (!m_reportedDiagnosticKeys.add(key))
                return;
        }
        else
        {
            // For diagnostics without parameters, just use the ID
            if (!m_reportedDiagnosticIds.add(diagnostic.id))
                return;
        }

        // Report the diagnostic
        getSink()->diagnose(loc, diagnostic, std::forward<Args>(args)...);
    }

    /// Diagnose a rich diagnostic only once per unique key (diagnostic ID + serialized content).
    template<typename D>
    void diagnoseOnce(D const& diagnostic)
    {
        auto genericDiag = diagnostic.toGenericDiagnostic();
        StringBuilder keyBuilder;
        keyBuilder << D::getInfo()->id;
        keyBuilder << "|" << genericDiag.primarySpan.range.begin.getRaw();
        // Use the span message for uniqueness since it contains interpolated values
        keyBuilder << "|" << genericDiag.primarySpan.message;
        String key = keyBuilder.produceString();
        if (!m_reportedDiagnosticKeys.add(key))
            return; // Already reported
        getSink()->diagnose(diagnostic);
    }

    /// Get the code gen target
    CodeGenTarget getTarget() { return m_target; }
    /// Get the source style
    SLANG_FORCE_INLINE SourceLanguage getSourceLanguage() const { return m_sourceLanguage; }

    void noteInternalErrorLoc(SourceLoc loc) { return getSink()->noteInternalErrorLoc(loc); }

    CapabilitySet getTargetCaps() { return m_codeGenContext->getTargetCaps(); }

    CodeGenContext* getCodeGenContext() { return m_codeGenContext; }
    TargetRequest* getTargetReq() { return m_codeGenContext->getTargetReq(); }
    Session* getSession() { return m_codeGenContext->getSession(); }
    Linkage* getLinkage() { return m_codeGenContext->getLinkage(); }
    ComponentType* getProgram() { return m_codeGenContext->getProgram(); }
    TargetProgram* getTargetProgram() { return m_codeGenContext->getTargetProgram(); }
    //
    // Types
    //

    void ensureTypePrelude(IRType* type);
    void emitDeclarator(DeclaratorInfo* declarator) { emitDeclaratorImpl(declarator); }
    virtual void emitDeclaratorImpl(DeclaratorInfo* declarator);

    void emitType(IRType* type, const StringSliceLoc* nameLoc) { emitTypeImpl(type, nameLoc); }
    void emitType(IRType* type, Name* name);
    void emitType(IRType* type, String const& name);
    void emitType(IRType* type);
    void emitType(IRType* type, Name* name, SourceLoc const& nameLoc);
    void emitType(IRType* type, NameLoc const& nameAndLoc);
    bool hasExplicitConstantBufferOffset(IRInst* cbufferType);
    bool isSingleElementConstantBuffer(IRInst* cbufferType);
    bool shouldForceUnpackConstantBufferElements(IRInst* cbufferType);
    //
    // Expressions
    //

    bool maybeEmitParens(EmitOpInfo& outerPrec, const EmitOpInfo& prec);

    void maybeCloseParens(bool needClose);

    void emitStringLiteral(const String& value);

    void emitVal(IRInst* val, const EmitOpInfo& outerPrec);

    void emitStore(IRStore* store);
    virtual void _emitStoreImpl(IRStore* store);
    void _emitInstAsDefaultInitializedVar(IRInst* inst, IRType* type);
    void _emitInstAsVarInitializerImpl(IRInst* inst);

    UInt getBindingOffset(EmitVarChain* chain, LayoutResourceKind kind);
    UInt getBindingSpace(EmitVarChain* chain, LayoutResourceKind kind);

    /// Finds the binding offset for *all* the kinds that match the kindFlags
    /// Thus only meaningful if multiple kinds can be treated as the same as far as binding is
    /// concerned. In particular is useful for GLSL binding emit, where some HLSL resource kinds can
    /// appear but are in effect the same as DescriptorSlot
    UInt getBindingOffsetForKinds(EmitVarChain* chain, LayoutResourceKindFlags kindFlags);
    UInt getBindingSpaceForKinds(EmitVarChain* chain, LayoutResourceKindFlags kindFlags);

    // Utility code for generating unique IDs as needed
    // during the emit process (e.g., for declarations
    // that didn't originally have names, but now need to).
    UInt allocateUniqueID();

    // IR-level emit logic

    UInt getID(IRInst* value);

    /// "Scrub" a name so that it complies with restrictions of the target language.
    void appendScrubbedName(const UnownedStringSlice& name, StringBuilder& out);

    String generateName(IRInst* inst);
    virtual String generateEntryPointNameImpl(IREntryPointDecoration* entryPointDecor);

    String getName(IRInst* inst);
    String getUnmangledName(IRInst* inst);

    void emitSimpleValue(IRInst* inst) { emitSimpleValueImpl(inst); }

    enum class FoldPolicy
    {
        Never,
        Always,
        WhenSafe,
    };

    /// Return whether `inst` is never folded, always folded (e.g. an address on a target without
    /// pointers), or folded only when it is safe. The answer depends on `inst` and, for some
    /// instructions, on the kinds of its users, but never on where those users are.
    virtual FoldPolicy getFoldPolicy(IRInst* inst);

    /// Return true if `inst` is folded into the expressions of its users instead of being
    /// emitted as a declaration of its own. This is the final fold decision, and
    /// `isSafeToFoldIntoUseSites` is one of the checks it makes.
    virtual bool shouldFoldInstIntoUseSites(IRInst* inst);

    /// Return true if the text of `inst` can be emitted where its users are emitted without
    /// moving it past a possible side effect, into another block, or into a branch.
    bool isSafeToFoldIntoUseSites(IRInst* inst);

    void emitOperand(IRInst* inst, EmitOpInfo const& outerPrec)
    {
        emitOperandImpl(inst, outerPrec);
    }

    void emitArgs(IRInst* inst);

    void emitRateQualifiers(IRInst* value);
    void emitRateQualifiersAndAddressSpace(IRInst* value);

    void emitInstResultDecl(IRInst* inst);

    template<typename T>
    IRTargetSpecificDecoration* findBestTargetDecoration(IRInst* inst);
    IRTargetIntrinsicDecoration* _findBestTargetIntrinsicDecoration(IRInst* inst);

    // Find the definition of a target intrinsic either from __target_intrinsic decoration, or from
    // a genericAsm inst in the function body. `outInst` is the decoration or the genericAsm inst.
    bool findTargetIntrinsicDefinition(
        IRInst* callee,
        UnownedStringSlice& outDefinition,
        IRInst*& outInst);

    // Check if the string being used to define a target intrinsic
    // is an "ordinary" name, such that we can simply emit a call
    // to the new name with the arguments of the old operation.
    static bool isOrdinaryName(const UnownedStringSlice& name);

    void emitComInterfaceCallExpr(IRCall* inst, EmitOpInfo const& inOuterPrec);

    void emitIntrinsicCallExpr(
        IRCall* inst,
        UnownedStringSlice intrinsicDefinition,
        IRInst* intrinsicInst,
        EmitOpInfo const& inOuterPrec);

    void emitCallExpr(IRCall* inst, EmitOpInfo outerPrec);

    void emitLiveness(IRInst* inst) { emitLivenessImpl(inst); }

    void emitInstExpr(IRInst* inst, EmitOpInfo const& inOuterPrec);
    void defaultEmitInstExpr(IRInst* inst, EmitOpInfo const& inOuterPrec);
    void diagnoseUnhandledInst(IRInst* inst);
    void emitInst(IRInst* inst);

    void emitSemanticsPrefix(IRInst* inst);
    void emitSemantics(IRInst* inst, bool allowOffsets = false);
    void emitSemanticsUsingVarLayout(IRVarLayout* varLayout);

    void emitDecorationLayoutSemantics(IRInst* inst, char const* uniformSemanticSpelling);
    void emitLayoutSemantics(IRInst* inst, char const* uniformSemanticSpelling);

    /// Emit high-level language statements from a structured region.
    ///
    /// If `breakRegionToOmit` is non-null, that specific `break` region is skipped rather
    /// than emitted. This is used to drop the redundant switch-terminating break for targets
    /// that want break-free case bodies (see shouldEmitSwitchCaseTerminatingBreak). Because
    /// `break` regions are leaves (no `nextRegion`), only the single trailing break of the
    /// chain can match, so nested/early breaks are unaffected.
    void emitRegion(Region* inRegion, Region* breakRegionToOmit = nullptr);

    /// Emit high-level language statements from a structured region tree.
    void emitRegionTree(RegionTree* regionTree);

    // Is an IR function a definition? (otherwise it is a declaration)
    bool isDefinition(IRFunc* func);

    void emitEntryPointAttributes(IRFunc* irFunc, IREntryPointDecoration* entryPointDecor);

    /// Emit high-level statements for the body of a function.
    void emitFunctionBody(IRGlobalValueWithCode* code);

    /// A loop that is emitted with its counter in a `for` header (see `tryMatchCountedLoop`).
    /// A match guarantees that `counter` is a local `int` or `uint` var whose only stores are
    /// `initStore`, in the block that enters the loop, and `updateStore`, in the continue
    /// block, which writes `counter + step` (or `counter - step`, if `isDecrement`); and that
    /// every load of it is emitted inside the loop body and reads the current iteration's
    /// value.
    struct CountedLoop
    {
        IRVar* counter = nullptr;
        IRStore* initStore = nullptr;
        IRStore* updateStore = nullptr;
        IRIntLit* step = nullptr;
        bool isDecrement = false;
        /// The update's `add`/`sub`, and the load of the counter it reads, when nothing else
        /// uses them (otherwise null). The header recomputes them.
        IRInst* updateValue = nullptr;
        IRInst* updateLoad = nullptr;
    };

    /// Find the loops in `region`, the regions after it and the regions nested in them that
    /// can be emitted as counted `for` loops, and record them in `m_countedLoops` and
    /// `m_instsSubsumedByLoopHeader`.
    void findCountedLoops(RegionTree* regionTree, Region* region);
    /// Returns true, and fills in `outLoop`, if `loopRegion` can be emitted as a counted `for`
    /// loop. Has no other effect.
    bool tryMatchCountedLoop(RegionTree* regionTree, LoopRegion* loopRegion, CountedLoop& outLoop);
    /// Returns the initial store of `counter` if its uses other than `updateStore` are exactly
    /// one store in the block that enters the loop and loads that are emitted only inside the
    /// loop body, none of them after `updateStore`; otherwise null.
    IRStore* findCountedLoopInitStore(
        RegionTree* regionTree,
        LoopRegion* loopRegion,
        IRVar* counter,
        IRStore* updateStore);
    /// Returns true if every emitted copy of `block` is nested in the body of `loopRegion`.
    static bool isBlockEmittedOnlyInLoopBody(
        RegionTree* regionTree,
        IRBlock* block,
        LoopRegion* loopRegion);
    /// Emit `for (<declaration of counter> = <initial value>; ; counter = counter + step)`.
    void emitCountedLoopHeader(const CountedLoop& countedLoop);

    void emitFuncHeader(IRFunc* func) { emitFuncHeaderImpl(func); }
    void emitSimpleFunc(IRFunc* func) { emitSimpleFuncImpl(func); }

    void emitSwitchCaseSelectors(const SwitchRegion::Case* currentCase, bool isDefault)
    {
        emitSwitchCaseSelectorsImpl(currentCase, isDefault);
    }

    void emitParamType(IRType* type, String const& name) { emitParamTypeImpl(type, name); }

    void emitFuncDecl(IRFunc* func);
    void emitFuncDecl(IRFunc* func, const String& name);


    IREntryPointLayout* getEntryPointLayout(IRFunc* func);

    IREntryPointLayout* asEntryPoint(IRFunc* func);

    // Detect if the given IR function/type represents a
    // declaration of an intrinsic/builtin for the
    // current code-generation target.
    bool isTargetIntrinsic(IRInst* func);

    void emitFunc(IRFunc* func);
    void emitFuncDecorations(IRFunc* func) { emitFuncDecorationsImpl(func); }

    void emitStruct(IRStructType* structType);
    // This is used independently of `emitStruct` by some GLSL parameter group
    // output functionality
    void emitStructDeclarationsBlock(IRStructType* structType, bool allowOffsetLayout);
    void emitClass(IRClassDataType* classType);

    /// Emit the `ComInterfaces` member of `classType`, which implements the COM interfaces that
    /// `comWitnessTables` say the class conforms to.
    ///
    /// Consider `class MyClass : IFoo { int value; }` where `IFoo` is a COM interface. The class
    /// is emitted as:
    ///
    ///     struct MyClass : SlangObjectHeader
    ///     {
    ///         struct ComInterfaces : public IFoo { ... };
    ///         ComInterfaces comInterfaces;
    ///         int value;
    ///     };
    ///
    /// A reference to the object points at its header, and a COM reference to it points at
    /// `comInterfaces`, which begins with the virtual table pointer that COM requires.
    void emitComInterfacesOfClass(
        IRClassDataType* classType,
        List<IRWitnessTable*> const& comWitnessTables);

    void emitStructDeclarationSeparator() { emitStructDeclarationSeparatorImpl(); }
    virtual void emitStructDeclarationSeparatorImpl();

    /// Emit type attributes that should appear after, e.g., a `struct` keyword
    void emitPostKeywordTypeAttributes(IRInst* inst) { emitPostKeywordTypeAttributesImpl(inst); }

    virtual void emitMemoryQualifiers(IRInst* /*varInst*/){};
    virtual void emitStructFieldAttributes(
        IRStructType* /* structType */,
        IRStructField* /* field */,
        bool /* allowOffsetLayout */){};
    void emitInterpolationModifiers(IRInst* varInst, IRType* valueType, IRVarLayout* layout);
    void emitMeshShaderModifiers(IRInst* varInst);
    virtual void emitPackOffsetModifier(
        IRInst* /*varInst*/,
        IRType* /*valueType*/,
        IRPackOffsetDecoration* /*decoration*/
    ){};


    /// Emit modifiers that should apply even for a declaration of an SSA temporary.
    virtual void emitTempModifiers(IRInst* temp);

    void emitVarModifiers(IRVarLayout* layout, IRInst* varDecl, IRType* varType);

    /// Emit the array brackets that go on the end of a declaration of the given type.
    void emitArrayBrackets(IRType* inType);

    void emitParameterGroup(IRGlobalParam* varDecl, IRUniformParameterGroupType* type);

    void emitVar(IRVar* varDecl);
    void emitDereferenceOperand(IRInst* inst, EmitOpInfo const& outerPrec);

    void emitGlobalVar(IRGlobalVar* varDecl);
    void emitGlobalParam(IRGlobalParam* varDecl);

    void emitGlobalInst(IRInst* inst);
    virtual void emitGlobalInstImpl(IRInst* inst);

    /// Schedule `inst` to be emitted at `requiredLevel` if it is a global instruction. The result
    /// is false when `inst` cannot be defined yet (see `ensureGlobalInst`).
    bool ensureInstOperand(
        ComputeEmitActionsContext* ctx,
        IRInst* inst,
        EmitAction::Level requiredLevel = EmitAction::Level::Definition);

    /// Schedule everything that the definition of `inst` needs. The result is false when one of
    /// those things cannot be defined yet (see `ensureGlobalInst`).
    bool ensureInstOperandsRec(ComputeEmitActionsContext* ctx, IRInst* inst);

    /// Schedule the global instruction `inst` to be emitted at `requiredLevel`, after everything
    /// it needs. The result is false when `requiredLevel` is a definition and the definition
    /// needs an instruction that is still being defined; nothing is scheduled for `inst` then.
    bool ensureGlobalInst(
        ComputeEmitActionsContext* ctx,
        IRInst* inst,
        EmitAction::Level requiredLevel);

    /// Schedule the definition of `inst`, a global instruction that no definition in progress
    /// depends on.
    void ensureGlobalInstDefinition(ComputeEmitActionsContext* ctx, IRInst* inst);

    /// Schedule the definition of `pointee`, the type that a pointer type points to. If the
    /// definition cannot be emitted yet, `pointee` is declared now and defined later.
    void ensurePointeeOfPointerType(ComputeEmitActionsContext* ctx, IRInst* pointee);

    /// Schedule a forward declaration of every struct and class that the spelling of `type`
    /// names.
    void ensureNamedTypesDeclared(ComputeEmitActionsContext* ctx, IRInst* type);

    /// Schedule the definition of every pointee whose definition was put off and can be emitted
    /// by now.
    void ensureDeferredPointees(ComputeEmitActionsContext* ctx);

    void emitForwardDeclaration(IRInst* inst);

    void computeEmitActions(IRModule* module, List<EmitAction>& ioActions);

    void executeEmitActions(List<EmitAction> const& actions);

    // Emits front matter, that occurs before the prelude
    // Doesn't emit generated function/types that's handled by emitPreModule
    void emitFrontMatter(TargetRequest* targetReq) { emitFrontMatterImpl(targetReq); }

    void emitPreModule() { emitPreModuleImpl(); }
    void emitModule(IRModule* module, DiagnosticSink* sink)
    {
        m_irModule = module;
        emitModuleImpl(module, sink);
    }

    void emitSimpleType(IRType* type);

    void emitVectorTypeName(IRType* elementType, IRIntegerValue elementCount)
    {
        emitVectorTypeNameImpl(elementType, elementCount);
    }

    void emitTextureOrTextureSamplerType(IRTextureTypeBase* type, char const* baseName)
    {
        emitTextureOrTextureSamplerTypeImpl(type, baseName);
    }

    void emitSubpassInputType(IRSubpassInputType* type) { emitSubpassInputTypeImpl(type); }

    virtual RefObject* getExtensionTracker() { return nullptr; }

    /// Gets a source language for a target for a target. Returns Unknown if not a known target
    static SourceLanguage getSourceLanguage(CodeGenTarget target);

    /// Gets the default type name for built in scalar types. Different impls may require something
    /// different. Returns an empty slice if not a built in type
    static UnownedStringSlice getDefaultBuiltinTypeName(IROp op);

    /// Finds the IRNumThreadsDecoration and gets the size from that or sets all
    /// dimensions to 1
    IRNumThreadsDecoration* getComputeThreadGroupSize(
        IRFunc* func,
        Int outNumThreads[kThreadGroupAxisCount]);

    /// Finds the IRNumThreadsDecoration and gets the size from that or sets all
    /// dimensions to 1. If specialization constants are used for an axis, their
    /// IDs is reported in non-negative entries of outSpecializationConstantIds.
    static IRNumThreadsDecoration* getComputeThreadGroupSize(
        IRFunc* func,
        Int outNumThreads[kThreadGroupAxisCount],
        Int outSpecializationConstantIds[kThreadGroupAxisCount]);

    /// Finds the IRWaveSizeDecoration and gets the size from that.
    static IRWaveSizeDecoration* getComputeWaveSize(IRFunc* func, Int* outWaveSize);

protected:
    virtual bool shouldEmitOnlyHeader() { return false; }
    virtual void emitGlobalParamDefaultVal(IRGlobalParam* inst) { SLANG_UNUSED(inst); }
    virtual void emitPostDeclarationAttributesForType(IRInst* type) { SLANG_UNUSED(type); }
    virtual String getTargetBuiltinVarName(IRInst* inst, IRTargetBuiltinVarName builtinName);
    virtual bool doesTargetSupportPtrTypes() { return false; }
    virtual bool isResourceTypeBindless(IRType* type)
    {
        SLANG_UNUSED(type);
        return false;
    }
    virtual void emitLayoutSemanticsImpl(
        IRInst* inst,
        char const* uniformSemanticSpelling,
        EmitLayoutSemanticOption layoutSemanticOption)
    {
        SLANG_UNUSED(inst);
        SLANG_UNUSED(uniformSemanticSpelling);
        SLANG_UNUSED(layoutSemanticOption);
    }
    virtual void emitParameterGroupImpl(
        IRGlobalParam* varDecl,
        IRUniformParameterGroupType* type) = 0;
    virtual void emitEntryPointAttributesImpl(
        IRFunc* irFunc,
        IREntryPointDecoration* entryPointDecor) = 0;

    virtual void emitImageFormatModifierImpl(IRInst* varDecl, IRType* varType)
    {
        SLANG_UNUSED(varDecl);
        SLANG_UNUSED(varType);
    }
    virtual void emitLayoutQualifiersImpl(IRVarLayout* layout) { SLANG_UNUSED(layout); }

    /// Emit front matter inserting prelude where appropriate
    virtual void emitFrontMatterImpl(TargetRequest* targetReq);
    /// Emit any declarations, and other material that is needed before the modules contents
    /// For example on targets that don't have built in vector/matrix support, this is where
    /// the appropriate generated declarations occur.
    virtual void emitPreModuleImpl();

    virtual void emitSimpleTypeAndDeclaratorImpl(IRType* type, DeclaratorInfo* declarator);
    void emitSimpleTypeAndDeclarator(IRType* type, DeclaratorInfo* declarator)
    {
        emitSimpleTypeAndDeclaratorImpl(type, declarator);
    };
    virtual void emitVarKeywordImpl(IRType* type, IRInst* varDecl);
    void emitVarKeyword(IRType* type, IRInst* varDecl) { emitVarKeywordImpl(type, varDecl); }

    virtual void beforeComputeEmitActions(IRModule* module) { SLANG_UNUSED(module); };

    virtual void emitRateQualifiersAndAddressSpaceImpl(IRRate* rate, AddressSpace addressSpace)
    {
        SLANG_UNUSED(rate);
        SLANG_UNUSED(addressSpace);
    }
    virtual void emitSemanticsPrefixImpl(IRInst* inst) { SLANG_UNUSED(inst); }
    virtual void emitSemanticsImpl(IRInst* inst, bool allowOffsetLayout)
    {
        SLANG_UNUSED(inst);
        SLANG_UNUSED(allowOffsetLayout);
    }
    virtual void emitSimpleFuncParamImpl(IRParam* param);
    virtual void emitSimpleFuncParamsImpl(IRFunc* func);
    virtual void emitInterpolationModifiersImpl(
        IRInst* varInst,
        IRType* valueType,
        IRVarLayout* layout)
    {
        SLANG_UNUSED(varInst);
        SLANG_UNUSED(valueType);
        SLANG_UNUSED(layout);
    }

    virtual void emitMeshShaderModifiersImpl(IRInst* varInst) { SLANG_UNUSED(varInst) }
    virtual void emitSimpleTypeImpl(IRType* type) = 0;
    virtual void emitVarDecorationsImpl(IRInst* varDecl) { SLANG_UNUSED(varDecl); }
    virtual void emitMatrixLayoutModifiersImpl(IRType* varType) { SLANG_UNUSED(varType); }
    virtual void emitTypeImpl(IRType* type, const StringSliceLoc* nameLoc);
    virtual void emitSimpleValueImpl(IRInst* inst);
    virtual void emitModuleImpl(IRModule* module, DiagnosticSink* sink);
    virtual void emitFuncHeaderImpl(IRFunc* func);
    virtual void emitSimpleFuncImpl(IRFunc* func);
    virtual void emitVarExpr(IRInst* inst, EmitOpInfo const& outerPrec);
    virtual void emitOperandImpl(IRInst* inst, EmitOpInfo const& outerPrec);
    virtual void emitParamTypeImpl(IRType* type, String const& name);
    virtual void emitParamTypeModifier(IRType* type) { SLANG_UNUSED(type); }
    virtual void emitIntrinsicCallExprImpl(
        IRCall* inst,
        UnownedStringSlice intrinsicDefinition,
        IRInst* intrinsicInst,
        EmitOpInfo const& inOuterPrec);
    virtual void emitFunctionPreambleImpl(IRInst* inst) { SLANG_UNUSED(inst); }
    virtual void emitLoopControlDecorationImpl(IRLoopControlDecoration* decl)
    {
        SLANG_UNUSED(decl);
    }

    /// Returns the target-language tokens emitted before the opening brace of an
    /// unconditional loop, without trailing whitespace.
    virtual char const* getUnconditionalLoopHeader() { return "for(;;)"; }

    /// Returns true if loops with a simple counter (see `tryMatchCountedLoop`) should be
    /// emitted as `for (<declaration of i> = init; ; i = i + step)` instead of an
    /// unconditional loop that updates the counter in its body. The rewrite relies only on
    /// what a C-like `for` does (the update clause runs at the end of every iteration and
    /// on `continue`), so it is valid on any C-like target; a target turns it on when its
    /// downstream compiler handles the `for` form better.
    virtual bool shouldEmitCountedLoopsAsFor() { return false; }

    virtual void emitIfDecorationsImpl(IRIfElse* ifInst) { SLANG_UNUSED(ifInst); }
    virtual void emitSwitchDecorationsImpl(IRSwitch* switchInst) { SLANG_UNUSED(switchInst); }
    virtual void emitSwitchCaseSelectorsImpl(const SwitchRegion::Case* currentCase, bool isDefault);

    /// Returns true if this target supports fall-through in switch statements.
    /// Targets like HLSL (FXC) and WGSL don't support fall-through.
    /// This is used by the restructure pass to decide whether to preserve fall-through.
    virtual bool supportsSwitchFallThrough() { return true; }

    /// Should the `break` that terminates a switch `case` — the one that merely exits the
    /// switch rather than breaking early — be emitted explicitly?
    ///
    /// Slang places such a break at the tail of every case. For most targets it must stay:
    /// either fall-through is legal (so the break is semantically required), or the downstream
    /// compiler requires it (FXC for HLSL SM 5.x errors on a case that lacks a terminating
    /// break). WGSL is the exception — its cases never fall through, so the trailing break is
    /// redundant, and older `naga` validators reject `break` outside a loop. WGSL therefore
    /// overrides this to omit only that terminating break; genuine early breaks inside a case
    /// are still emitted. Note this is distinct from supportsSwitchFallThrough(): HLSL/FXC also
    /// lacks fall-through yet still needs the break, so this cannot be derived from that.
    virtual bool shouldEmitSwitchCaseTerminatingBreak() { return true; }

    virtual void emitFuncDecorationImpl(IRDecoration* decoration) { SLANG_UNUSED(decoration); }
    virtual void emitLivenessImpl(IRInst* inst);

    virtual void emitFuncDecorationsImpl(IRFunc* func);

    // Only needed for glsl output with $ prefix intrinsics - so perhaps removable in the future
    virtual void emitTextureOrTextureSamplerTypeImpl(IRTextureTypeBase* type, char const* baseName)
    {
        SLANG_UNUSED(type);
        SLANG_UNUSED(baseName);
    }

    bool tryGetIntInfo(IRType* elementType, bool& isSigned, int& bitWidth);
    void emitVecNOrScalar(IRVectorType* vectorType, std::function<void()> func);
    virtual void emitBitfieldExtractImpl(IRInst* inst);
    virtual void emitBitfieldInsertImpl(IRInst* inst);

    virtual void emitSubpassInputTypeImpl(IRSubpassInputType* type) { SLANG_UNUSED(type); }

    // Again necessary for & prefix intrinsics. May be removable in the future
    virtual void emitVectorTypeNameImpl(IRType* elementType, IRIntegerValue elementCount) = 0;

    virtual void emitWitnessTable(IRWitnessTable* witnessTable);
    void emitComWitnessTable(IRWitnessTable* witnessTable);

    virtual void emitInterface(IRInterfaceType* interfaceType);
    virtual void emitRTTIObject(IRRTTIObject* rttiObject);

    virtual bool tryEmitGlobalParamImpl(IRGlobalParam* varDecl, IRType* varType)
    {
        SLANG_UNUSED(varDecl);
        SLANG_UNUSED(varType);
        return false;
    }
    virtual bool tryEmitInstExprImpl(IRInst* inst, const EmitOpInfo& inOuterPrec)
    {
        SLANG_UNUSED(inst);
        SLANG_UNUSED(inOuterPrec);
        return false;
    }
    virtual bool tryEmitInstStmtImpl(IRInst* inst)
    {
        SLANG_UNUSED(inst);
        return false;
    }

    void defaultEmitInstStmt(IRInst* inst);
    void emitInstStmt(IRInst* inst);

    virtual void emitPostKeywordTypeAttributesImpl(IRInst* inst) { SLANG_UNUSED(inst); }

    void _emitFuncTypeDeclaration(IRFuncType* type, IRAttributedType* attributes);

    virtual void _emitType(IRType* type, DeclaratorInfo* declarator);
    void _emitInst(IRInst* inst);

    virtual void _emitPrefixTypeAttr(IRAttr* attr);
    virtual void _emitPostfixTypeAttr(IRAttr* attr);

    // Emit the argument list (including paranthesis) in a `CallInst`
    void _emitCallArgList(IRCall* call, int startingOperandIndex = 1);
    virtual void emitCallArg(IRInst* arg);

    virtual void emitRequireExtension(IRRequireTargetExtension* inst) { SLANG_UNUSED(inst); }

    String _generateUniqueName(const UnownedStringSlice& slice);

    // Sort witnessTable entries according to the order defined in the witnessed interface type.
    List<IRWitnessTableEntry*> getSortedWitnessTableEntries(IRWitnessTable* witnessTable);

    // Special handling for swizzleStore call, save the right-handside vector to a temporary
    // variable first, then assign the corresponding elements to the left-handside vector one by
    // one.
    void _emitSwizzleStorePerElement(IRInst* inst);

    String _emitLiteralOneWithType(int bitWidth);


    virtual void ensurePrelude(const char* preludeText);

    CodeGenContext* m_codeGenContext = nullptr;
    IRModule* m_irModule = nullptr;

    // The stage for which we are emitting code.
    //
    // TODO: We should support emitting code that includes multiple
    // entry points for different stages, but this value is used
    // in some very specific cases to determine how a construct
    // should map to GLSL.
    //
    Stage m_entryPointStage = Stage::Unknown;

    // The target language we want to generate code for
    CodeGenTarget m_target;

    // Source language (based on the more nuanced m_target)
    SourceLanguage m_sourceLanguage;

    // Where source is written to
    SourceWriter* m_writer;

    UInt m_uniqueIDCounter = 1;
    Dictionary<IRInst*, UInt> m_mapIRValueToID;

    // Memoised doesCalleeHaveSideEffect: emit does not change callees' associations, and without
    // the cache every fold query walks the callee's whole use list (quadratic in call sites).
    Dictionary<IRInst*, bool> m_calleeSideEffectCache;

    HashSet<String> m_irDeclsVisited;

    HashSet<String> m_irTupleTypes;

    // The "effective" profile that is being used to emit code,
    // combining information from the target and entry point.
    Profile m_effectiveProfile;

    // Map a string name to the number of times we have seen this
    // name used so far during code emission.
    Dictionary<String, UInt> m_uniqueNameCounters;

    // Map an IR instruction to the name that we've decided
    // to use for it when emitting code.
    Dictionary<IRInst*, String> m_mapInstToName;

    OrderedHashSet<IRStringLit*> m_requiredPreludes;

    Dictionary<const char*, IRStringLit*> m_builtinPreludes;

    Dictionary<IRInst*, bool>* m_foldSafetyCache = nullptr;

    // For the function being emitted (filled by `findCountedLoops` in `emitFunctionBody`):
    // the loops that get a counted `for` header, and the instructions that are not emitted
    // where they are because such a header takes their place (the counter's declaration,
    // its two stores, and the update's value and load when nothing else uses them).
    Dictionary<IRLoop*, CountedLoop> m_countedLoops;
    HashSet<IRInst*> m_instsSubsumedByLoopHeader;

    bool isSafeToFoldIntoUseSitesUncached(IRInst* inst);

    // Rename entry point if target doesn't allow the name (e.g., 'main')
    virtual String maybeMakeEntryPointNameValid(String name, DiagnosticSink* sink);

    // Indicates if we are emiting for Optix cooperative vector.
    bool isOptixCoopVec = false;

    // Set of diagnostic IDs that have already been reported to prevent duplicates
    HashSet<int> m_reportedDiagnosticIds;

    // Set of diagnostic keys (ID + all parameters) that have already been reported to prevent
    // duplicates
    HashSet<String> m_reportedDiagnosticKeys;
};

/// Return whether the declaration and definition of `func` are wrapped in `extern "C" { ... }`,
/// which is the case when it has an `ExternCDecoration`.
bool shouldWrapInExternCBlock(IRFunc* func);

} // namespace Slang
#endif
