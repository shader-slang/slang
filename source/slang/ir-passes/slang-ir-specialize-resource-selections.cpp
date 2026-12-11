#include "slang-ir-specialize-resource-selections.h"

#include "slang-ir-resource-selection-diagnostics.h"
#include "slang/ir/slang-ir-clone.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"
#include "slang/slang-code-gen.h"
#include "slang/slang-target-program.h"
#include "slang/slang-target.h"

namespace Slang
{
// An instruction that conditionally computes a resource value, such as a `select` instruction,
// is valid in Slang IR. Several compilation targets, particularly Vulkan SPIR-V, cannot directly
// represent all such instructions. For example, eliminating a resource-valued block parameter
// can require a local texture or sampler variable, which Khronos targets cannot represent.
// Memory-backed resources such as storage buffers and constant buffers lower to SPIR-V pointers,
// so a selection between them would be a variable pointer. Selecting between two different
// storage buffers needs the `VariablePointers` capability, because
// `VariablePointersStorageBuffer` only allows a selected pointer to stay within one buffer, and a
// pointer into the `Uniform` storage class cannot be selected at all. We therefore treat every
// resource type the same way.
//
// This file implements `specializeResourceSelections`, a pass that attempts to eliminate
// instructions that conditionally compute resources by moving the conditional computation to:
//
// - An index into a resource array or descriptor heap, allowing one resource access afterward.
// - A branch around each of several resource-using operations, each using a concrete resource,
//   allowing only their non-resource results to be merged afterward.
//
// Consider this example:
//
//     Texture2D<float4> textures[8];
//     Texture2D<float4> other;
//     SamplerState sampler;
//     float4 f(bool useArray, uint i, float2 uv)
//     {
//         Texture2D<float4> t = useArray ? textures[i] : other;
//         return t.SampleLevel(sampler, uv, 0);
//     }
//
// We introduce the term *reconstruction recipe* for a description of how to materialize one of
// the possible resource values. A recipe records fixed inputs, such as the array `textures`,
// and how to use them. Inputs computed during shader execution, such as `i`, are supplied
// separately as *payload values*. The recipe records the types of those inputs so that the
// compiler can carry a payload for each possible recipe through the program's control flow.
// Payloads contain ordinary values, such as integer indices or vector coordinates, whose types
// the target can store without needing resource storage.
//
// For `t` above, one recipe indexes `textures` and needs the index `i` as its payload. A second
// recipe refers directly to `other` and needs no payload. Instead of computing a selected
// texture, we compute a *selector* that identifies the chosen recipe and carry the corresponding
// payload values. At the `SampleLevel` operation, we branch on that selector, materialize the
// resource for the chosen recipe, and perform the sample. Only the ordinary `float4` result
// crosses the merge. We neither access an unselected resource nor move the sample before its
// coordinates have been computed.
//
// As another example, consider this alternative input function:
//
//     Texture2D<float4> textures[8];
//     SamplerState sampler;
//     float4 f(bool useFirst, uint i, uint j, float2 uv)
//     {
//         Texture2D<float4> t = useFirst ? textures[i] : textures[j];
//         return t.SampleLevel(sampler, uv, 0);
//     }
//
// Both possible values of `t` can use one recipe: index `textures` using the supplied payload.
// We select `i` or `j` as that payload, then access `textures[useFirst ? i : j]` and sample it
// without introducing a branch around the sample. We call this case the *same-array optimization*.
// A descriptor-heap load can use the same approach: the heap declaration is fixed, and we select
// the descriptor index to supply as payload.
//
// We call an instruction that constructs a resource value or an address into its contents a
// *resource constructor*. Examples include array access, descriptor-heap loading, and combining
// a texture with a sampler. The recipe for such a combination contains separate child recipes
// for the texture and sampler. A resource or array that is already available at the eventual
// operation, such as a global shader parameter or a resource-valued function parameter, is a
// *root*: its recipe refers to that existing IR value directly. A precombined texture/sampler
// binding is a root too; we do not invent separately addressable bindings for its components.
// An undefined resource value, such as a read of a local texture variable that was never written,
// is also a root. Before discovering any graph, `mergeUndefinedResources` replaces the undefined
// resources of each type in a function with one value in the entry block, so that the value is
// available at every reconstruction, and a merge of undefined values is not a choice to dispatch
// on.
//
// A *terminal consumer* is an instruction that uses a resource or resource-backed address and
// produces an ordinary result, or only a side effect. Samples, memory operations, and calls
// returning ordinary values are examples. A resource constructor is not a terminal consumer:
// we follow its result to the operation that will use the constructed value. In particular,
// combined texture/sampler construction must be followed through to the sample operation.
//
// SSA construction represents conditional resource computations as `IRSelect` instructions or
// non-entry block parameters whose incoming branch arguments supply the possible resource values.
// We call the connected set of those instructions, their resource constructors, and roots a
// *selection graph*. We follow incoming dependencies and the uses of values that will be replaced,
// so shared resource computations are rewritten together. Roots remain available and can be inputs
// to separate graphs. A loop can introduce cycles through block parameters in a graph.
//
// Resource values are often chosen together. Consider this example:
//
//     Texture2D<float4> firstTexture, secondTexture;
//     SamplerState firstSampler, secondSampler;
//     float4 sampleBoth(Texture2D<float4> t, SamplerState s, float2 uv);
//     float4 f(bool useFirst, float2 uv)
//     {
//         Texture2D<float4> t;
//         SamplerState s;
//         if (useFirst) { t = firstTexture; s = firstSampler; }
//         else { t = secondTexture; s = secondSampler; }
//         return sampleBoth(t, s, uv);
//     }
//
// SSA construction gives the block after the `if` one parameter for `t` and one for `s`. Each has
// two recipes, but only two of the four combinations can occur, because the predecessor that ran
// decides both parameters. We call such a run-time decision a *choice*, and each combination of
// recipes that it can give to the values it decides a *joint alternative*. Here the two
// parameters share a choice, so one selector tells us which pair to pass. The call has two
// copies under one branch. Every select or constructor with several recipes has a choice of
// its own, derived from the choices of its operands.
//
// We give selects and constructors a choice, and do not keep a separate selector for every value,
// because a constructor has to know which combinations of its operands occur. Writing
// `t.SampleLevel(s, uv, 0)` in place of the call above reaches this pass as a sample of
// `makeCombinedTextureSampler(t, s)`. That constructor has four recipes, one per combination of
// the recipes of `t` and `s`, and two alternatives, which it takes from the choice of `t` and `s`.
//
// Parameters supplied by different choices on one edge get separate selectors. A group whose
// choice feeds back into itself also gets one selector per member: a loop that permutes
// textures can reach every ordering even when each texture needs only a few selector values.
// For acyclic groups we retain every tuple supplied by the incoming choices. For each choice,
// we group alternatives that give the operation the same resource arguments into one arm.
// We copy the operation once per combination of arms from distinct choices. Four independent
// two-way choices can therefore produce sixteen calls even when they use the same two resources.
//
// A value keeps two descriptions of what it can be. Its recipes are every construction it could
// have if its dependencies were chosen independently; they fix the layout of its payload state
// and are computed first, by a fixed point that needs no knowledge of choices. The alternatives
// of its choice are the recipes that can occur together with those of the other values of the
// choice. The recipes can be a superset, for example for a combined texture-sampler whose two
// parts one `if` assigned. The payload state of a recipe that cannot occur is never read.
//
// The implementation has five phases: discover a selection graph, determine its finite recipe
// alternatives and validate the constructions needed by its consumers, group its values into
// choices and determine their joint alternatives, replace resource-valued state with ordinary
// selectors and payloads, and rewrite terminal consumers. Selects and block parameters belong to
// the selection graph, not the recipes. We can therefore represent a loop with ordinary state
// instead of recursively expanding a resource expression. Replacement block parameters exist
// before we construct any back-edge argument. A choice between two alternatives can use Boolean
// state and an `if`/`else`; larger sets use integer state and a `switch`.
//
// Graph discovery avoids revisiting shared values, and recipe interning shares repeated
// construction descriptions. Neither limits combinations of independent resource choices.
// We enumerate a constructor's child-recipe combinations during analysis and again when building
// its payloads, and the combinations of its operands' choices when building its selector.
// `emitConsumer` separately enumerates the combinations of arms for the operation.
//
// This pass consumes late target IR. `stripAutoDiffDecorations`, also called by
// `finalizeAutoDiffPass`, removes annotations such as `IRBackwardDerivativePrimalReturnDecoration`,
// and `removeWeakUseInsts` removes module-level weak uses before resource specialization.
// The live producers of `kIROp_DependsOnDecoration` attach function metadata referencing globals.
// The entry contract excludes nonlocal references to removable resource values and external users
// of their owned metadata. Decoration operands are exempt from ordinary IR visibility checks,
// so this locality is a pipeline precondition, not a consequence of SSA dominance.

namespace
{
/// An operand in a resource reconstruction is a child recipe, an ordinary payload, or a fixed
/// value.
///
/// A child recipe is identified by its index in the analysis's recipe list. That reference is
/// distinct from the runtime selector number assigned after recipe discovery. A payload operand
/// records its required type; a fixed operand records an existing IR value, such as a binding or
/// a field key, that can be referenced at every reconstruction.
///
/// The factories create initialized operands. A default-constructed instance has `Flavor::None`
/// and must be assigned an initialized operand before being compared, hashed, or used in a recipe.
class ResourceRecipeOperand
{
public:
    enum class Flavor
    {
        None,
        Resource,
        Payload,
        Fixed,
    };

    /// Create uninitialized storage that must be assigned an operand before use in a recipe.
    ResourceRecipeOperand()
        : m_flavor(Flavor::None)
    {
        // We want usable operands to be created by the named factories, which supply the value
        // required by each flavor. However, `List` default-constructs its allocated slots before
        // assigning elements into them. We therefore need a default constructor whose result is
        // explicitly uninitialized, rather than pretending that it is a usable fixed operand.
    }

    /// Create an operand referring to the recipe at a nonnegative analysis-list index.
    static ResourceRecipeOperand resource(Index recipe)
    {
        SLANG_RELEASE_ASSERT(recipe >= 0);
        ResourceRecipeOperand result(Flavor::Resource);
        result.m_recipe = recipe;
        return result;
    }

    /// Create an operand whose dynamic value must have the non-null payload `type`.
    static ResourceRecipeOperand payload(IRType* type)
    {
        SLANG_RELEASE_ASSERT(type);
        ResourceRecipeOperand result(Flavor::Payload);
        result.m_value = type;
        return result;
    }

    /// Create an operand referring directly to the non-null fixed IR `value`.
    static ResourceRecipeOperand fixed(IRInst* value)
    {
        SLANG_RELEASE_ASSERT(value);
        ResourceRecipeOperand result(Flavor::Fixed);
        result.m_value = value;
        return result;
    }

    Flavor getFlavor() const { return m_flavor; }

    Index getRecipe() const
    {
        SLANG_RELEASE_ASSERT(m_flavor == Flavor::Resource);
        return m_recipe;
    }

    IRType* getPayloadType() const
    {
        SLANG_RELEASE_ASSERT(m_flavor == Flavor::Payload);
        return cast<IRType>(m_value);
    }

    IRInst* getFixedValue() const
    {
        SLANG_RELEASE_ASSERT(m_flavor == Flavor::Fixed);
        SLANG_RELEASE_ASSERT(m_value);
        return m_value;
    }

    bool operator==(const ResourceRecipeOperand& other) const
    {
        SLANG_RELEASE_ASSERT(m_flavor != Flavor::None);
        SLANG_RELEASE_ASSERT(other.m_flavor != Flavor::None);
        if (m_flavor != other.m_flavor)
            return false;
        if (m_flavor == Flavor::Resource)
            return m_recipe == other.m_recipe;
        return m_value == other.m_value;
    }

    HashCode getHashCode() const
    {
        SLANG_RELEASE_ASSERT(m_flavor != Flavor::None);
        if (m_flavor == Flavor::Resource)
            return combineHash(Slang::getHashCode(Int(m_flavor)), Slang::getHashCode(m_recipe));
        return combineHash(Slang::getHashCode(Int(m_flavor)), Slang::getHashCode(m_value));
    }

private:
    explicit ResourceRecipeOperand(Flavor flavor)
        : m_flavor(flavor)
    {
    }

    Flavor m_flavor;
    Index m_recipe = -1;
    IRInst* m_value = nullptr;
};

/// A recipe key describes a resource construction's structure while leaving payload values
/// abstract.
///
/// Two constructions share a key only when they agree on:
///
/// - The IR opcode and result type.
/// - The number, order, and flavors of the operands.
/// - The interned child recipe for each resource operand.
/// - The exact IR value for each fixed operand.
/// - The type of each payload operand.
///
/// For example, `a[i]` and `a[j]` share a key when their index payloads have the same type, but
/// `a[i]` and `b[i]` do not. Key equality does not imply equality of the constructed resource
/// values: the payloads can select different elements of the same array.
///
/// `op` is the constructor opcode, except that `kIROp_Invalid` denotes a root key whose sole
/// operand is the fixed IR root value. A default key is incomplete; its type and operands must be
/// assigned before interning.
struct ResourceRecipeKey
{
    IROp op = kIROp_Invalid;
    IRType* type = nullptr;
    List<ResourceRecipeOperand> operands;

