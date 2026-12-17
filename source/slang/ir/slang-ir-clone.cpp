// slang-ir-clone.cpp
#include "slang-ir-clone.h"

#include "core/slang-crypto.h"
#include "slang-ir-insts.h"
#include "slang-ir-util.h"
#include "slang-ir.h"
#include "slang/slang-mangle.h"


namespace Slang
{

IRInst* lookUp(IRCloneEnv* env, IRInst* oldVal)
{
    for (auto ee = env; ee; ee = ee->parent)
    {
        IRInst* newVal = nullptr;
        if (ee->mapOldValToNew.tryGetValue(oldVal, newVal))
            return newVal;
    }
    return nullptr;
}

IRInst* findCloneForOperand(IRCloneEnv* env, IRInst* oldOperand)
{
    if (!oldOperand)
        return nullptr;

    // If there is a registered replacement for
    // the existing operand, then use it.
    //
    if (IRInst* newVal = lookUp(env, oldOperand))
        return newVal;

    // Otherwise, we assume that the caller wants
    // to default to using existing values wherever
    // an explicit replacement hasn't been registered.
    //
    // This is, notably, the right default whenever
    // `oldOperand` is a global value or constant
    // and our cloned code will sit in the same
    // module as the original.
    //
    // TODO: We could make this a customization point
    // down the road, if we ever had a case where
    // we want to clone things with a different policy.
    //
    return oldOperand;
}

// Clone the declaration scopes owned by a function before specializing its body.
// Consider `void f(IFoo value) { { int local = value.get(); } }` specialized for
// two concrete implementations of IFoo. Each copy needs its own DebugFunction,
// and `local` must refer to a lexical block parented to that same copy. Otherwise
// both executable functions would name the same debug definition and share their
// local declaration scopes. Follow only lexical parent edges; the normal
// clone environment then remaps scope operands and decorations in the body.
static void cloneDebugScopesForFunc(IRCloneEnv* cloneEnv, IRBuilder* builder, IRFunc* oldFunc)
{
    auto decoration = oldFunc->findDecoration<IRDebugFuncDecoration>();
    if (!decoration || lookUp(cloneEnv, decoration->getDebugFunc()))
        return;

    // Start with the function's debug metadata, not the executable IRFunc. The scopes
    // are siblings of that function, so cloning its children would not copy them.
    List<IRInst*> scopes;
    scopes.add(decoration->getDebugFunc());
    while (scopes.getCount())
    {
        auto scope = scopes.getLast();
        scopes.removeLast();
        SLANG_ASSERT(!lookUp(cloneEnv, scope));
        // Record the parent clone before visiting its lexical children. Their parent
        // operands, and later the function body's scope operands, use this mapping.
        cloneInst(cloneEnv, builder, scope);
        // A nested lexical block refers to this scope through its parent operand.
        // Follow those uses to discover children, leaving variables and scope markers
        // to the ordinary function-body clone instead of traversing all users.
        for (auto use = scope->firstUse; use; use = use->nextUse)
        {
            if (auto lexicalBlock = as<IRDebugLexicalBlock>(use->getUser()))
            {
                if (lexicalBlock->getParentScope() == scope)
                    scopes.add(lexicalBlock);
            }
        }
    }
}

IRInst* cloneInstAndOperands(IRCloneEnv* env, IRBuilder* builder, IRInst* oldInst)
{
    SLANG_ASSERT(env);
    SLANG_ASSERT(builder);
    SLANG_ASSERT(oldInst);

#if SLANG_ENABLE_IR_BREAK_ALLOC
    _debugSetInstBeingCloned(oldInst->_debugUID);
    SLANG_DEFER(_debugResetInstBeingCloned());
#endif
    // We start by mapping the type of the orignal instruction
    // to its replacement value, if any.
    //
    auto oldType = oldInst->getFullType();
    auto newType = (IRType*)findCloneForOperand(env, oldType);

    // Pointer literals need to be handled separately, as they carry other data
    // than just the operands.
    if (oldInst->getOp() == kIROp_PtrLit)
    {
        auto oldPtr = as<IRPtrLit>(oldInst);
        return builder->getPtrValue(newType, oldPtr->value.ptrVal);
    }

    // This logic will not handle any instructions
    // with special-case data attached, but that only
    // applies to `IRConstant`s at this point, and those
    // should only appear at the global scope rather than
    // in function bodies.
    //
    // TODO: It would be easy enough to extend this logic
    // to handle constants gracefully, if it ever comes up.
    //
    SLANG_ASSERT(!as<IRConstant>(oldInst));

    // Next we will iterate over the operands of `oldInst`
    // to find their replacements and install them as
    // the operands of `newInst`.
    //
    UInt operandCount = oldInst->getOperandCount();

    ShortList<IRInst*> newOperands;
    newOperands.setCount(operandCount);
    for (UInt ii = 0; ii < operandCount; ++ii)
    {
        auto oldOperand = oldInst->getOperand(ii);
        auto newOperand = findCloneForOperand(env, oldOperand);

        newOperands[ii] = newOperand;
    }

    if (shouldHaveSpecConstRate(
            oldInst->getOp(),
            newType,
            operandCount,
            newOperands.getArrayView().getBuffer()))
        newType = ensureSpecConstRate(builder, newType);

    // Finally we create the inst with the updated operands.
    auto newInst = builder->emitIntrinsicInst(
        newType,
        oldInst->getOp(),
        operandCount,
        newOperands.getArrayView().getBuffer());

    newInst->sourceLoc = oldInst->sourceLoc;

    return newInst;
}

// Append `text` to `digestBuilder` with its length in front, so that two strings appended one
// after the other cannot be read as a different pair of strings.
static void appendDelimitedString(DigestBuilder<SHA1>& digestBuilder, UnownedStringSlice text)
{
    digestBuilder.append(text.getLength());
    digestBuilder.append(text);
}

// Return a digest that describes `inst`, which is an argument of a `specialize` or an instruction
// that such an argument is built from. `knownDigests` holds the result for each instruction that
// was described before.
static SHA1::Digest getSpecializationArgDigest(
    Dictionary<IRInst*, SHA1::Digest>& knownDigests,
    IRInst* inst)
{
    SHA1::Digest digest;
    if (knownDigests.tryGetValue(inst, digest))
        return digest;

    // We start each form with its own tag and put the length of a string in front of it, so that
    // two different lists of fields give different bytes.
    enum class Form : uint8_t
    {
        None,
        Declaration,
        Constant,
        Structural,
        Unnamed,
    };

    DigestBuilder<SHA1> digestBuilder;
    if (!inst)
    {
        digestBuilder.append(Form::None);
    }
    else if (auto linkage = inst->findDecoration<IRLinkageDecoration>())
    {
        // The mangled name of a declaration includes its module, so it identifies the declaration
        // in the whole program. The result of an earlier specialization is such a declaration too.
        digestBuilder.append(Form::Declaration);
        appendDelimitedString(digestBuilder, linkage->getMangledName());
    }
    else if (auto constant = as<IRConstant>(inst))
    {
        digestBuilder.append(Form::Constant);
        appendDelimitedString(digestBuilder, UnownedStringSlice(getIROpInfo(inst->getOp()).name));
        switch (constant->getOp())
        {
        case kIROp_BoolLit:
        case kIROp_IntLit:
        case kIROp_FloatLit:
            // The three kinds of literal store their value in the same 64 bits.
            SLANG_COMPILE_TIME_ASSERT(sizeof(IRFloatingPointValue) == sizeof(IRIntegerValue));
            digestBuilder.append(constant->value.intVal);
            break;
        case kIROp_PtrLit:
            digestBuilder.append(uint64_t(uintptr_t(constant->value.ptrVal)));
            break;
        case kIROp_BlobLit:
        case kIROp_StringLit:
            appendDelimitedString(digestBuilder, constant->getStringSlice());
            break;
        case kIROp_VoidLit:
            break;
        default:
            SLANG_UNEXPECTED("unhandled constant in a specialization argument");
        }
        digestBuilder.append(getSpecializationArgDigest(knownDigests, constant->getFullType()));
    }
    else if (getIROpInfo(inst->getOp()).isHoistable())
    {
        // The IR keeps one instruction for each combination of a hoistable opcode, a type and a
        // list of operands, so these three are the identity of a type such as `Ptr<S>`, `S[2]` or
        // a tuple. The type and each operand go in as a digest of their own, so an instruction
        // that several operands share, such as `T` in `Tuple<T, T>`, is described once.
        digestBuilder.append(Form::Structural);
        appendDelimitedString(digestBuilder, UnownedStringSlice(getIROpInfo(inst->getOp()).name));
        digestBuilder.append(getSpecializationArgDigest(knownDigests, inst->getFullType()));
        for (UInt i = 0; i < inst->getOperandCount(); ++i)
            digestBuilder.append(getSpecializationArgDigest(knownDigests, inst->getOperand(i)));
    }
    else
    {
        // Any other instruction has no identity that holds across modules, so we describe it with
        // its opcode and name hint, and two such instructions with one name hint get one digest.
        // The instruction is a parameter or a local value when a `specialize` is cloned before its
        // arguments are known, in which case specializing that clone replaces the name. It can
        // also be a function or struct that a pass such as automatic differentiation made without
        // a linkage name.
        digestBuilder.append(Form::Unnamed);
        appendDelimitedString(digestBuilder, UnownedStringSlice(getIROpInfo(inst->getOp()).name));
        if (auto nameHint = inst->findDecoration<IRNameHintDecoration>())
            appendDelimitedString(digestBuilder, nameHint->getName());
    }

    digest = digestBuilder.finalize();
    knownDigests.add(inst, digest);
    return digest;
}

// Append to `strBuilder` a digest of the arguments of `specInst`, which is the part of the linkage
// name of a specialization that follows the name of the generic.
static void getSpecializedLinkageName(StringBuilder& strBuilder, IRSpecialize* specInst)
{
    Dictionary<IRInst*, SHA1::Digest> knownDigests;
    DigestBuilder<SHA1> digestBuilder;
    for (UInt i = 0; i < specInst->getArgCount(); ++i)
        digestBuilder.append(getSpecializationArgDigest(knownDigests, specInst->getArg(i)));

    strBuilder.append(digestBuilder.finalize().toString());
}

// Copy the linkage decoration of oldInst (if present) and specialize it for target.
static void specializeLinkageDecoration(IRInst* target, IRSpecialize* oldInst, IRBuilder* builder)
{
    auto gen = as<IRGeneric>(oldInst->getBase());
    if (gen)
    {
        IRSpecialize* specializationProvider = oldInst;
        if (auto targetAsSpec = as<IRSpecialize>(target))
            specializationProvider = targetAsSpec;

        if (auto identity = gen->findDecoration<IRRuntimeTypeIdentityDecoration>())
        {
            List<IRInst*> operands;
            for (UInt i = 0; i < identity->getOperandCount(); ++i)
                operands.add(identity->getOperand(i));
            operands.add(
                builder->getIntValue(builder->getIntType(), specializationProvider->getArgCount()));
            for (UInt i = 0; i < specializationProvider->getArgCount(); ++i)
                operands.add(specializationProvider->getArg(i));
            // A type has exactly one runtime identity, and the specialized identity built here
            // supersedes every identity the target arrived with. The target can carry more than
            // one: the clone of the generic's body keeps the unspecialized identity, and when the
            // specialize instruction being cloned was itself produced by specializing an enclosing
            // generic, its own identity is cloned onto the target as well. Consider the lambda in
            // `interface IFoo { int f() { let g = () => this.getVal(); return g(); } }`: its
            // closure struct is a generic over `This`, and specializing `f` for `Impl` first yields
            // `specialize(closure, Impl, ...)` with an identity before that is specialized in turn.
            while (auto previous = target->findDecoration<IRRuntimeTypeIdentityDecoration>())
                previous->removeAndDeallocate();
            builder->addDecoration(
                target,
                kIROp_RuntimeTypeIdentityDecoration,
                operands.getBuffer(),
                operands.getCount());
        }

        auto genLinkage = gen->findDecoration<IRLinkageDecoration>();
        if (genLinkage)
        {
            bool isExport = as<IRExportDecoration>(genLinkage);
            StringBuilder sb;
            sb.append(genLinkage->getMangledName());
            sb.append("G");
            // The concrete identity encoder names a specialization whose arguments all have a
            // runtime identity. Any other specialization, such as one with an unresolved witness,
            // gets the digest of its arguments, which is never used as a runtime type identity.
            String specLinkName;
            if (getSpecializationArgumentIdentity(specializationProvider, specLinkName))
                sb.append(specLinkName);
            else
                getSpecializedLinkageName(sb, specializationProvider);

            if (auto previousLinkage = target->findDecoration<IRLinkageDecoration>())
            {
                // Overwrite the previous linkage decoration, since it was not specialized
                previousLinkage->setOperand(0, builder->getStringValue(sb.getUnownedSlice()));
            }
            else
            {
                if (isExport)
                {
                    builder->addExportDecoration(target, sb.getUnownedSlice());
                }
                else
                {
                    builder->addImportDecoration(target, sb.getUnownedSlice());
                }
            }
        }
    }
}

// The complexity of the second phase of cloning (the
// one that deals with decorations and children) comes
// from the fact that it needs to sequence the two phases
// of cloning for any child instructions. We will do this
// by performing the first phase of cloning, and building
// up a list of children that require the second phase of processing.
// Each entry in that list will be a pair of an old instruction
// and its new clone.
//
struct IRCloningOldNewPair
{
    IRInst* oldInst;
    IRInst* newInst;
};

// We will use an internal variant of `cloneInstDecorationsAndChildren`
// that modifies the provided `env` as it goes as the main
// workhorse, since we need to make sure that instructions in
// earlier blocks are visible to those in other, later, blocks
// when cloning a function, so that strict scoping along the
// lines of the nesting of instructions isn't sufficient.
//
static void _cloneInstDecorationsAndChildren(
    IRCloneEnv* env,
    IRModule* module,
    IRInst* oldInst,
    IRInst* newInst)
{
    SLANG_ASSERT(env);
    SLANG_ASSERT(oldInst);
    SLANG_ASSERT(newInst);

    // We will set up an IR builder that inserts
    // into the new parent instruction.
    //
    IRBuilder builderStorage(module);
    auto builder = &builderStorage;
    if (auto oldFunc = as<IRFunc>(oldInst))
    {
        // A function copy owns its declaration scopes. Cloning an enclosing generic
        // or module already maps those siblings, so reuse that mapping when present.
        // Otherwise seed the private scope tree before cloning any body decorations.
        builder->setInsertBefore(newInst);
        cloneDebugScopesForFunc(env, builder, oldFunc);
    }
    builder->setInsertInto(newInst);

    // If `newInst` already has non-decoration children, we want to
    // insert the new children between the existing decoration and non-decoration children
    // so that we maintain the invariant that all decorations are defined before non-decorations.
    if (auto firstChild = newInst->getFirstChild())
    {
        builder->setInsertBefore(firstChild);
    }

    // When applying the first phase of cloning to
    // children, we will keep track of those that
    // require the second phase.
    //
    List<IRCloningOldNewPair> pairs;
    ShortList<IRCloningOldNewPair> paramPairs;

    for (auto oldChild : oldInst->getDecorationsAndChildren())
    {
        // As a very subtle special case, if one of the children
        // of our `oldInst` already has a registered replacement,
        // then we don't want to clone it (not least because
        // the `Dictionary::Add` method would give us an error
        // when we try to insert a new value for the same key).
        //
        // This arises for entries in `mapOldValToNew` that were
        // seeded before cloning begain (e.g., function
        // parameters that are to be replaced).
        //
        if (lookUp(env, oldChild))
            continue;

        // When dedup returns a pre-existing instruction (e.g. a hoistable inst),
        // cloning NameHintDecorations onto it again would cause unbounded
        // accumulation across repeated generic-specialization passes.
        if (as<IRNameHintDecoration>(oldChild) && newInst->findDecoration<IRNameHintDecoration>())
            continue;

        // Now we can perform the first phase of cloning
        // on the child, and register it in our map from
        // old to new values.
        //
        IRInst* newChild = nullptr;
        if (oldChild->getOp() == kIROp_Param)
        {
            // For parameters, don't clone its type just yet, since
            // the type might be a forward reference to things defined
            // later in the block that we haven't cloned and registered yet.
            newChild = builder->emitParam(nullptr);
            paramPairs.add({oldChild, newChild});
        }
        else
        {
            newChild = cloneInstAndOperands(env, builder, oldChild);
        }
        env->mapOldValToNew.add(oldChild, newChild);

        // If and only if the old child had decorations
        // or children, we will register it into our
        // list for processing in the second phase.
        //
        if (oldChild->getFirstDecorationOrChild())
        {
            pairs.add({oldChild, newChild});
        }
    }

    // Once we have done first-phase processing for
    // all child instructions, we scan through those
    // in the list that required second-phase processing,
    // and clone their decorations and/or children recursively.
    //
    for (auto pair : pairs)
    {
        auto oldChild = pair.oldInst;
        auto newChild = pair.newInst;

        _cloneInstDecorationsAndChildren(env, module, oldChild, newChild);
    }

    // For params, we can now clone their types since we have done cloning the entire block.
    for (auto pair : paramPairs)
    {
        auto oldParam = pair.oldInst;
        auto newParam = pair.newInst;

        auto oldType = oldParam->getFullType();
        auto newType = (IRType*)findCloneForOperand(env, oldType);
        newParam->setFullType(newType);
        newParam->sourceLoc = oldParam->sourceLoc;
    }

    if (auto oldAsSpec = as<IRSpecialize>(oldInst))
    {
        specializeLinkageDecoration(newInst, oldAsSpec, builder);
    }
}

// The public version of `cloneInstDecorationsAndChildren` is then
// just a wrapper over the internal one that sets up a temporary
// environment to use for the cloning process when `env->squashChildrenMapping` is false (default),
// so that we do not leave any lasting changes in the user-provided `env` unless the caller
// explicitly asks for it.
//
void cloneInstDecorationsAndChildren(
    IRCloneEnv* env,
    IRModule* module,
    IRInst* oldInst,
    IRInst* newInst)
{
    SLANG_ASSERT(module);
    SLANG_ASSERT(oldInst);
    SLANG_ASSERT(newInst);

    IRCloneEnv* subEnv = nullptr;
    IRCloneEnv subEnvStorage;
    if (env->squashChildrenMapping)
    {
        subEnv = env;
    }
    else
    {
        subEnv = &subEnvStorage;
        subEnv->parent = env;
    }
    _cloneInstDecorationsAndChildren(subEnv, module, oldInst, newInst);
}

/// Return whether the decorations and children of `oldInst` should be cloned onto `newInst`,
/// the result of `cloneInstAndOperands` for `oldInst`.
///
/// We skip that second phase in two cases where `newInst` is not a fresh, empty clone. First,
/// cloning a hoistable inst can return `oldInst` itself, and cloning its decorations onto itself
/// would never terminate. Second, `cloneInstAndOperands` can return a *different*, pre-existing
/// hoistable inst via global value numbering (e.g. two witness tables with the same
/// op/type/operands but different entries, since entries aren't part of the dedup key). That inst
/// is already fully populated, so grafting the children of `oldInst` onto it would add a
/// duplicate, unrelated entry instead of merging anything. A freshly created hoistable inst is
/// empty until its second phase runs, so one that already has decorations or children must be a
/// pre-existing dedup hit.
///
static bool shouldCloneDecorationsAndChildren(IRInst* oldInst, IRInst* newInst)
{
    if (newInst == oldInst)
        return false;
    if (getIROpInfo(newInst->getOp()).isHoistable() && newInst->getFirstDecorationOrChild())
        return false;
    return true;
}

// The convenience function `cloneInst` just sequences the
// operations that have already been defined.
//
IRInst* cloneInst(IRCloneEnv* env, IRBuilder* builder, IRInst* oldInst)
{
    SLANG_ASSERT(env);
    SLANG_ASSERT(builder);
    SLANG_ASSERT(oldInst);

    IRInst* newInst = nullptr;
    if (env->mapOldValToNew.tryGetValue(oldInst, newInst))
    {
        // In this case, somebody is trying to clone an
        // instruction that already had been cloned
        // (e.g., trying to clone a `param` in a function
        // body that had already been mapped to a specialization)
        // so we will make the operation safer and more
        // convenient by just returning the registered value.
        //
        // TODO: There might be cases where the client doesn't
        // want this convenience feature (because it could
        // accidentally mask a bug), so we should consider
        // having two versions of `cloneInst()` with one
        // explicitly not including this feature.
        //
        return newInst;
    }

    newInst = cloneInstAndOperands(env, builder, oldInst);

    env->mapOldValToNew.add(oldInst, newInst);

    if (shouldCloneDecorationsAndChildren(oldInst, newInst))
        cloneInstDecorationsAndChildren(env, builder->getModule(), oldInst, newInst);

    return newInst;
}

void cloneSiblingInsts(
    IRCloneEnv* env,
    IRBuilder* builder,
    ArrayView<IRInst*> oldInsts,
    List<IRInst*>& outNewInsts)
{
    SLANG_ASSERT(env);
    SLANG_ASSERT(builder);

    // The first phase clones each instruction with its operands and registers it, so that every
    // sibling has a replacement before any decoration refers to it.
    List<IRCloningOldNewPair> pairs;
    for (auto oldInst : oldInsts)
    {
        SLANG_ASSERT(oldInst);

        IRInst* newInst = nullptr;
        if (!env->mapOldValToNew.tryGetValue(oldInst, newInst))
        {
            newInst = cloneInstAndOperands(env, builder, oldInst);
            env->mapOldValToNew.add(oldInst, newInst);
            pairs.add({oldInst, newInst});
        }
        outNewInsts.add(newInst);
    }

    // The second phase clones decorations and children. We check whether `newInst` is still a
    // fresh clone here rather than in the first phase, so that when two siblings deduplicate to
    // the same hoistable inst, only the first one populates it, exactly as sequential calls to
    // `cloneInst` would.
    for (auto pair : pairs)
    {
        if (shouldCloneDecorationsAndChildren(pair.oldInst, pair.newInst))
            cloneInstDecorationsAndChildren(env, builder->getModule(), pair.oldInst, pair.newInst);
    }
}

void cloneDecoration(
    IRCloneEnv* cloneEnv,
    IRDecoration* oldDecoration,
    IRInst* newParent,
    IRModule* module)
{
    IRBuilder builder(module);

    if (auto first = newParent->getFirstDecorationOrChild())
        builder.setInsertBefore(first);
    else
        builder.setInsertInto(newParent);

    IRCloneEnv env;
    env.parent = cloneEnv;
    cloneInst(&env, &builder, oldDecoration);
}

void cloneDecoration(IRDecoration* oldDecoration, IRInst* newParent)
{
    cloneDecoration(nullptr, oldDecoration, newParent, newParent->getModule());
}

bool IRSimpleSpecializationKey::operator==(IRSimpleSpecializationKey const& other) const
{
    auto valCount = vals.getCount();
    if (valCount != other.vals.getCount())
        return false;
    for (Index ii = 0; ii < valCount; ++ii)
    {
        if (vals[ii] != other.vals[ii])
            return false;
    }
    return true;
}

HashCode IRSimpleSpecializationKey::getHashCode() const
{
    auto valCount = vals.getCount();
    HashCode hash = Slang::getHashCode(valCount);
    for (Index ii = 0; ii < valCount; ++ii)
    {
        hash = combineHash(hash, Slang::getHashCode(vals[ii]));
    }
    return hash;
}


} // namespace Slang