    bool operator==(const ResourceRecipeKey& other) const
    {
        if (op != other.op)
            return false;
        if (type != other.type)
            return false;
        if (operands.getCount() != other.operands.getCount())
            return false;
        for (Index i = 0; i < operands.getCount(); i++)
            if (!(operands[i] == other.operands[i]))
                return false;
        return true;
    }

    HashCode getHashCode() const
    {
        Hasher hasher;
        hasher.hashValue(Int(op));
        hasher.hashValue(type);
        for (const auto& operand : operands)
            hasher.hashValue(operand);
        return hasher.getResult();
    }
};

/// A recipe describes one resource construction and the types of its flattened ordinary payload.
//
// `payloadTypes` follows operand order, recursively expanding each child recipe. It records the
// order of constructor arguments, not an ordering imposed on bindings. `selectorNumber` identifies
// this recipe among the recipes with the same `key.type` during shader execution. It is assigned
// after recipe discovery and is distinct from this recipe's index in the analysis's `recipes` list.
struct ResourceRecipe
{
    ResourceRecipeKey key;
    List<IRType*> payloadTypes;
    Index selectorNumber = -1;
};

/// A joint alternative lists the recipes that the members of a choice have together, in member
/// order. It has value equality and a hash so that a choice records each combination once.
struct ResourceJointAlternative
{
    List<Index> recipes;

    /// Returns the alternative for a choice whose only member has the given recipe.
    static ResourceJointAlternative fromRecipe(Index recipe)
    {
        ResourceJointAlternative alternative;
        alternative.recipes.add(recipe);
        return alternative;
    }

    bool operator==(const ResourceJointAlternative& other) const
    {
        return recipes == other.recipes;
    }

    HashCode getHashCode() const
    {
        Hasher hasher;
        for (auto recipe : recipes)
            hasher.hashValue(recipe);
        return hasher.getResult();
    }
};

struct ResourceSelectionValue;

/// A choice is one run-time decision among joint alternatives, shared by the graph values that it
/// decides.
//
// The members are either resource parameters of one block, which the predecessor that ran
// decides together, or one select or constructor, which combines the decisions of its operands.
// The selector of a block's choice is a new parameter of that block; a select or constructor
// computes its selector where it is.
//
// The `members` define the alternatives: `alternatives[k].recipes[i]` is the recipe of
// `members[i]` when the choice has taken alternative `k`. `selector` is the ordinary value that
// identifies the alternative taken, and `selectorNumbers[k]` is the value it has for alternative
// `k`. A Boolean selector is true for number 0. `assignSelectorNumbers` fixes the numbers and the
// final order of `alternatives`; `alternativeMap` indexes them.
struct ResourceSelectionChoice : RefObject
{
    List<ResourceSelectionValue*> members;
    List<ResourceJointAlternative> alternatives;
    Dictionary<ResourceJointAlternative, Index> alternativeMap;
    List<Index> selectorNumbers;
    bool hasBooleanSelector = false;
    IRInst* selector = nullptr;
};

/// An IR value in a selection graph and the ordinary state used to choose its reconstruction.
//
// `recipes` lists every recipe the value could have if its dependencies were chosen
// independently, and determines the payload state that is allocated for it. `choice` says which
// of those recipes can occur, and relates them to the recipes of the other values decided
// together with this one. A value has no choice exactly when it has one recipe. For each recipe,
// `payloads` contains values meaningful when the value has that recipe. Payloads for other
// recipes need not describe a valid access: they are never reconstructed on that execution path.
struct ResourceSelectionValue : RefObject
{
    IRInst* inst = nullptr;
    List<ResourceSelectionValue*> dependencies;
    OrderedHashSet<Index> recipes;
    ResourceSelectionChoice* choice = nullptr;
    /// The index of this value in `choice->members`, or -1 for a value that has no choice.
    Index memberIndex = -1;
    Dictionary<Index, List<IRInst*>> payloads;
    bool isRoot = false;
};

/// A terminal consumer and the selection-graph values referenced by its operands or assembly.
struct ResourceSelectionConsumer
{
    IRInst* inst = nullptr;
    OrderedHashSet<ResourceSelectionValue*> arguments;
};

/// The arms of a choice with respect to some of the values it decides group its alternatives by
/// the recipes they give to those values.
//
// Several joint alternatives can give the values the same recipes, because the choice can also
// decide values that are not of interest. Each *arm* is one distinct combination of recipes.
// `emitConsumer` copies a consumer once per arm of each choice that decides its arguments, and
// the selector of one choice is translated into another's one arm at a time. A null choice
// describes values with fixed recipes: one alternative and one arm.
struct ResourceChoiceArms
{
    ResourceSelectionChoice* choice = nullptr;
    List<ResourceSelectionValue*> values;
    /// For each arm, the first alternative of `choice` that selects it.
    List<Index> armAlternatives;
    /// For each alternative of `choice`, the arm that it selects.
    List<Index> alternativeArms;
};

/// The analysis and replacement mappings for rewriting one selection graph within a function.
struct ResourceSelectionContext
{
    CodeGenContext* codeGenContext;
    IRFunc* func;
    Dictionary<IRInst*, ResourceSelectionValue*> valueMap;
    List<RefPtr<ResourceSelectionValue>> values;
    Dictionary<ResourceRecipeKey, Index> recipeMap;
    List<ResourceRecipe> recipes;
    Dictionary<IRType*, List<Index>> recipesByType;
    /// Every choice of the graph: one per select or constructor that has several recipes, and
    /// the choices of block parameters, which `discoverChoices` only ever splits.
    List<RefPtr<ResourceSelectionChoice>> choices;
    /// The selects and constructors of the graph, each after the ones it depends on.
    List<ResourceSelectionValue*> derivedValues;
    Dictionary<IRBlock*, List<IRParam*>> originalParams;
    Dictionary<IRInst*, Index> consumerMap;
    List<ResourceSelectionConsumer> consumers;
    // These payload values carry conditional resource replacement state. We mark their uses as
    // descriptor-array indices with `NonUniformResourceIndex`: selection can be nonuniform even
    // with constant incoming indices. Folds may reuse an existing IR value for this state.
    HashSet<IRInst*> selectedPayloads;
    IRType* commonIndexType = nullptr;

    /// Rewrite the graph containing `candidate`, leaving unsupported graphs unchanged.
    ///
    /// Returns whether the graph was rewritten. On failure, no executable IR is changed.
    bool tryRewrite(IRInst* candidate)
    {
        // We finish analysis before changing executable IR. Roots and constructor operands must
        // be reconstructible, and every use of a replaced resource value must end in a supported
        // ordinary-valued operation. The caller, `specializeResourceUsage`, also runs
        // `specializeResourceOutputs` and tries inlining calls whose resource outputs could not be
        // reconstructed. Its next iteration can retry a graph that could not be rewritten before
        // that inlining.
        if (!discoverGraph(candidate))
            return false;
        if (!discoverRecipes())
            return false;
        if (!canMaterializeConsumerRecipes())
            return false;
        discoverChoices();

        // The joint alternatives and the recipes determine the ordinary values carried for each
        // resource parameter. We allocate all parameters first because incoming loop state can be
        // cyclic.
        assignSelectorNumbers();
        createReplacementParams();
        emitReplacementValues();
        transferSelectedStateNames();
        rewriteBranchArguments();

        // Every terminal operation still occupies its original execution point. Its ordinary
        // arguments dominate the new dispatch, including arguments computed after a resource
        // selection. We can therefore clone the operation without moving those calculations.
        for (auto& consumer : consumers)
            rewriteConsumer(consumer);
        removeResourceGraph();
        return true;
    }

    /// Return whether an instruction conditionally computes a resource through a select or phi.
    static bool isSelection(IRInst* inst)
    {
        if (!isResourceType(inst->getDataType()))
            return false;
        // Pointer arithmetic can create unbounded paths around a loop. Native pointer choices
        // already have their own legalization and are outside this resource-construction model.
        if (as<IRPtrTypeBase>(unwrapArray(inst->getDataType())))
            return false;
        if (as<IRSelect>(inst))
            return true;
        auto param = as<IRParam>(inst);
        if (!param)
            return false;
        auto block = cast<IRBlock>(param->getParent());
        return block != cast<IRFunc>(block->getParent())->getFirstBlock();
    }

    /// Return whether `inst` has a resource-constructor form recognized by graph discovery.
    ///
    /// This classification does not validate resource dependencies or target support.
    static bool isConstructor(IRInst* inst)
    {
        // These instructions describe resource values or addresses without performing the
        // eventual resource access. `discoverGraph` also checks their dependencies: a field or
        // element address is usable only when its base can be reconstructed from a resource
        // root. Actual reads, writes, and samples are terminal consumers and execute only in
        // the chosen branch.
        switch (inst->getOp())
        {
        case kIROp_GetElement:
            return isResourceType(inst->getDataType());
        case kIROp_SPIRVLoadDescriptorFromHeap:
        case kIROp_MakeCombinedTextureSampler:
        case kIROp_CombinedTextureSamplerGetTexture:
        case kIROp_CombinedTextureSamplerGetSampler:
        case kIROp_ImageSubscript:
        case kIROp_ImageTexelPointer:
        case kIROp_GetElementPtr:
        case kIROp_FieldAddress:
        case kIROp_RWStructuredBufferGetElementPtr:
        case kIROp_GetEquivalentStructuredBuffer:
        case kIROp_SizedBufferToUnsizedBuffer:
            return true;
        default:
            return false;
        }
    }

    /// Return which operands of a supported constructor are themselves resource descriptions.
    static bool isResourceOperand(IRInst* inst, UInt operandIndex)
    {
        if (inst->getOp() == kIROp_SPIRVLoadDescriptorFromHeap)
            return false;
        if (inst->getOp() == kIROp_MakeCombinedTextureSampler)
            return true;
        return operandIndex == 0;
    }

    /// Return whether a constructor operand is an index requiring common-width conversion.
    static bool isDescriptorIndex(IRInst* inst, UInt operandIndex)
    {
        if (operandIndex != 1)
            return false;
        if (inst->getOp() == kIROp_GetElement)
            return true;
        return inst->getOp() == kIROp_SPIRVLoadDescriptorFromHeap;
    }

    /// Return whether an operand names static construction metadata rather than ordinary state.
    ///
    /// Requires a constructor recognized by `isConstructor`.
    static bool isFixedOperand(IRInst* inst, UInt operandIndex)
    {
        // For the supported constructors, types and typeless field keys identify static IR
        // metadata, not values calculated during shader execution. A heap declaration is fixed
        // metadata too; `discoverGraph` separately requires it to have module scope. Those
        // operands can therefore be reused wherever `materializeRecipe` reconstructs a resource
        // or resource-backed address.
        if (inst->getOp() == kIROp_SPIRVLoadDescriptorFromHeap)
            if (operandIndex == 0)
                return true;
        auto operand = inst->getOperand(operandIndex);
        if (as<IRType>(operand))
            return true;
        return !operand->getDataType();
    }

    /// Add a graph value once, so shared subexpressions and back edges terminate discovery.
    ResourceSelectionValue* addValue(IRInst* inst)
    {
        if (auto existing = valueMap.tryGetValue(inst))
            return *existing;
        RefPtr<ResourceSelectionValue> value = new ResourceSelectionValue;
        value->inst = inst;
        valueMap.add(inst, value);
        values.add(value);
        return value;
    }

    /// Find `inst` or an ancestor instruction directly owned by an `IRBlock` in `func`.
    ///
    /// Returns null for globals and instructions in other functions.
    IRInst* findEnclosingInstructionInBlockOfCurrentFunc(IRInst* inst)
    {
        // An `IRSPIRVAsmOperand` is nested inside an `IRSPIRVAsm` operation. Conditional execution
        // must include that whole operation, so consumer discovery needs its enclosing block
        // child, not the operand wrapper.
        while (inst)
        {
            auto parent = inst->getParent();
            if (as<IRBlock>(parent))
            {
                if (parent->getParent() == func)
                    return inst;
                return nullptr;
            }
            inst = parent;
        }
        return nullptr;
    }

    /// Include all opaque arguments of one terminal operation in the same component.
    void includeConsumerArguments(ResourceSelectionConsumer& consumer)
    {
        // A GLSL sample is an intrinsic call with separate texture and sampler arguments. Their
        // choices are related through that call even without a `MakeCombinedTextureSampler`
        // node. Discovering both arguments together lets us clone and diagnose the original call
        // once. Assembly operands can be nested children, so we inspect the operation's owned
        // subtree. We never traverse ordinary argument definitions, which must retain their
        // evaluation point.
        List<IRInst*> pending;
        pending.add(consumer.inst);
        for (Index i = 0; i < pending.getCount(); i++)
        {
            auto inst = pending[i];
            for (UInt operandIndex = 0; operandIndex < inst->getOperandCount(); operandIndex++)
            {
                auto value = inst->getOperand(operandIndex);
                auto type = value->getDataType();
                if (!type)
                    continue;
                // Assembly operand wrappers have the wrapped value's type, but belong to the
                // assembly representation. We clone internal values with the operation. Only
                // references outside its owned subtree are resource arguments of the graph.
                if (findEnclosingInstructionInBlockOfCurrentFunc(value) == consumer.inst)
                    continue;
                if (isResourceType(type))
                    consumer.arguments.add(addValue(value));
            }
            for (auto child : inst->getChildren())
                pending.add(child);
        }
    }

    /// Include the destination parameter for one exact resource argument use on a branch.
    ///
    /// Requires `use` to refer to an argument of `branch`.
    void includeBranchArgumentDestinationParam(IRUnconditionalBranch* branch, IRUse* use)
    {
        auto argIndex = use - branch->getArgs();
        SLANG_RELEASE_ASSERT(argIndex >= 0 && UIndex(argIndex) < branch->getArgCount());
        addValue(getParamAt(branch->getTargetBlock(), UIndex(argIndex)));
    }

    /// Record the broadest descriptor index type without narrowing existing 64-bit indices.
    void includeIndexType(IRType* type)
    {
        // A recipe has one payload type per indexing step, but incoming descriptor indices can
        // have different integer types. We choose a common type for the graph so accesses to the
        // same array can share one recipe and select their index payload. Valid indices are
        // nonnegative: the widest incoming type can represent all of them when unsigned wins an
        // equal-width tie. This preserves wider indices without introducing 64-bit state for
        // entirely narrower input.
        if (!commonIndexType)
        {
            commonIndexType = type;
            return;
        }
        auto oldInfo = getIntTypeInfo(codeGenContext->getTargetReq(), commonIndexType);
        auto newInfo = getIntTypeInfo(codeGenContext->getTargetReq(), type);
        if (newInfo.width > oldInfo.width)
            commonIndexType = type;
        else if (newInfo.width == oldInfo.width)
            if (!newInfo.isSigned)
                commonIndexType = type;
    }

    /// Discover the resource graph containing `candidate`, rejecting unsupported producers before
    /// executable IR is changed.
    bool discoverGraph(IRInst* candidate)
    {
        addValue(candidate);
        for (Index i = 0; i < values.getCount(); i++)
        {
            auto value = values[i];
            auto inst = value->inst;
            if (auto select = as<IRSelect>(inst))
            {
                value->dependencies.add(addValue(select->getTrueResult()));
                value->dependencies.add(addValue(select->getFalseResult()));
            }
            else if (auto param = as<IRParam>(inst))
            {
                auto block = cast<IRBlock>(param->getParent());
                if (block == func->getFirstBlock())
                {
                    // Entry parameters dominate the entire body and can be named directly.
                    if (!isResourceType(param->getDataType()))
                        return false;
                    value->isRoot = true;
                }
                else
                {
                    if (block->getPredecessors().isEmpty())
                        return false;
                    if (!isSelection(param))
                        return false;
                    // The dependencies of a parameter are in the order of the predecessors of its
                    // block: `dependencies[k]` is the value that predecessor `k` passes. Choice
                    // discovery relates the parameters of a block through that index.
                    for (auto incoming : getPhiArgs(param))
                        value->dependencies.add(addValue(incoming));
                    if (!originalParams.containsKey(block))
                        for (auto originalParam : block->getParams())
                            originalParams[block].add(originalParam);
                }
            }
            else if (as<IRGlobalParam>(inst))
            {
                if (!isResourceType(inst->getDataType()))
                    return false;
                value->isRoot = true;
            }
            else if (as<IRUndefined>(inst))
            {
                // `mergeUndefinedResources` has moved each local undefined resource to the entry
                // block, where it dominates every reconstruction. A `Poison` has module scope.
                if (!isResourceType(inst->getDataType()))
                    return false;
                SLANG_ASSERT(
                    !as<IRBlock>(inst->getParent()) || inst->getParent() == func->getFirstBlock());
                value->isRoot = true;
            }
            else if (isConstructor(inst))
            {
                if (inst->getOp() == kIROp_SPIRVLoadDescriptorFromHeap)
                {
                    // A heap is fixed recipe metadata, so its declaration must be available at
                    // every reconstruction. Built-in heap declarations have module scope. A
                    // computed heap would need another selected payload and is not handled here.
                    auto heap = inst->getOperand(0);
                    if (!as<IRSPIRVResourceHeap>(heap))
                        if (!as<IRSPIRVSamplerHeap>(heap))
                            return false;
                }
                for (UInt operandIndex = 0; operandIndex < inst->getOperandCount(); operandIndex++)
                {
                    auto operand = inst->getOperand(operandIndex);
                    if (isResourceOperand(inst, operandIndex))
                        value->dependencies.add(addValue(operand));
                    else if (isDescriptorIndex(inst, operandIndex))
                        includeIndexType(operand->getDataType());
                }
            }
            else
            {
                // A resource-valued call or load can require inlining or SSA simplification.
                // `specializeResourceUsage` retries this graph after those transformations, so
                // failure to recognize this producer does not discard its resource computation.
                return false;
            }

            // Roots remain available after the graph is rewritten, so their other uses need no
            // replacement. We stop at a root rather than pulling an independent resource-valued
            // operation into this graph, where it could prevent a supported selection rewrite.
            if (value->isRoot)
                continue;

            // For values that we replace, we follow uses as well as dependencies. Otherwise a
            // shared selection could be deleted while a second selection still expected its
            // resource-valued representation.
            for (auto use = inst->firstUse; use; use = use->nextUse)
            {
                auto user = use->getUser();
                auto operation = findEnclosingInstructionInBlockOfCurrentFunc(user);
                // We follow each use through its enclosing block instruction, including local
                // debug records. The late-IR contract above excludes surviving nonlocal metadata
                // that could retain a replaced value.
                if (!operation)
                    continue;
                if (isSelection(operation))
                    addValue(operation);
                else if (isConstructor(operation))
                    addValue(operation);
                else if (auto branch = as<IRUnconditionalBranch>(operation))
                    includeBranchArgumentDestinationParam(branch, use);
                else
                {
                    // `specializeResourceOutputs` and the output-call inlining performed by
                    // `specializeResourceUsage` handle resource returns. Address-valued results
                    // also need reconstruction; they cannot cross an ordinary result merge.
                    if (operation->getOp() == kIROp_Return)
                        return false;
                    if (isResourceType(operation->getDataType()))
                        return false;
                    Index consumerIndex;
                    if (auto existing = consumerMap.tryGetValue(operation))
                        consumerIndex = *existing;
                    else
                    {
                        consumerIndex = consumers.getCount();
                        consumerMap.add(operation, consumerIndex);
                        ResourceSelectionConsumer consumer;
                        consumer.inst = operation;
                        includeConsumerArguments(consumer);
                        consumers.add(consumer);
                    }
                    consumers[consumerIndex].arguments.add(value);
                }
            }
        }
        return true;
    }

    /// Intern a completed construction key and compute its flattened payload layout.
    ///
    /// Requires a completed key with a non-null result type and initialized operands. A root key
    /// must contain exactly one fixed operand identifying the existing root value.
    Index internRecipe(const ResourceRecipeKey& key)
    {
        // Both producers build keys incrementally. Before interning, we assert the result type
        // and the root's single-fixed-operand form. Operand hashing rejects uninitialized slots.
        SLANG_RELEASE_ASSERT(key.type);
        if (key.op == kIROp_Invalid)
        {
            SLANG_RELEASE_ASSERT(key.operands.getCount() == 1);
            SLANG_RELEASE_ASSERT(
                key.operands[0].getFlavor() == ResourceRecipeOperand::Flavor::Fixed);
        }
        if (auto existing = recipeMap.tryGetValue(key))
            return *existing;
        ResourceRecipe recipe;
        recipe.key = key;
        for (const auto& operand : key.operands)
        {
            if (operand.getFlavor() == ResourceRecipeOperand::Flavor::Resource)
                recipe.payloadTypes.addRange(recipes[operand.getRecipe()].payloadTypes);
            else if (operand.getFlavor() == ResourceRecipeOperand::Flavor::Payload)
                recipe.payloadTypes.add(operand.getPayloadType());
        }
        auto index = recipes.getCount();
        recipes.add(recipe);
        recipeMap.add(key, index);
        recipesByType[key.type].add(index);
        return index;
    }

    /// Describe a constructor with a concrete recipe for each resource operand.
    ///
    /// Requires `childRecipes` to identify one recipe per resource dependency, in operand order.
    /// Returns an interned recipe index, reusing the child recipe for a projection of a known pair.
    Index getConstructorRecipe(ResourceSelectionValue* value, const List<Index>& childRecipes)
    {
        // Texture/sampler projections of a known pair use the corresponding child recipe. In
        // addition to avoiding needless reconstruction, this prevents a combine/project loop from
        // generating an endlessly deeper description of the same resource.
        auto inst = value->inst;
        if (inst->getOp() == kIROp_CombinedTextureSamplerGetTexture)
            if (recipes[childRecipes[0]].key.op == kIROp_MakeCombinedTextureSampler)
                return recipes[childRecipes[0]].key.operands[0].getRecipe();
        if (inst->getOp() == kIROp_CombinedTextureSamplerGetSampler)
            if (recipes[childRecipes[0]].key.op == kIROp_MakeCombinedTextureSampler)
                return recipes[childRecipes[0]].key.operands[1].getRecipe();

        ResourceRecipeKey key;
        key.op = inst->getOp();
        key.type = inst->getDataType();
        Index childIndex = 0;
        for (UInt i = 0; i < inst->getOperandCount(); i++)
        {
            auto operand = inst->getOperand(i);
            if (isResourceOperand(inst, i))
                key.operands.add(ResourceRecipeOperand::resource(childRecipes[childIndex++]));
            else if (isDescriptorIndex(inst, i))
                key.operands.add(ResourceRecipeOperand::payload(commonIndexType));
            else if (isFixedOperand(inst, i))
                key.operands.add(ResourceRecipeOperand::fixed(operand));
            else
                key.operands.add(ResourceRecipeOperand::payload(operand->getDataType()));
        }
        return internRecipe(key);
    }

    /// Add recipes for every combination of a constructor's resource-operand alternatives.
    ///
    /// Requires `childRecipes` to contain one chosen recipe per dependency before
    /// `dependencyIndex`. Restores that prefix on return. Returns whether `value->recipes` gained
    /// an alternative.
    bool addConstructorRecipes(
        ResourceSelectionValue* value,
        Index dependencyIndex,
        List<Index>& childRecipes)
    {
        // We extend the chosen prefix with each recipe of the next dependency. Once every
        // dependency has a chosen recipe, `getConstructorRecipe` describes the resulting
        // constructor. Removing each appended choice after recursion restores the caller's
        // prefix, so trying one alternative cannot affect the next.
        if (dependencyIndex == value->dependencies.getCount())
            return value->recipes.add(getConstructorRecipe(value, childRecipes));
        bool changed = false;
        for (auto recipe : value->dependencies[dependencyIndex]->recipes)
        {
            childRecipes.add(recipe);
            changed |= addConstructorRecipes(value, dependencyIndex + 1, childRecipes);
            childRecipes.removeLast();
        }
        return changed;
    }

    /// Compute finite recipe alternatives to a fixed point, including cycles through block params.
    ///
    /// Requires completed graph discovery. Returns false if any graph value has no recipe after
    /// convergence; otherwise, every graph value has at least one reconstruction alternative.
    bool discoverRecipes()
    {
        // We union incoming recipes to determine a select or block parameter's alternatives.
        // Indexing descends through finite array types. We add recipe steps for
        // `kIROp_GetElementPtr` and `kIROp_FieldAddress` only along acyclic dependencies:
        // `isSelection` and `discoverGraph` exclude pointer-valued selection state, so an address
        // cannot be carried back around a loop to extend itself. For
        // `kIROp_MakeCombinedTextureSampler`, we form a recipe from texture and sampler recipes;
        // we normalize projections to remove the inverse construction. We can therefore propagate
        // recipes around loops without continually adding access steps, so discovery terminates.
        // Convergence does not imply a small recipe set. Eight texture alternatives and eight
        // sampler alternatives can produce 64 combined recipes.
        // `addConstructorRecipes` enumerates those combinations during analysis.
        // `emitConstructorSelector` and `addConstructorPayloads` enumerate them again when building
        // ordinary replacement state.
        bool changed = true;
        while (changed)
        {
            changed = false;
            for (auto value : values)
            {
                if (value->isRoot)
                {
                    // A root recipe records the available IR value itself. The default
                    // `kIROp_Invalid` in its key distinguishes that reference from a constructor
                    // opcode; `materializeRecipe` will reuse the value without emitting an op.
                    ResourceRecipeKey key;
                    key.type = value->inst->getDataType();
                    key.operands.add(ResourceRecipeOperand::fixed(value->inst));
                    changed |= value->recipes.add(internRecipe(key));
                }
                else if (isSelection(value->inst))
                {
                    for (auto dependency : value->dependencies)
                        for (auto recipe : dependency->recipes)
                            changed |= value->recipes.add(recipe);
                }
                else
                {
                    List<Index> childRecipes;
                    changed |= addConstructorRecipes(value, 0, childRecipes);
                }
            }
        }
        // An unreachable loop can have only mutually dependent parameters and no resource root.
        // No reconstruction is possible, so we leave that graph to ordinary unreachable-code DCE.
        for (auto value : values)
            if (value->recipes.getCount() == 0)
                return false;

        return true;
    }

    /// Return whether every construction needed by a consumer can be emitted on this target path.
    ///
    /// Requires completed recipe discovery. Checks only recipes reachable from terminal consumers.
    bool canMaterializeConsumerRecipes()
    {
        // Normalization can remove an intermediate constructor that the target cannot emit. For
        // example, projecting a known pair's sampler retains the actual sampler root. We therefore
        // validate the recipes reachable from consumers, rather than rejecting every intermediate
        // recipe discovered while analyzing the graph.
        const bool emitsSPIRVDirectly =
            codeGenContext->getTargetProgram()->shouldEmitSPIRVDirectly();
        List<Index> pending;
        HashSet<Index> visited;
        for (const auto& consumer : consumers)
            for (auto argument : consumer.arguments)
                for (auto recipe : argument->recipes)
                    pending.add(recipe);
        for (Index i = 0; i < pending.getCount(); i++)
        {
            auto recipe = pending[i];
            if (!visited.add(recipe))
                continue;
            const auto& key = recipes[recipe].key;
            switch (key.op)
            {
            case kIROp_CombinedTextureSamplerGetSampler:
                // Neither Khronos path can extract a separately addressable sampler from a
                // precombined binding. Only projection normalization can support this operation.
                return false;
            case kIROp_MakeCombinedTextureSampler:
            case kIROp_CombinedTextureSamplerGetTexture:
            case kIROp_SPIRVLoadDescriptorFromHeap:
            case kIROp_ImageTexelPointer:
                // These are direct SPIR-V constructions. GLSL's standard library represents
                // its combined sampling and heap fallbacks with target intrinsics and arrays.
                // A direct call to an internal constructor can still produce this IR, so we
                // reject that graph before mutation instead of reaching an unsupported emitter.
                if (!emitsSPIRVDirectly)
                    return false;
                break;
            default:
                break;
            }
            for (const auto& operand : key.operands)
                if (operand.getFlavor() == ResourceRecipeOperand::Flavor::Resource)
                    pending.add(operand.getRecipe());
        }
        return true;
    }

    /// Return whether `value` is a select or constructor, whose state follows from its operands.
    static bool isDerivedValue(ResourceSelectionValue* value)
    {
        if (value->isRoot)
            return false;
        return !as<IRParam>(value->inst);
    }

    /// List the selects and constructors of the graph so that each follows the ones it depends on.
    void orderDerivedValues()
    {
        // Roots and block parameters already have their replacement state. Only derived
        // operands delay a value. Count each operand occurrence so repeated operands release
        // their user exactly once, when its last outstanding dependency becomes ready.
        Dictionary<ResourceSelectionValue*, List<ResourceSelectionValue*>> users;
        Dictionary<ResourceSelectionValue*, Index> pendingCounts;
        for (auto value : values)
        {
            if (!isDerivedValue(value))
                continue;
            Index count = 0;
            for (auto dependency : value->dependencies)
            {
                if (!isDerivedValue(dependency))
                    continue;
                users[dependency].add(value);
                count++;
            }
            pendingCounts.add(value, count);
            if (count == 0)
                derivedValues.add(value);
        }
        // The list doubles as the ready queue. Appending a user here puts it after every
        // operand whose replacement it will read.
        for (Index i = 0; i < derivedValues.getCount(); i++)
        {
            if (auto dependents = users.tryGetValue(derivedValues[i]))
                for (auto dependent : *dependents)
                    if (--pendingCounts.getValue(dependent) == 0)
                        derivedValues.add(dependent);
        }
        SLANG_RELEASE_ASSERT(UIndex(derivedValues.getCount()) == pendingCounts.getCount());
    }

    /// Make `value` the next member of `choice`.
    static void addMember(ResourceSelectionChoice* choice, ResourceSelectionValue* value)
    {
        value->choice = choice;
        value->memberIndex = choice->members.getCount();
        choice->members.add(value);
    }

    /// Add a joint alternative to `choice` unless it is already present. Returns whether the
    /// choice gained an alternative.
    static bool addAlternative(
        ResourceSelectionChoice* choice,
        const ResourceJointAlternative& alternative)
    {
        if (!choice->alternativeMap.addIfNotExists(alternative, choice->alternatives.getCount()))
            return false;
        choice->alternatives.add(alternative);
        return true;
    }

    /// Return the recipe that `value` has when its choice has taken `alternative`. A value with
    /// a fixed recipe ignores `alternative`.
    Index getRecipeForAlternative(ResourceSelectionValue* value, Index alternative)
    {
        auto choice = value->choice;
        if (!choice)
        {
            SLANG_ASSERT(value->recipes.getCount() == 1);
            return *value->recipes.begin();
        }
        return choice->alternatives[alternative].recipes[value->memberIndex];
    }

    /// Group the alternatives of `choice` into arms by the recipes they give to `projectedValues`.
    ///
    /// For example, a block with three predecessors that pass `(a, s0)`, `(a, s1)` and `(b, s1)`
    /// to a texture and a sampler parameter has three joint alternatives. With respect to the
    /// texture alone it has two arms, because the first two alternatives both make it `a`. A null
    /// `choice` describes values with fixed recipes, and yields one alternative and one arm.
    ResourceChoiceArms getChoiceArms(
        ResourceSelectionChoice* choice,
        const List<ResourceSelectionValue*>& projectedValues)
    {
        ResourceChoiceArms arms;
        arms.choice = choice;
        arms.values = projectedValues;
        if (!choice)
        {
            // Fixed resources all belong to one arm. Its caller can materialize them directly.
            arms.armAlternatives.add(0);
            arms.alternativeArms.add(0);
            return arms;
        }
        Dictionary<ResourceJointAlternative, Index> armForRecipes;
        for (Index alternative = 0; alternative < choice->alternatives.getCount(); alternative++)
        {
            // Keep only the recipes this operation uses. Two alternatives that differ only
            // in an unused sampler will then lead to the same emitted arm.
            ResourceJointAlternative projected;
            for (auto value : projectedValues)
                projected.recipes.add(getRecipeForAlternative(value, alternative));

            // The first alternative for a tuple represents its arm during emission. Record
            // the reverse mapping for every alternative so its selector reaches that arm.
            Index arm = arms.armAlternatives.getCount();
            if (auto existingArm = armForRecipes.tryGetValueOrAdd(projected, arm))
                arm = *existingArm;
            else
                arms.armAlternatives.add(alternative);
            arms.alternativeArms.add(arm);
        }
        return arms;
    }

    /// List the distinct choices that decide the resource operands of `value`, in operand order.
    static List<ResourceSelectionChoice*> getOperandChoices(ResourceSelectionValue* value)
    {
        List<ResourceSelectionChoice*> operandChoices;
        for (auto dependency : value->dependencies)
            if (dependency->choice)
                if (!operandChoices.contains(dependency->choice))
                    operandChoices.add(dependency->choice);
        return operandChoices;
    }

    /// Group the alternatives of `operandChoice` into arms by the recipes they give to the
    /// resource operands of `value` that it decides.
    ResourceChoiceArms getOperandArms(
        ResourceSelectionValue* value,
        ResourceSelectionChoice* operandChoice)
    {
        List<ResourceSelectionValue*> operands;
        for (auto dependency : value->dependencies)
            if (dependency->choice == operandChoice)
                operands.add(dependency);
        return getChoiceArms(operandChoice, operands);
    }

    /// Describe a constructor when each of `operandChoices` has taken the alternative at the same
    /// index of `operandAlternatives`.
    Index getConstructorRecipeForAlternatives(
        ResourceSelectionValue* value,
        const List<ResourceSelectionChoice*>& operandChoices,
        const List<Index>& operandAlternatives)
    {
        List<Index> childRecipes;
        for (auto dependency : value->dependencies)
        {
            Index alternative = 0;
            if (dependency->choice)
                alternative = operandAlternatives[operandChoices.indexOf(dependency->choice)];
            childRecipes.add(getRecipeForAlternative(dependency, alternative));
        }
        return getConstructorRecipe(value, childRecipes);
    }

    /// Return the choice that decides the values the members of a block choice receive from the
    /// predecessor at `predecessorIndex`, or null when all of those values are fixed.
    ///
    /// Requires `splitBlockChoicesByIncomingChoice` to have left at most one such choice.
    static ResourceSelectionChoice* getIncomingChoice(
        ResourceSelectionChoice* choice,
        Index predecessorIndex)
    {
        ResourceSelectionChoice* incomingChoice = nullptr;
        for (auto member : choice->members)
        {
            auto memberChoice = member->dependencies[predecessorIndex]->choice;
            if (!memberChoice)
                continue;
            SLANG_RELEASE_ASSERT(!incomingChoice || incomingChoice == memberChoice);
            incomingChoice = memberChoice;
        }
        return incomingChoice;
    }

    /// Return the joint alternative that the members of a block choice receive from the
    /// predecessor at `predecessorIndex` when the choice deciding the incoming values has taken
    /// `incomingAlternative`.
    ResourceJointAlternative getIncomingAlternative(
        ResourceSelectionChoice* choice,
        Index predecessorIndex,
        Index incomingAlternative)
    {
        ResourceJointAlternative alternative;
        for (auto member : choice->members)
            alternative.recipes.add(getRecipeForAlternative(
                member->dependencies[predecessorIndex],
                incomingAlternative));
        return alternative;
    }

    /// Give the resource parameters of each block that have several recipes one shared choice.
    /// The predecessor that ran passes all of them, so one decision chooses them together.
    void createBlockChoices()
    {
        for (auto value : values)
        {
            if (value->isRoot || value->choice || value->recipes.getCount() == 1)
                continue;
            auto param = as<IRParam>(value->inst);
            if (!param)
                continue;
            RefPtr<ResourceSelectionChoice> choice = new ResourceSelectionChoice;
            choices.add(choice);
            for (auto blockParam : originalParams.getValue(cast<IRBlock>(param->getParent())))
                if (auto member = valueMap.tryGetValue(blockParam))
                    if ((*member)->recipes.getCount() > 1)
                        addMember(choice, *member);
        }
    }

    /// Give every select and constructor that has several recipes a choice of its own. Its
    /// alternatives are the recipes that the choices of its operands can give it.
    void createDerivedChoices()
    {
        for (auto value : derivedValues)
        {
            if (value->recipes.getCount() == 1)
                continue;
            RefPtr<ResourceSelectionChoice> choice = new ResourceSelectionChoice;
            choices.add(choice);
            addMember(choice, value);
        }
    }

    /// Return whether the members of `choice` are block parameters, as opposed to one select or
    /// constructor.
    static bool isBlockChoice(ResourceSelectionChoice* choice)
    {
        return as<IRParam>(choice->members[0]->inst) != nullptr;
    }

    /// Return whether `value` is the first member of a block choice. The replacement state of
    /// that parameter is preceded by the selector parameter of the choice.
    static bool isFirstMemberOfBlockChoice(ResourceSelectionValue* value)
    {
        auto choice = value->choice;
        return choice && value->memberIndex == 0 && isBlockChoice(choice);
    }

    /// Replace the members of a block choice, keeping it for the first of `memberGroups` and
    /// creating one new block choice for each of the others.
    void splitBlockChoice(
        ResourceSelectionChoice* choice,
        const List<List<ResourceSelectionValue*>>& memberGroups)
    {
        for (Index i = 0; i < memberGroups.getCount(); i++)
        {
            RefPtr<ResourceSelectionChoice> group = choice;
            if (i != 0)
            {
                group = new ResourceSelectionChoice;
                choices.add(group);
            }
            group->members.clear();
            for (auto member : memberGroups[i])
                addMember(group, member);
        }
    }

    /// Split every block choice whose members receive values decided by different choices from
    /// one predecessor. Returns whether a choice was split.
    ///
    /// Consider this example:
    ///
    ///     Texture2D<float4> t = firstTexture;
    ///     SamplerState s = firstSampler;
    ///     for (uint i = 0; i < count; i++)
    ///     {
    ///         t = select(replaceTexture(i), secondTexture, t);
    ///         s = select(replaceSampler(i), secondSampler, s);
    ///     }
    ///
    /// The loop header has a parameter for `t` and one for `s`, and its back edge passes two
    /// selects with different conditions. The parameters are not decided together, so each one
    /// gets its own choice. A parameter that receives a fixed value from that predecessor stays
    /// with the first group: a fixed value agrees with any decision.
    bool splitBlockChoicesByIncomingChoice()
    {
        bool changed = false;
        for (Index i = 0; i < choices.getCount(); i++)
        {
            ResourceSelectionChoice* choice = choices[i];
            if (!isBlockChoice(choice))
                continue;
            auto predecessorCount = choice->members[0]->dependencies.getCount();
            for (Index predecessorIndex = 0; predecessorIndex < predecessorCount;
                 predecessorIndex++)
            {
                List<ResourceSelectionChoice*> incomingChoices;
                List<List<ResourceSelectionValue*>> memberGroups;
                // Reserve the first group for fixed inputs and the first incoming selector.
                // A fixed input has the same recipe for every value of that selector.
                memberGroups.add(List<ResourceSelectionValue*>());
                for (auto member : choice->members)
                {
                    auto incomingChoice = member->dependencies[predecessorIndex]->choice;
                    Index group = 0;
                    if (incomingChoice)
                    {
                        group = incomingChoices.indexOf(incomingChoice);
                        if (group < 0)
                        {
                            group = incomingChoices.getCount();
                            incomingChoices.add(incomingChoice);
                            // Each additional selector varies independently on this edge and
                            // therefore needs its own destination group.
                            if (group != 0)
                                memberGroups.add(List<ResourceSelectionValue*>());
                        }
                    }
                    memberGroups[group].add(member);
                }
                if (memberGroups.getCount() == 1)
                    continue;
                splitBlockChoice(choice, memberGroups);
                changed = true;
            }
        }
        return changed;
    }

    /// Add the recipes that a constructor with its own choice has for every combination of the
    /// alternatives of `operandChoices`. Returns whether its choice gained an alternative.
    ///
    /// Requires `operandAlternatives` to hold one alternative for each of the leading
    /// `operandChoices`, and restores that prefix on return.
    bool addConstructorAlternatives(
        ResourceSelectionValue* value,
        const List<ResourceSelectionChoice*>& operandChoices,
        List<Index>& operandAlternatives)
    {
        if (operandAlternatives.getCount() == operandChoices.getCount())
        {
            // All operand choices are fixed on this path. The resulting constructor recipe
            // is one alternative for the constructed value.
            auto alternative = ResourceJointAlternative::fromRecipe(
                getConstructorRecipeForAlternatives(value, operandChoices, operandAlternatives));
            return addAlternative(value->choice, alternative);
        }
        bool changed = false;
        // Several alternatives can give these operands the same recipes. One representative
        // per arm suffices when extending the prefix for the next independent choice.
        auto arms = getOperandArms(value, operandChoices[operandAlternatives.getCount()]);
        for (auto alternative : arms.armAlternatives)
        {
            operandAlternatives.add(alternative);
            changed |= addConstructorAlternatives(value, operandChoices, operandAlternatives);
            operandAlternatives.removeLast();
        }
        return changed;
    }

    using ChoiceDependents = Dictionary<ResourceSelectionChoice*, List<ResourceSelectionChoice*>>;

    /// Record which choices read each choice, in discovery order.
    ChoiceDependents getChoiceDependents()
    {
        ChoiceDependents dependents;
        for (auto choice : choices)
        {
            HashSet<ResourceSelectionChoice*> inputs;
            for (auto member : choice->members)
                for (auto dependency : member->dependencies)
                    if (dependency->choice && inputs.add(dependency->choice))
                        dependents[dependency->choice].add(choice);
        }

        return dependents;
    }

    /// Splits each multi-member choice that depends on itself, directly or through other choices.
    /// Returns true if any choice was split. `dependents` describes the choices before splitting.
    bool splitCyclicChoices(const ChoiceDependents& dependents)
    {
        // A loop that swaps two textures feeds the header choice back into itself. A pair
        // chosen afresh inside the same loop can still share a selector. To distinguish them,
        // look for strongly connected components in the resource dependencies.
        struct Frame
        {
            ResourceSelectionChoice* choice;
            Index nextDependent;
        };
        List<Frame> stack;
        HashSet<ResourceSelectionChoice*> visited;
        List<ResourceSelectionChoice*> finishOrder;
        // Follow each choice to its users. Save its place on the stack while visiting a user
        // so that we record its finish order only after exploring every outgoing edge.
        for (auto root : choices)
        {
            if (!visited.add(root))
                continue;
            stack.add({root, 0});
            while (stack.getCount())
            {
                auto& frame = stack.getLast();
                auto users = dependents.tryGetValue(frame.choice);
                if (users && frame.nextDependent < users->getCount())
                {
                    auto user = (*users)[frame.nextDependent++];
                    if (visited.add(user))
                        stack.add({user, 0});
                    continue;
                }
                finishOrder.add(frame.choice);
                stack.removeLast();
            }
        }

        // Now walk the edges from user to input. In reverse finish order, each traversal
        // collects precisely the unvisited choices that can reach one another.
        visited.clear();
        List<ResourceSelectionChoice*> component;
        List<ResourceSelectionChoice*> cyclicGroups;
        for (Index i = finishOrder.getCount(); i > 0; --i)
        {
            auto root = finishOrder[i - 1];
            if (!visited.add(root))
                continue;
            component.clear();
            component.add(root);
            bool selfEdge = false;
            for (Index j = 0; j < component.getCount(); ++j)
            {
                auto choice = component[j];
                for (auto member : choice->members)
                {
                    for (auto dependency : member->dependencies)
                    {
                        auto input = dependency->choice;
                        selfEdge |= input == choice;
                        if (input && visited.add(input))
                            component.add(input);
                    }
                }
            }
            // A component containing just one choice is cyclic only if it reads itself.
            // Within a cycle, a choice with just one resource already has its own selector.
            if (component.getCount() > 1 || selfEdge)
                for (auto choice : component)
                    if (choice->members.getCount() > 1)
                        cyclicGroups.add(choice);
        }

        // Keep the dependency graph intact until all components have been discovered.
        for (auto choice : cyclicGroups)
        {
            List<List<ResourceSelectionValue*>> memberGroups;
            for (auto member : choice->members)
            {
                memberGroups.add(List<ResourceSelectionValue*>());
                memberGroups.getLast().add(member);
            }
            splitBlockChoice(choice, memberGroups);
        }
        return cyclicGroups.getCount() != 0;
    }

    /// Records the resource recipe tuples supplied to each choice after group membership is final.
    void discoverJointAlternatives(const ChoiceDependents& dependents)
    {
        // Visit every choice once. An edge carrying only fixed resources supplies a tuple
        // immediately, even though it has no input choice to schedule this visit.
        OrderedHashSet<ResourceSelectionChoice*> workList;
        for (auto choice : choices)
            workList.add(choice);

        while (workList.getCount())
        {
            auto choice = *workList.begin();
            workList.remove(choice);
            bool changed = false;
            if (isBlockChoice(choice))
            {
                // An edge supplies all the block parameters together. For each alternative
                // on that edge, take the members' recipes from that same alternative.
                auto predecessorCount = choice->members[0]->dependencies.getCount();
                for (Index predecessorIndex = 0; predecessorIndex < predecessorCount;
                     predecessorIndex++)
                {
                    auto incomingChoice = getIncomingChoice(choice, predecessorIndex);
                    Index incomingCount = 1;
                    if (incomingChoice)
                        incomingCount = incomingChoice->alternatives.getCount();
                    for (Index i = 0; i < incomingCount; i++)
                        changed |= addAlternative(
                            choice,
                            getIncomingAlternative(choice, predecessorIndex, i));
                }
            }
            else
            {
                auto value = choice->members[0];
                if (as<IRSelect>(value->inst))
                {
                    // A select returns either operand. Every recipe supplied by either
                    // operand is therefore an alternative for the result.
                    for (auto operand : value->dependencies)
                    {
                        Index operandCount = 1;
                        if (operand->choice)
                            operandCount = operand->choice->alternatives.getCount();
                        for (Index i = 0; i < operandCount; i++)
                        {
                            auto alternative = ResourceJointAlternative::fromRecipe(
                                getRecipeForAlternative(operand, i));
                            changed |= addAlternative(choice, alternative);
                        }
                    }
                }
                else
                {
                    // A constructor uses all its operands. Enumerate one alternative per
                    // distinct choice so operands sharing a selector stay paired.
                    List<Index> operandAlternatives;
                    changed |= addConstructorAlternatives(
                        value,
                        getOperandChoices(value),
                        operandAlternatives);
                }
            }
            // Only a new tuple can change a dependent's alternatives. We removed this choice
            // before processing it so a loop can schedule it again through a self-edge.
            if (changed)
                if (auto users = dependents.tryGetValue(choice))
                    for (auto user : *users)
                        workList.add(user);
        }
    }

    /// Groups the graph's values into choices and records the joint alternatives of each choice.
    ///
    /// Requires completed recipe discovery. Afterwards a value has a choice exactly when it has
    /// several recipes, and every choice has at least one alternative.
    void discoverChoices()
    {
        // Start with a shared choice for the resource parameters of each block. Each select
        // or constructor that can yield several recipes gets a choice of its own.
        orderDerivedValues();
        createBlockChoices();
        createDerivedChoices();
        // If one edge supplies independently chosen resources, its destination needs separate
        // selectors. Propagate these splits before looking for cycles so that an unrelated
        // parameter does not inherit another parameter's loop dependency.
        while (splitBlockChoicesByIncomingChoice())
        {
        }
        auto dependents = getChoiceDependents();
        if (splitCyclicChoices(dependents))
        {
            // An outgoing edge can now supply several independent selectors. Propagate those
            // splits downstream. Refining groups cannot create a cycle between previously
            // acyclic choices, so the component analysis only needs to run once.
            while (splitBlockChoicesByIncomingChoice())
            {
            }
            dependents = getChoiceDependents();
        }
        // Membership is now final, so each position in a tuple names the same member
        // throughout alternative discovery.
        discoverJointAlternatives(dependents);
        for (auto choice : choices)
            SLANG_RELEASE_ASSERT(choice->alternatives.getCount() != 0);
        for (auto value : values)
            SLANG_RELEASE_ASSERT((value->choice == nullptr) == (value->recipes.getCount() == 1));
    }

    /// Assigns the run-time selector value for each alternative and determines which choices
    /// can use Boolean selectors.
    void assignSelectorNumbers()
    {
        // Give every recipe of a type a common number. A loop carrying one texture can then
        // pass its selector along the back edge without translating between numberings.
        for (auto& entry : recipesByType)
            for (Index i = 0; i < entry.second.getCount(); i++)
                recipes[entry.second[i]].selectorNumber = i;

        for (auto choice : choices)
        {
            if (choice->members.getCount() != 1)
            {
                // A tuple can contain recipes of several types. Number whole tuples in
                // discovery order within this choice.
                for (Index i = 0; i < choice->alternatives.getCount(); i++)
                    choice->selectorNumbers.add(i);
                choice->hasBooleanSelector = choice->alternatives.getCount() <= 2;
                continue;
            }
            auto member = choice->members[0];
            // Keep the set discovered for this value while rebuilding its alternatives in
            // recipe order. Some recipes in the independent-operand analysis can be unreachable.
            auto discovered = choice->alternativeMap;
            choice->alternatives.clear();
            choice->alternativeMap.clear();
            for (auto recipe : member->recipes)
            {
                auto alternative = ResourceJointAlternative::fromRecipe(recipe);
                if (!discovered.containsKey(alternative))
                    continue;
                addAlternative(choice, alternative);
                choice->selectorNumbers.add(recipes[recipe].selectorNumber);
            }
            // A single-resource selector uses the type-wide numbering. Even if this value
            // has only two alternatives, their recipe numbers might be 0 and 2.
            auto type = recipes[choice->alternatives[0].recipes[0]].key.type;
            choice->hasBooleanSelector = recipesByType.getValue(type).getCount() <= 2;
        }
    }

    /// Return the Boolean or integer type of the selector of `choice`.
    static IRType* getSelectorType(IRBuilder& builder, ResourceSelectionChoice* choice)
    {
        if (choice->hasBooleanSelector)
            return builder.getBoolType();
        return builder.getUIntType();
    }

    /// Return the value that the selector of `choice` has for `alternative`, with the Boolean
    /// alternative numbered 0 true.
    static IRInst* getSelectorConstant(
        IRBuilder& builder,
        ResourceSelectionChoice* choice,
        Index alternative)
    {
        auto number = choice->selectorNumbers[alternative];
        if (choice->hasBooleanSelector)
            return builder.getBoolValue(number == 0);
        return builder.getIntValue(builder.getUIntType(), number);
    }

    /// Negate a selector condition while eliminating a generated double negation.
    IRInst* emitConditionNot(IRBuilder& builder, IRInst* condition)
    {
        // Recipe numbering can reverse a Boolean choice, and a consumer can reverse it again.
        // Folding that pair during construction keeps the original condition even when
        // optimization is disabled.
        if (condition->getOp() == kIROp_Not)
            return condition->getOperand(0);
        return builder.emitNot(builder.getBoolType(), condition);
    }

    /// Build an ordinary-value select, recovering the original condition for Boolean choices.
    ///
    /// Requires a Boolean condition and equally typed non-resource arms.
    IRInst* emitValueSelect(IRBuilder& builder, IRInst* condition, IRInst* onTrue, IRInst* onFalse)
    {
        // We intentionally perform these folds during construction. Existing SCCP cannot recover
        // `c` from a nonconstant `select(c, true, false)`. A nested use of the same condition, such
        // as `select(c, select(c, a, b), d)`, cannot choose `b` and reduces to `select(c, a, d)`.
        // Such expressions arise when a texture and sampler are both chosen using `c`. Eliminating
        // their unreachable combinations keeps the generated selector dependent on `c` directly.
        if (auto literal = as<IRBoolLit>(condition))
            return literal->getValue() ? onTrue : onFalse;
        if (auto select = as<IRSelect>(onTrue))
            if (select->getCondition() == condition)
                onTrue = select->getTrueResult();
        if (auto select = as<IRSelect>(onFalse))
            if (select->getCondition() == condition)
                onFalse = select->getFalseResult();
        if (onTrue == onFalse)
            return onTrue;
        if (auto trueLiteral = as<IRBoolLit>(onTrue))
            if (as<IRBoolLit>(onFalse))
            {
                if (trueLiteral->getValue())
                    return condition;
                return emitConditionNot(builder, condition);
            }
        IRInst* operands[] = {condition, onTrue, onFalse};
        return builder.emitIntrinsicInst(onTrue->getDataType(), kIROp_Select, 3, operands);
    }

    /// Compare a generated selector to a recipe number without hiding an existing Boolean choice.
    IRInst* emitSelectorEquals(IRBuilder& builder, IRInst* selector, IRInst* constant)
    {
        if (as<IRConstant>(selector))
            return builder.getBoolValue(selector == constant);
        if (selector->getDataType() == builder.getBoolType())
        {
            if (cast<IRBoolLit>(constant)->getValue())
                return selector;
            return emitConditionNot(builder, selector);
        }
        if (auto select = as<IRSelect>(selector))
        {
            auto onTrue = emitSelectorEquals(builder, select->getTrueResult(), constant);
            auto onFalse = emitSelectorEquals(builder, select->getFalseResult(), constant);
            return emitValueSelect(builder, select->getCondition(), onTrue, onFalse);
        }
        return builder.emitEql(selector, constant);
    }

    /// Return one alternative's payload, using harmless ordinary defaults when that choice is
    /// absent.
    ///
    /// The caller must guard reconstruction with a selector naming `recipe`; a default for an
    /// absent alternative is valid as ordinary SSA state, not as a resource access.
    IRInst* getPayloadOrDefault(
        IRBuilder& builder,
        ResourceSelectionValue* value,
        Index recipe,
        Index i)
    {
        if (auto payload = value->payloads.tryGetValue(recipe))
            return (*payload)[i];
        return builder.emitDefaultConstruct(recipes[recipe].payloadTypes[i]);
    }

    /// Allocate the complete replacement parameter layout before any incoming argument is
    /// rewritten.
    void createReplacementParams()
    {
        for (auto value : values)
        {
            if (value->isRoot)
                continue;
            auto param = as<IRParam>(value->inst);
            if (!param)
                continue;
            IRBuilder builder(param);
            // The members of a block choice share one selector parameter, which we place before
            // the state of the first member. One alternative needs no runtime choice; its
            // selector is a constant.
            auto choice = value->choice;
            if (isFirstMemberOfBlockChoice(value))
            {
                if (choice->alternatives.getCount() == 1)
                    choice->selector = getSelectorConstant(builder, choice, 0);
                else
                {
                    auto replacement = builder.createParam(getSelectorType(builder, choice));
                    replacement->insertBefore(param);
                    replacement->sourceLoc = param->sourceLoc;
                    choice->selector = replacement;
                }
            }
            for (auto recipe : value->recipes)
            {
                auto& payload = value->payloads[recipe];
                for (auto type : recipes[recipe].payloadTypes)
                {
                    auto replacement = builder.createParam(type);
                    replacement->insertBefore(param);
                    replacement->sourceLoc = param->sourceLoc;
                    selectedPayloads.add(replacement);
                    payload.add(replacement);
                }
            }
        }
    }

    /// Build the ordinary value that equals `getValueForArm(arm)` when the choice of `arms` has
    /// taken an alternative of `arm`. Fixed values have one arm, whose value is returned as is.
    ///
    /// Requires the selector of that choice to dominate the insertion point. Emits only ordinary
    /// selects, not resource accesses.
    template<typename F>
    IRInst* emitValueForArms(
        IRBuilder& builder,
        const ResourceChoiceArms& arms,
        const F& getValueForArm)
    {
        // The selector names one of the analyzed alternatives, so the value for the first
        // alternative can be the default while tests for the later ones override it. We build
        // the value of an arm where its first alternative is tested, so the instructions of one
        // alternative stay together.
        List<IRInst*> armValues;
        armValues.setCount(arms.armAlternatives.getCount());
        for (auto& armValue : armValues)
            armValue = nullptr;
        auto getArmValue = [&](Index arm)
        {
            if (!armValues[arm])
                armValues[arm] = getValueForArm(arm);
            return armValues[arm];
        };
        auto choice = arms.choice;
        IRInst* result = getArmValue(arms.alternativeArms[0]);
        for (Index alternative = 1; alternative < arms.alternativeArms.getCount(); alternative++)
        {
            auto armValue = getArmValue(arms.alternativeArms[alternative]);
            auto condition = emitSelectorEquals(
                builder,
                choice->selector,
                getSelectorConstant(builder, choice, alternative));
            result = emitValueSelect(builder, condition, armValue, result);
        }
        return result;
    }

    /// Build the selector of `target` from the selector of the choice of `arms`, where
    /// `getTargetAlternativeForArm(arm)` is the alternative that `target` takes for `arm`.
    ///
    /// The source selector is reused when both choices give every alternative the same number.
    template<typename F>
    IRInst* emitSelectorForArms(
        IRBuilder& builder,
        const ResourceChoiceArms& arms,
        ResourceSelectionChoice* target,
        const F& getTargetAlternativeForArm)
    {
        if (auto source = arms.choice)
        {
            // Following a source alternative through its arm tells us which target number
            // it must encode. If the type and every number agree, pass the selector through.
            bool sameNumbers = source->hasBooleanSelector == target->hasBooleanSelector;
            for (Index i = 0; i < arms.alternativeArms.getCount(); i++)
            {
                auto targetAlternative = getTargetAlternativeForArm(arms.alternativeArms[i]);
                if (source->selectorNumbers[i] != target->selectorNumbers[targetAlternative])
                    sameNumbers = false;
            }
            if (sameNumbers)
                return source->selector;
        }
        // Otherwise each arm supplies the constant from the target numbering. With fixed
        // inputs there is just one arm, so the result is that constant.
        return emitValueForArms(
            builder,
            arms,
            [&](Index arm)
            { return getSelectorConstant(builder, target, getTargetAlternativeForArm(arm)); });
    }

    /// Build the Boolean that is true when `value` has `recipe`.
    ///
    /// The selector of a choice equals the number of exactly one alternative, so we compare it
    /// with the number of each alternative that gives `value` the recipe. A value with a choice
    /// of its own has one such alternative and needs one comparison. A recipe that no
    /// alternative gives, or that all of them give, needs none.
    IRInst* emitHasRecipe(IRBuilder& builder, ResourceSelectionValue* value, Index recipe)
    {
        auto choice = value->choice;
        if (!choice)
            return builder.getBoolValue(getRecipeForAlternative(value, 0) == recipe);
        List<Index> matches;
        for (Index alternative = 0; alternative < choice->alternatives.getCount(); alternative++)
            if (getRecipeForAlternative(value, alternative) == recipe)
                matches.add(alternative);
        if (matches.getCount() == 0 || matches.getCount() == choice->alternatives.getCount())
            return builder.getBoolValue(matches.getCount() != 0);
        IRInst* result = nullptr;
        for (auto alternative : matches)
        {
            auto condition = emitSelectorEquals(
                builder,
                choice->selector,
                getSelectorConstant(builder, choice, alternative));
            if (result)
                result = builder.emitOr(builder.getBoolType(), result, condition);
            else
                result = condition;
        }
        return result;
    }

    /// Build the selector that one operand of a select with its own choice contributes: the
    /// alternative of `value` that names the recipe `operand` has.
    IRInst* emitSelectOperandSelector(
        IRBuilder& builder,
        ResourceSelectionValue* value,
        ResourceSelectionValue* operand)
    {
        List<ResourceSelectionValue*> arguments;
        arguments.add(operand);
        auto arms = getChoiceArms(operand->choice, arguments);
        return emitSelectorForArms(
            builder,
            arms,
            value->choice,
            [&](Index arm)
            {
                auto alternative = ResourceJointAlternative::fromRecipe(
                    getRecipeForAlternative(operand, arms.armAlternatives[arm]));
                return value->choice->alternativeMap.getValue(alternative);
            });
    }

    /// Build the selector of a constructor with its own choice from the selectors of the choices
    /// that decide its operands.
    ///
    /// Requires `operandAlternatives` to hold one alternative for each of the leading
    /// `operandChoices`, and restores that prefix on return.
    IRInst* emitConstructorSelector(
        IRBuilder& builder,
        ResourceSelectionValue* value,
        const List<ResourceSelectionChoice*>& operandChoices,
        List<Index>& operandAlternatives)
    {
        if (operandAlternatives.getCount() == operandChoices.getCount())
        {
            // Discovery already assigned a number to this constructor recipe. At the leaf
            // we can emit that number directly.
            auto alternative = ResourceJointAlternative::fromRecipe(
                getConstructorRecipeForAlternatives(value, operandChoices, operandAlternatives));
            return getSelectorConstant(
                builder,
                value->choice,
                value->choice->alternativeMap.getValue(alternative));
        }
        // Build the result for each arm of the next operand choice. Its selector picks
        // which of those results becomes the selector for the constructed value.
        auto arms = getOperandArms(value, operandChoices[operandAlternatives.getCount()]);
        return emitValueForArms(
            builder,
            arms,
            [&](Index arm)
            {
                operandAlternatives.add(arms.armAlternatives[arm]);
                auto selector =
                    emitConstructorSelector(builder, value, operandChoices, operandAlternatives);
                operandAlternatives.removeLast();
                return selector;
            });
    }

    /// Build the selector that the predecessor at `predecessorIndex` passes to a block choice.
    IRInst* emitIncomingSelector(
        IRBuilder& builder,
        ResourceSelectionChoice* choice,
        Index predecessorIndex)
    {
        // Take every member from the same predecessor. These values are the tuple
        // that this edge will pass to the destination block.
        List<ResourceSelectionValue*> incomingValues;
        for (auto member : choice->members)
            incomingValues.add(member->dependencies[predecessorIndex]);
        auto arms = getChoiceArms(getIncomingChoice(choice, predecessorIndex), incomingValues);
        // Look up each incoming tuple in the destination choice. The same tuple can
        // have a different selector number on the two sides of this edge.
        return emitSelectorForArms(
            builder,
            arms,
            choice,
            [&](Index arm)
            {
                return choice->alternativeMap.getValue(
                    getIncomingAlternative(choice, predecessorIndex, arms.armAlternatives[arm]));
            });
    }

    /// Build payloads for every recipe produced by a constructor's resource-operand alternatives.
    ///
    /// Requires completed dependency replacement state. `childRecipes` must contain one chosen
    /// recipe per dependency before `dependencyIndex` and is restored on return. Populates
    /// `value->payloads` using the flattened layouts from `internRecipe`.
    void addConstructorPayloads(
        IRBuilder& builder,
        ResourceSelectionValue* value,
        Index dependencyIndex,
        List<Index>& childRecipes)
    {
        // As in recipe discovery, recursion enumerates the remaining dependency alternatives and
        // restores the caller's chosen prefix after each alternative.
        if (dependencyIndex != value->dependencies.getCount())
        {
            for (auto recipe : value->dependencies[dependencyIndex]->recipes)
            {
                childRecipes.add(recipe);
                addConstructorPayloads(builder, value, dependencyIndex + 1, childRecipes);
                childRecipes.removeLast();
            }
            return;
        }
        // For a complete combination, we concatenate child payloads in resource-operand order,
        // then append the constructor's own ordinary operands. This agrees with the layout from
        // `internRecipe`; fixed metadata occupies no payload slot. A normalized projection may
        // retain only one child's payload, which we handle before appending ordinary operands.
        auto recipeIndex = getConstructorRecipe(value, childRecipes);
        List<IRInst*> payload;
        for (Index i = 0; i < value->dependencies.getCount(); i++)
            payload.addRange(value->dependencies[i]->payloads.getValue(childRecipes[i]));

        auto inst = value->inst;
        // Projection normalization drops the unused half of a known combined resource. Its
        // payload must follow the projected recipe too, rather than retaining both halves.
        bool isProjection = inst->getOp() == kIROp_CombinedTextureSamplerGetTexture;
        if (inst->getOp() == kIROp_CombinedTextureSamplerGetSampler)
            isProjection = true;
        if (isProjection)
        {
            const auto& combined = recipes[childRecipes[0]];
            if (combined.key.op == kIROp_MakeCombinedTextureSampler)
            {
                Index offset = 0;
                if (inst->getOp() == kIROp_CombinedTextureSamplerGetSampler)
                    offset = recipes[combined.key.operands[0].getRecipe()].payloadTypes.getCount();
                List<IRInst*> projected;
                for (Index i = 0; i < recipes[recipeIndex].payloadTypes.getCount(); i++)
                    projected.add(payload[offset + i]);
                payload = _Move(projected);
            }
        }
        for (UInt i = 0; i < inst->getOperandCount(); i++)
        {
            if (isResourceOperand(inst, i))
                continue;
            auto operand = inst->getOperand(i);
            if (isDescriptorIndex(inst, i))
                payload.add(builder.emitCast(commonIndexType, operand));
            else if (!isFixedOperand(inst, i))
                payload.add(operand);
        }
        SLANG_RELEASE_ASSERT(payload.getCount() == recipes[recipeIndex].payloadTypes.getCount());
        if (auto existing = value->payloads.tryGetValue(recipeIndex))
        {
            // Projecting two combined choices can produce one array recipe with different
            // indices. Consider this example:
            //
            //     Texture2D<float4> textures[8];
            //     SamplerState s0, s1;
            //     float4 loadPair(bool c, uint i, uint j)
            //     {
            //         Sampler2D<float4> p = select(c,
            //             __makeCombinedTextureSampler(textures[i], s0),
            //             __makeCombinedTextureSampler(textures[j], s1));
            //         return p.Load(int3(0));
            //     }
            //
            // The SPIR-V implementation of combined `Load` extracts the image with
            // `CombinedTextureSamplerGetTexture`. Normalization finds the same texture-array
            // recipe in both alternatives, but their index payloads still differ. We merge those
            // payloads on the recipe of the combined value so the fetch uses the selected `i` or
            // `j`.
            SLANG_RELEASE_ASSERT(isProjection);
            auto condition = emitHasRecipe(builder, value->dependencies[0], childRecipes[0]);
            for (Index i = 0; i < payload.getCount(); i++)
            {
                auto replacement = emitValueSelect(builder, condition, payload[i], (*existing)[i]);
                selectedPayloads.add(replacement);
                (*existing)[i] = replacement;
            }
        }
        else
            value->payloads.add(recipeIndex, payload);
    }

    /// Emit acyclic replacement calculations after all parameter replacements have been allocated.
    ///
    /// Requires completed recipe and choice discovery, selector numbering, and
    /// replacement-parameter allocation. Completes the payload state of every graph value and the
    /// selector of every select and constructor that has a choice.
    void emitReplacementValues()
    {
        // A root is reconstructed from its IR value alone, and `createReplacementParams` has
        // allocated the complete ordinary state for the graph's non-entry resource block
        // parameters, including the selectors of their choices. Those replacements break loop
        // dependencies. `derivedValues` lists every other value after the ones it depends on, so
        // the state of its operands exists when we reach it. A select or constructor with a
        // choice defines the selector of that choice.
        for (auto value : values)
            if (value->isRoot)
                value->payloads[*value->recipes.begin()] = List<IRInst*>();
        for (auto value : derivedValues)
        {
            IRBuilder builder(value->inst);
            builder.setInsertBefore(value->inst);
            auto choice = value->choice;
            bool definesSelector = choice != nullptr;
            if (auto select = as<IRSelect>(value->inst))
            {
                auto onTrue = value->dependencies[0];
                auto onFalse = value->dependencies[1];
                if (definesSelector)
                    choice->selector = emitValueSelect(
                        builder,
                        select->getCondition(),
                        emitSelectOperandSelector(builder, value, onTrue),
                        emitSelectOperandSelector(builder, value, onFalse));
                for (auto recipe : value->recipes)
                {
                    auto& payload = value->payloads[recipe];
                    for (Index i = 0; i < recipes[recipe].payloadTypes.getCount(); i++)
                    {
                        auto truePayload = getPayloadOrDefault(builder, onTrue, recipe, i);
                        auto falsePayload = getPayloadOrDefault(builder, onFalse, recipe, i);
                        auto replacement = emitValueSelect(
                            builder,
                            select->getCondition(),
                            truePayload,
                            falsePayload);
                        if (replacement != truePayload)
                            if (replacement != falsePayload)
                                selectedPayloads.add(replacement);
                        payload.add(replacement);
                    }
                }
            }
            else
            {
                if (definesSelector)
                {
                    List<Index> operandAlternatives;
                    choice->selector = emitConstructorSelector(
                        builder,
                        value,
                        getOperandChoices(value),
                        operandAlternatives);
                }
                List<Index> childRecipes;
                addConstructorPayloads(builder, value, 0, childRecipes);
            }
        }
    }

    /// Move a selected resource's name to its ordinary state without naming constants or roots.
    void transferSelectedStateNames()
    {
        // For the same-array optimization, the selected index is in the first payload. For
        // choices between different recipes, the selected recipe is identified by the selector
        // of the value's choice, which takes the name of the first value that has one. We move
        // the original name hint to that ordinary value so an IR dump still identifies the state
        // corresponding to the programmer's resource variable, including across loop iterations.
        for (auto value : values)
        {
            if (value->isRoot)
                continue;
            auto nameHint = value->inst->findDecoration<IRNameHintDecoration>();
            if (!nameHint)
                continue;
            IRInst* replacement = nullptr;
            if (value->choice)
                replacement = value->choice->selector;
            else
            {
                auto recipe = *value->recipes.begin();
                const auto& payload = value->payloads.getValue(recipe);
                if (payload.getCount())
                    replacement = payload[0];
            }
            if (!replacement || as<IRConstant>(replacement))
                continue;
            if (replacement->findDecoration<IRNameHintDecoration>())
                continue;
            nameHint->removeFromParent();
            nameHint->insertAtStart(replacement);
        }
    }

    /// Replace each resource parameter's argument slot with its payload arguments, preceded by
    /// the selector of its block choice for the first member of that choice.
    ///
    /// Requires completed replacement state. Preserves ordinary arguments and structural loop
    /// operands.
    void rewriteBranchArguments()
    {
        // We rebuild complete branch argument lists from the saved parameter lists. That expands
        // each resource slot exactly once, even when two parameters received the same incoming
        // resource value, while preserving ordinary arguments and structural loop operands.
        // The selector of a block choice is passed in the slot of its first member, where
        // `createReplacementParams` placed the selector parameter.
        for (auto& entry : originalParams)
        {
            List<IRBlock*> predecessors;
            for (auto predecessor : entry.first->getPredecessors())
                predecessors.add(predecessor);
            for (Index predecessorIndex = 0; predecessorIndex < predecessors.getCount();
                 predecessorIndex++)
            {
                auto predecessor = predecessors[predecessorIndex];
                auto branch = cast<IRUnconditionalBranch>(predecessor->getTerminator());
                IRBuilder builder(branch);
                builder.setInsertBefore(branch);
                List<IRInst*> arguments;
                for (Index i = 0; i < entry.second.getCount(); i++)
                {
                    auto mapped = valueMap.tryGetValue(entry.second[i]);
                    if (!mapped)
                    {
                        arguments.add(branch->getArg((UInt)i));
                        continue;
                    }
                    auto destination = *mapped;
                    auto incoming = valueMap.getValue(branch->getArg((UInt)i));
                    SLANG_RELEASE_ASSERT(incoming == destination->dependencies[predecessorIndex]);
                    auto choice = destination->choice;
                    if (isFirstMemberOfBlockChoice(destination))
                        if (choice->alternatives.getCount() > 1)
                            arguments.add(emitIncomingSelector(builder, choice, predecessorIndex));
                    for (auto recipe : destination->recipes)
                        for (Index j = 0; j < recipes[recipe].payloadTypes.getCount(); j++)
                            arguments.add(getPayloadOrDefault(builder, incoming, recipe, j));
                }
                List<IRInst*> operands;
                auto fixedCount = branch->getOperandCount() - branch->getArgCount();
                for (UInt i = 0; i < fixedCount; i++)
                    operands.add(branch->getOperand(i));
                operands.addRange(arguments);
                auto replacement = builder.emitIntrinsicInst(
                    branch->getFullType(),
                    branch->getOp(),
                    (UInt)operands.getCount(),
                    operands.getBuffer());
                replacement->sourceLoc = branch->sourceLoc;
                branch->transferDecorationsTo(replacement);
                branch->removeAndDeallocate();
            }
        }
    }

    /// Emit the construction for one recipe using its ordinary payload values.
    ///
    /// Requires target validation by `canMaterializeConsumerRecipes` and payload values that
    /// dominate the builder's insertion point. `payloadIndex` identifies the first unread slot
    /// and advances by the number of payload values consumed by this recipe.
    IRInst* materializeRecipe(
        IRBuilder& builder,
        Index recipeIndex,
        const List<IRInst*>& payload,
        Index& payloadIndex)
    {
        // Each recursive child consumes its flattened payload slots before the following
        // operands, so we pass one shared payload and cursor through the recipe tree. Replacement
        // calculations and block parameters establish payload availability before consumer
        // rewriting.
        // Recipe discovery has finished, so recursive materialization cannot invalidate the key.
        const auto& key = recipes[recipeIndex].key;
        if (key.op == kIROp_Invalid)
            // `discoverGraph` accepts only module parameters, entry parameters and undefined
            // values as roots, and `mergeUndefinedResources` has moved each local undefined
            // resource to the entry block. Every root is therefore available at every
            // reconstruction, so no instruction is needed.
            return key.operands[0].getFixedValue();
        List<IRInst*> operands;
        for (const auto& operand : key.operands)
        {
            switch (operand.getFlavor())
            {
            case ResourceRecipeOperand::Flavor::None:
                SLANG_UNEXPECTED("A recipe operand must be initialized before materialization.");
            case ResourceRecipeOperand::Flavor::Resource:
                operands.add(
                    materializeRecipe(builder, operand.getRecipe(), payload, payloadIndex));
                break;
            case ResourceRecipeOperand::Flavor::Payload:
                operands.add(payload[payloadIndex++]);
                break;
            case ResourceRecipeOperand::Flavor::Fixed:
                operands.add(operand.getFixedValue());
                break;
            }
        }
        if (key.op == kIROp_GetElement)
        {
            // Selecting between array indices can introduce nonuniform indexing even when
            // each original index was constant. Unselected ordinary accesses keep their marker
            // policy; visiting a shared array root does not add capabilities to every access.
            if (selectedPayloads.contains(operands[1]))
                operands[1] = builder.emitNonUniformResourceIndexInst(operands[1]);
        }
        return builder
            .emitIntrinsicInst(key.type, key.op, (UInt)operands.getCount(), operands.getBuffer());
    }

    /// Return the alternative of `choice` identified by one constant value of its selector.
    Index findAlternativeForConstant(
        IRBuilder& builder,
        ResourceSelectionChoice* choice,
        IRInst* constant)
    {
        for (Index i = 0; i < choice->alternatives.getCount(); i++)
            if (getSelectorConstant(builder, choice, i) == constant)
                return i;
        SLANG_UNEXPECTED("A resource selector must name one of its analyzed alternatives.");
    }

    /// List the arms of each distinct choice with respect to the resource arguments of `consumer`
    /// that it decides, in the order of the first argument of each choice.
    List<ResourceChoiceArms> getConsumerArms(ResourceSelectionConsumer& consumer)
    {
        List<ResourceSelectionChoice*> argumentChoices;
        List<List<ResourceSelectionValue*>> choiceArguments;
        for (auto argument : consumer.arguments)
        {
            Index index = -1;
            // Arguments with the same selector must dispatch together. Give each fixed
            // argument its own position so it is materialized at that point in the dispatch.
            if (argument->choice)
                index = argumentChoices.indexOf(argument->choice);
            if (index < 0)
            {
                index = argumentChoices.getCount();
                argumentChoices.add(argument->choice);
                choiceArguments.add(List<ResourceSelectionValue*>());
            }
            choiceArguments[index].add(argument);
        }
        // Once all arguments for a choice are known, group alternatives that give
        // this consumer identical recipes for those arguments.
        List<ResourceChoiceArms> consumerArms;
        for (Index i = 0; i < argumentChoices.getCount(); i++)
            consumerArms.add(getChoiceArms(argumentChoices[i], choiceArguments[i]));
        return consumerArms;
    }

    /// Emit the resources that the arguments in `arms` have in `arm`, and map the original
    /// arguments to them in `environment`.
    void materializeArmArguments(
        IRBuilder& builder,
        const ResourceChoiceArms& arms,
        Index arm,
        IRCloneEnv& environment)
    {
        for (auto argument : arms.values)
        {
            auto recipe = getRecipeForAlternative(argument, arms.armAlternatives[arm]);
            Index payloadIndex = 0;
            auto resource = materializeRecipe(
                builder,
                recipe,
                argument->payloads.getValue(recipe),
                payloadIndex);
            environment.mapOldValToNew[argument->inst] = resource;
        }
    }

    /// Clone an operation with concrete resource arguments, dispatching each independent choice.
    ///
    /// Requires completed replacement state and validated recipes. `environment` must map the
    /// arguments in the entries of `consumerArms` before `choiceIndex` to their materialized
    /// resources. Returns the cloned operation or the block parameter merging its result; a
    /// conditional operation without a result returns null. Leaves the builder in the final merge
    /// block when dispatch is emitted, or at the insertion point after the cloned operation
    /// otherwise.
    ///
    /// On entry the builder must be inserting into the block that will receive the dispatch
    /// terminator — the split block at the top level, the current arm block during recursion.
    /// The emitted arm and merge blocks are spliced in contiguously starting immediately after
    /// that block, so the function's block list keeps definitions ahead of their uses for
    /// later IR passes.
    IRInst* emitConsumer(
        IRBuilder& builder,
        ResourceSelectionConsumer& consumer,
        const List<ResourceChoiceArms>& consumerArms,
        Index choiceIndex,
        IRCloneEnv& environment)
    {
        // Each level supplies the arguments decided by one choice. Once all arguments have
        // concrete resources in this environment, we can emit the consumer for this path.
        if (choiceIndex == consumerArms.getCount())
            return cloneInst(&environment, &builder, consumer.inst);
        const auto& arms = consumerArms[choiceIndex];
        auto armCount = arms.armAlternatives.getCount();
        if (armCount == 1)
        {
            // Every alternative gives this consumer the same resources. Supply them here
            // and continue with the next choice in the current block.
            materializeArmArguments(builder, arms, 0, environment);
            return emitConsumer(builder, consumer, consumerArms, choiceIndex + 1, environment);
        }

        auto choice = arms.choice;
        IRInst* condition = nullptr;
        // A constructed pair can have a larger abstract alternative set but only two reachable
        // choices when both components used the same condition. Scalar-select construction has
        // already removed the impossible combinations; we dispatch its two constant arms directly.
        if (auto select = as<IRSelect>(choice->selector))
        {
            if (as<IRConstant>(select->getTrueResult()))
                if (as<IRConstant>(select->getFalseResult()))
                {
                    // The two constants are the only alternatives this selector can name,
                    // and the arms are tested with the condition of the select, so
                    // `alternativeArms` stays empty.
                    ResourceChoiceArms selectedArms;
                    selectedArms.choice = choice;
                    selectedArms.values = arms.values;
                    selectedArms.armAlternatives.add(
                        findAlternativeForConstant(builder, choice, select->getTrueResult()));
                    selectedArms.armAlternatives.add(
                        findAlternativeForConstant(builder, choice, select->getFalseResult()));
                    return emitConsumerArms(
                        builder,
                        consumer,
                        consumerArms,
                        choiceIndex,
                        environment,
                        selectedArms,
                        select->getCondition());
                }
        }
        if (choice->alternatives.getCount() == 2)
            condition = emitSelectorEquals(
                builder,
                choice->selector,
                getSelectorConstant(builder, choice, arms.armAlternatives[0]));
        return emitConsumerArms(
            builder,
            consumer,
            consumerArms,
            choiceIndex,
            environment,
            arms,
            condition);
    }

    /// Emit the branch of `emitConsumer` for one choice: one arm per entry of
    /// `arms.armAlternatives`, an `if`/`else` on `condition` when it is given and a `switch` on
    /// the selector of the choice otherwise.
    IRInst* emitConsumerArms(
        IRBuilder& builder,
        ResourceSelectionConsumer& consumer,
        const List<ResourceChoiceArms>& consumerArms,
        Index choiceIndex,
        IRCloneEnv& environment,
        const ResourceChoiceArms& arms,
        IRInst* condition)
    {
        auto choice = arms.choice;
        auto armCount = arms.armAlternatives.getCount();

        auto after = builder.createBlock();
        List<IRBlock*> armBlocks;
        for (Index i = 0; i < armCount; i++)
        {
            armBlocks.add(builder.createBlock());
        }
        // The arms and their merge block are inserted right after the block being split
        // instead of being appended to the end of the function. The final merge block
        // receives the instructions that follow the split point, and later IR passes (most
        // notably the function cloner that call specialization uses) require every
        // definition to precede its uses in the block list; appending would place those
        // instructions' definitions after the existing blocks that use them. The inliner
        // keeps the same adjacency when it splits a block around an inlined call.
        IRBlock* insertAfterBlock = builder.getBlock();
        SLANG_ASSERT(insertAfterBlock && getParentFunc(insertAfterBlock) == func);
        for (auto armBlock : armBlocks)
        {
            armBlock->insertAfter(insertAfterBlock);
            insertAfterBlock = armBlock;
        }
        after->insertAfter(insertAfterBlock);
        if (condition)
            builder.emitIfElse(condition, armBlocks[0], armBlocks[1], after);
        else
        {
            // The generated selector identifies one of the analyzed alternatives. After the
            // explicit case tests fail, it must identify an alternative of the last arm, so that
            // arm can be the default without an additional invalid-selector path. Alternatives
            // that give this consumer's arguments the same recipes share an arm.
            List<IRInst*> cases;
            for (Index i = 0; i < arms.alternativeArms.getCount(); i++)
            {
                auto arm = arms.alternativeArms[i];
                if (arm + 1 == armCount)
                    continue;
                cases.add(getSelectorConstant(builder, choice, i));
                cases.add(armBlocks[arm]);
            }
            builder.emitSwitch(
                choice->selector,
                after,
                armBlocks.getLast(),
                (UInt)cases.getCount(),
                cases.getBuffer());
        }

        auto resultType = consumer.inst->getDataType();
        // Stores have no result type, while a void-returning call has `VoidType`. Both
        // execute in their selected arm and reach the merge without a result argument.
        bool hasResult = false;
        if (resultType)
            hasResult = resultType->getOp() != kIROp_VoidType;
        for (Index i = 0; i < armCount; i++)
        {
            builder.setInsertInto(armBlocks[i]);
            // Inherit resources chosen at earlier levels. Keep this arm's bindings local
            // so the next arm can bind the same arguments to different resources.
            IRCloneEnv armEnvironment;
            armEnvironment.parent = &environment;
            materializeArmArguments(builder, arms, i, armEnvironment);
            auto result =
                emitConsumer(builder, consumer, consumerArms, choiceIndex + 1, armEnvironment);
            if (hasResult)
                builder.emitBranch(after, 1, &result);
            else
                builder.emitBranch(after);
        }
        builder.setInsertInto(after);
        if (hasResult)
            return builder.emitParam(resultType);
        return nullptr;
    }

    /// Replace a consumer's result in IR uses and cached ordinary replacement state.
    ///
    /// Requires matching data types and a replacement that dominates all rewritten uses after the
    /// caller completes its control-flow changes. The caller must update these references before
    /// deleting `original` or reusing cached state.
    void replaceConsumerResult(IRInst* original, IRInst* replacement)
    {
        // Selectors and payloads can refer directly to a consumer result. Consider this example:
        //
        //     Texture2D<float4> first, second;
        //     SamplerState samplers[4];
        //     [noinline]
        //     int getIndex(Texture2D<float4> texture)
        //     {
        //         return int(asuint(texture.Load(int3(0)).x) & 3u);
        //     }
        //     float4 sampleSelected(bool condition, float2 uv)
        //     {
        //         Texture2D<float4> t = select(condition, first, second);
        //         int index = getIndex(t);
        //         Sampler2D<float4> pair = __makeCombinedTextureSampler(t, samplers[index]);
        //         return pair.SampleLevel(uv, 0);
        //     }
        //
        // We cache the call's result as the sampler-array payload before rewriting consumers.
        // Replacing registered `IRUse` edges does not update those C++ pointers. We must also
        // replace the cached index before deleting the call, or later reconstruction would use
        // the removed instruction. Boolean folds can similarly leave a selector pointing directly
        // to an earlier consumer result. The selected-payload classification follows that value.
        SLANG_RELEASE_ASSERT(original);
        SLANG_RELEASE_ASSERT(replacement);
        SLANG_RELEASE_ASSERT(original->getDataType() == replacement->getDataType());
        original->replaceUsesWith(replacement);

        // One scan updates this graph's cached selectors and payload slots for the original
        // consumer, regardless of how many operation copies its dispatch emitted. This also works
        // when a later consumer was rewritten first: its emitted IR uses follow the replacement.
        for (auto choice : choices)
            if (choice->selector == original)
                choice->selector = replacement;
        for (auto value : values)
            for (auto& entry : value->payloads)
                for (auto& payload : entry.second)
                    if (payload == original)
                        payload = replacement;
        if (selectedPayloads.contains(original))
        {
            selectedPayloads.remove(original);
            selectedPayloads.add(replacement);
        }
    }

    /// Replace one terminal operation at its execution point and merge only its ordinary result.
    void rewriteConsumer(ResourceSelectionConsumer& consumer)
    {
        bool requiresDispatch = false;
        auto consumerArms = getConsumerArms(consumer);
        for (const auto& arms : consumerArms)
            if (arms.armAlternatives.getCount() > 1)
                requiresDispatch = true;
        if (requiresDispatch)
        {
            // Introducing divergent execution can change implicit derivatives. We still perform
            // resource legalization, including for implicit samples, and issue a targeted warning.
            // Speculatively executing all arms would access unselected descriptors and cannot be
            // used for writes. A future extension can compute gradients before dispatch for
            // recognized sampling operations; bias, comparison, and LOD queries need their own
            // semantic lowering. No purity annotation establishes derivative independence.
            diagnoseResourceSelectionDispatch(codeGenContext, consumer.inst);
        }
        auto original = consumer.inst;
        auto block = cast<IRBlock>(original->getParent());
        IRBuilder builder(original);
        IRBlock* temporaryContinuation = nullptr;
        if (requiresDispatch)
        {
            // We split at the operation, after all ordinary argument calculations. The original
            // continuation remains shared by all arms, so no unrelated work is duplicated.
            // The continuation is appended at the end of the block list rather than adjacent to
            // the split block, which is safe for two reasons. It is transient: every
            // instruction after `original` is moved into the final merge block, and `original`
            // itself is deallocated alongside the now-empty continuation before this function
            // returns, so no later IR pass observes the out-of-order placement. And because
            // the split point follows all argument calculations, nothing emitted while the
            // continuation sits out of order can reference an instruction inside the moved
            // tail.
            auto continuation = builder.createBlock();
            func->addBlock(continuation);
            temporaryContinuation = continuation;
            for (auto inst = original; inst;)
            {
                auto next = inst->getNextInst();
                inst->insertAtEnd(continuation);
                inst = next;
            }
            builder.setInsertInto(block);
            IRCloneEnv environment;
            auto replacement = emitConsumer(builder, consumer, consumerArms, 0, environment);
            if (replacement)
                replaceConsumerResult(original, replacement);

            // The final dispatch merge already dominates the continuation. We append the
            // remaining instructions to that merge rather than adding an empty forwarding
            // block and branch, so the simple case matches a hand-written conditional at -O0.
            auto merge = builder.getBlock();
            for (auto inst = original->getNextInst(); inst;)
            {
                auto next = inst->getNextInst();
                inst->insertAtEnd(merge);
                inst = next;
            }
        }
        else
        {
            builder.setInsertBefore(original);
            IRCloneEnv environment;
            auto replacement = emitConsumer(builder, consumer, consumerArms, 0, environment);
            if (replacement)
                replaceConsumerResult(original, replacement);
        }
        original->removeAndDeallocate();
        if (temporaryContinuation)
            temporaryContinuation->removeAndDeallocate();
    }

    /// Delete replaced instructions after their external uses are rewritten, retaining roots.
    void removeResourceGraph()
    {
        // Selection cycles can still reference each other even after all terminal consumers
        // have been replaced. We unlink operands of every replaced instruction before deallocating
        // any of them, so deleting a loop parameter cannot leave a dangling use in another node.
        // The late-IR contract also excludes external users of these instructions' owned metadata,
        // so deleting their owned subtrees cannot leave a dangling metadata reference.
        for (auto value : values)
        {
            if (value->isRoot)
                continue;
            for (UInt i = 0; i < value->inst->getOperandCount(); i++)
                value->inst->setOperand(i, nullptr);
        }
        for (auto value : values)
            if (!value->isRoot)
                value->inst->removeAndDeallocate();
    }
};

/// Replace the `LoadFromUninitializedMemory` instructions of each resource type in `func` with
/// one such instruction in the entry block. Returns whether `func` changed.
///
/// Consider this example, in which neither arm writes the texture field:
///
///     struct S { Texture2D<float4> texture; int kind; }
///     S t;
///     if (c) { S a; a.kind = 1; t = a; } else { S b; b.kind = 2; t = b; }
///     use(t.texture);
///
/// SSA construction gives the merged field one incoming `LoadFromUninitializedMemory` per arm. Each
/// of them may evaluate to an arbitrary value, so choosing one value for all of them, and for all
/// of their uses, only removes behaviors. The merge then receives the same value from every arm,
/// so it is not a resource selection, and every reconstruction can refer to that value. Without
/// the merge, a call that takes several such fields would be dispatched once per combination of
/// them. A combined texture-sampler built from undefined parts benefits the same way: constructors
/// with the same operands share a recipe.
bool mergeUndefinedResources(IRFunc* func)
{
    List<IRInst*> undefinedResources;
    for (auto block : func->getBlocks())
        for (auto inst : block->getChildren())
            if (as<IRLoadFromUninitializedMemory>(inst))
                if (isResourceType(inst->getDataType()))
                    undefinedResources.add(inst);

    bool changed = false;
    auto entryBlock = func->getFirstBlock();
    Dictionary<IRType*, IRInst*> representatives;
    for (auto inst : undefinedResources)
    {
        auto type = inst->getDataType();
        if (auto representative = representatives.tryGetValue(type))
        {
            inst->replaceUsesWith(*representative);
            inst->removeAndDeallocate();
            changed = true;
            continue;
        }
        representatives.add(type, inst);
        if (inst->getParent() == entryBlock)
            continue;
        inst->insertBefore(entryBlock->getFirstOrdinaryInst());
        changed = true;
    }
    return changed;
}
} // namespace

bool specializeResourceSelections(CodeGenContext* codeGenContext, IRModule* module)
{
    // Resource-array indexing and the emitted reconstruction operations obey Khronos rules.
    // WGSL requires separate validation of its resource-array and uniformity restrictions.
    if (!isKhronosTarget(codeGenContext->getTargetReq()))
        return false;
    bool changed = false;
    for (auto global : module->getGlobalInsts())
    {
        auto func = as<IRFunc>(global);
        if (!func)
            continue;
        // Generic assembly replaces the emitted function implementation. Ordinary dispatch
        // blocks inserted into such a function would not define the behavior of that assembly.
        // Its conditional resource computations remain intact for the other steps in
        // `specializeResourceUsage` and the target's later unsupported-instruction checks.
        if (hasGenericAssemblyImplementation(func))
            continue;
        changed |= mergeUndefinedResources(func);
        OrderedHashSet<IRInst*> candidates;
        for (auto block : func->getBlocks())
            for (auto inst : block->getChildren())
                if (ResourceSelectionContext::isSelection(inst))
                    candidates.add(inst);
        while (candidates.getCount())
        {
            auto candidate = *candidates.begin();
            candidates.remove(candidate);
            ResourceSelectionContext context;
            context.codeGenContext = codeGenContext;
            context.func = func;
            if (!context.tryRewrite(candidate))
                continue;
            // The component rewrite can remove several saved candidates. We erase their
            // addresses before the next iteration; no later candidate dereferences deleted IR.
            for (auto value : context.values)
                candidates.remove(value->inst);
            changed = true;
        }
    }
    return changed;
}
} // namespace Slang
