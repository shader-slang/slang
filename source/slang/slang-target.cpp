// slang-target.cpp
#include "slang-target.h"

#include "compiler-core/slang-artifact-desc-util.h"
#include "core/slang-type-text-util.h"
#include "slang-compiler.h"
#include "slang/layout-and-binding/slang-type-layout.h"

namespace Slang
{

bool isHLSLBasedTarget(CodeGenTarget target)
{
    // We identify targets that require the HLSL emission rules. DXBC and DXIL compilation,
    // including their assembly variants, passes emitted HLSL to a downstream compiler.
    switch (target)
    {
    case CodeGenTarget::HLSL:
    case CodeGenTarget::DXBytecode:
    case CodeGenTarget::DXBytecodeAssembly:
    case CodeGenTarget::DXIL:
    case CodeGenTarget::DXILAssembly:
        return true;
    default:
        return false;
    }
}

bool isHeterogeneousTarget(CodeGenTarget target)
{
    return ArtifactDescUtil::makeDescForCompileTarget(asExternal(target)).style ==
           ArtifactStyle::Host;
}

bool doesTargetSupportClassInstances(TargetRequest* targetReq)
{
    // The targets that generate host code are the ones that `TargetRequest::getTargetCaps` gives
    // `cpu_host_cpp` or `cpu_host_llvm`. We test the target and not its capabilities, because
    // the capabilities also hold what the user adds with `-capability`: a target that has no
    // capability of its own, such as the Slang VM, has `cpu_host` after `-capability cpu_host`.
    switch (targetReq->getTarget())
    {
    case CodeGenTarget::HostCPPSource:
    case CodeGenTarget::HostExecutable:
    case CodeGenTarget::HostSharedLibrary:
    case CodeGenTarget::HostHostCallable:
    case CodeGenTarget::HostObjectCode:
    case CodeGenTarget::HostLLVMIR:
        return true;
    default:
        return false;
    }
}

bool doesTargetSupportArrayObjects(TargetRequest* targetReq)
{
    return doesTargetSupportClassInstances(targetReq) && !isCPUTargetViaLLVM(targetReq);
}

void printDiagnosticArg(StringBuilder& sb, CodeGenTarget val)
{
    UnownedStringSlice name = TypeTextUtil::getCompileTargetName(asExternal(val));
    name = name.getLength() ? name : toSlice("<unknown>");
    sb << name;
}

//
// TargetRequest
//

TargetRequest::TargetRequest(Linkage* linkage, CodeGenTarget format)
    : linkage(linkage)
{
    optionSet = linkage->m_optionSet.copyWithoutLevelLocalOptions();
    optionSet.add(CompilerOptionName::Target, format);
}

TargetRequest::TargetRequest(const TargetRequest& other)
    : RefObject(), linkage(other.linkage), optionSet(other.optionSet)
{
}


Session* TargetRequest::getSession()
{
    return linkage->getSessionImpl();
}

HLSLToVulkanLayoutOptions* TargetRequest::getHLSLToVulkanLayoutOptions()
{
    // Layout code can ask for these options from multiple threads; initialize them once.
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!hlslToVulkanOptions)
    {
        hlslToVulkanOptions = new HLSLToVulkanLayoutOptions();
        hlslToVulkanOptions->loadFromOptionSet(optionSet);
    }
    return hlslToVulkanOptions.get();
}

void TargetRequest::setTargetCaps(CapabilitySet capSet)
{
    // Some callers precompute capabilities while others read them during layout/codegen.
    std::lock_guard<std::mutex> lock(m_mutex);
    cookedCapabilities = capSet;
}

CapabilitySet TargetRequest::getTargetCaps()
{
    // Capabilities are derived lazily and shared across entry-point compiles for the same target.
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!cookedCapabilities.isEmpty())
        return cookedCapabilities;

    // The full `CapabilitySet` for the target will be computed
    // from the combination of the code generation format, and
    // the profile.
    //
    // Note: the preofile might have been set in a way that is
    // inconsistent with the output code format of SPIR-V, but
    // a profile of Direct3D Shader Model 5.1. In those cases,
    // the format should always override the implications in
    // the profile.
    //
    // TODO: This logic isn't currently taking int account
    // the information in the profile, because the current
    // `CapabilityAtom`s that we support don't include any
    // of the details there (e.g., the shader model versions).
    //
    // Eventually, we'd want to have a rich set of capability
    // atoms, so that most of the information about what operations
    // are available where can be directly encoded on the declarations.

    List<CapabilityName> atoms;

    // If the user specified a explicit profile, we should pull
    // a corresponding atom representing the target version from the profile.
    CapabilitySet profileCaps = optionSet.getProfile().getCapabilityName();

    bool isGLSLTarget = false;
    switch (getTarget())
    {
    case CodeGenTarget::GLSL:
        isGLSLTarget = true;
        atoms.add(CapabilityName::glsl);
        break;
    case CodeGenTarget::SPIRV:
    case CodeGenTarget::SPIRVAssembly:
        if (getOptionSet().shouldEmitSPIRVDirectly())
        {
            // Default to SPIRV 1.5 if the user has not specified a target version.
            bool hasTargetVersionAtom = false;
            if (!profileCaps.isEmpty())
            {
                profileCaps.join(CapabilitySet(CapabilityName::spirv_1_0));
                for (const auto& profileCapAtomSet : profileCaps.getAtomSets())
                {
                    for (auto atom : profileCapAtomSet)
                    {
                        // SPIR-V code-gen path: pull only SPIR-V version atoms from the profile.
                        if (isSpirvVersionAtom(asAtom(atom)))
                        {
                            atoms.add((CapabilityName)atom);
                            hasTargetVersionAtom = true;
                        }
                    }
                }
            }
            if (!hasTargetVersionAtom)
            {
                atoms.add(CapabilityName::spirv_1_5);
            }
            // If the user specified any SPIR-V extensions in the profile,
            // pull them in.
            for (const auto& profileCapAtomSet : profileCaps.getAtomSets())
            {
                for (auto atom : profileCapAtomSet)
                {
                    if (isSpirvExtensionAtom(asAtom(atom)))
                    {
                        atoms.add((CapabilityName)atom);
                        hasTargetVersionAtom = true;
                    }
                }
            }
        }
        else
        {
            isGLSLTarget = true;
            atoms.add(CapabilityName::glsl);
            profileCaps.addSpirvVersionFromOtherAsGlslSpirvVersion(profileCaps);
        }
        break;

    case CodeGenTarget::HLSL:
    case CodeGenTarget::DXBytecode:
    case CodeGenTarget::DXBytecodeAssembly:
    case CodeGenTarget::DXIL:
    case CodeGenTarget::DXILAssembly:
        atoms.add(CapabilityName::hlsl);
        break;

    case CodeGenTarget::CSource:
        atoms.add(CapabilityName::c);
        break;

    case CodeGenTarget::CPPSource:
    case CodeGenTarget::CPPHeader:
    case CodeGenTarget::PyTorchCppBinding:
    case CodeGenTarget::ShaderSharedLibrary:
    case CodeGenTarget::ShaderHostCallable:
    case CodeGenTarget::ShaderObjectCode:
    case CodeGenTarget::ShaderLLVMIR:
        if (isCPUTargetViaLLVM(this))
        {
            atoms.add(CapabilityName::cpu_kernel_llvm);
        }
        else
        {
            atoms.add(CapabilityName::cpu_kernel_cpp);
        }
        break;

    // Host code is generated as host C++ unless it goes through LLVM. Each backend has one
    // target for host code and one for a kernel: `cpu_host_cpp` and `cpu_kernel_cpp`,
    // which the capability `cpp` covers together, and `cpu_host_llvm` and `cpu_kernel_llvm`,
    // which the capability `llvm` covers together. The capability `cpu_host` covers the two
    // host targets. Every class requires `cpu_host`, so these are the targets for which the
    // compiler generates the reference counting of class instances; see
    // `doesTargetSupportClassInstances`.
    case CodeGenTarget::HostCPPSource:
    case CodeGenTarget::HostExecutable:
    case CodeGenTarget::HostSharedLibrary:
    case CodeGenTarget::HostHostCallable:
    case CodeGenTarget::HostObjectCode:
    case CodeGenTarget::HostLLVMIR:
        SLANG_ASSERT(doesTargetSupportClassInstances(this));
        if (isCPUTargetViaLLVM(this))
        {
            atoms.add(CapabilityName::cpu_host_llvm);
        }
        else
        {
            atoms.add(CapabilityName::cpu_host_cpp);
        }
        break;

    case CodeGenTarget::CUDASource:
    case CodeGenTarget::CUDAHeader:
    case CodeGenTarget::PTX:
        atoms.add(CapabilityName::cuda);
        break;

    case CodeGenTarget::Metal:
    case CodeGenTarget::MetalLib:
    case CodeGenTarget::MetalLibAssembly:
        atoms.add(CapabilityName::metal);
        break;

    case CodeGenTarget::WGSLSPIRV:
    case CodeGenTarget::WGSLSPIRVAssembly:
    case CodeGenTarget::WGSL:
        atoms.add(CapabilityName::wgsl);
        break;

    default:
        break;
    }

    CapabilitySet targetCap = CapabilitySet(atoms);

    if (profileCaps.atLeastOneSetImpliedInOther(targetCap) ==
        CapabilitySet::ImpliesReturnFlags::Implied)
        targetCap.join(profileCaps);

    for (auto atomVal : optionSet.getArray(CompilerOptionName::Capability))
    {
        CapabilitySet toAdd;
        switch (atomVal.kind)
        {
        case CompilerOptionValueKind::Int:
            toAdd = CapabilitySet(CapabilityName(atomVal.intValue));
            break;
        case CompilerOptionValueKind::String:
            toAdd = CapabilitySet(findCapabilityName(atomVal.stringValue.getUnownedSlice()));
            break;
        }

        if (isGLSLTarget)
            targetCap.addSpirvVersionFromOtherAsGlslSpirvVersion(toAdd);

        if (!targetCap.isIncompatibleWith(toAdd))
            targetCap.join(toAdd);
    }

    cookedCapabilities = targetCap;

    SLANG_ASSERT(!cookedCapabilities.isInvalid());

    return cookedCapabilities;
}


TypeLayout* TargetRequest::getTypeLayout(Type* type, slang::LayoutRules rules)
{
    SLANG_AST_BUILDER_RAII(getLinkage()->getASTBuilder());

    // TODO: We are not passing in a `ProgramLayout` here, although one
    // is nominally required to establish the global ordering of
    // generic type parameters, which might be referenced from field types.
    //
    // The solution here is to make sure that the reflection data for
    // uses of global generic/existential types does *not* include any
    // kind of index in that global ordering, and just refers to the
    // parameter instead (leaving the user to figure out how that
    // maps to the ordering via some API on the program layout).
    //
    auto layoutContext = getInitialLayoutContextForTarget(this, nullptr, rules);

    RefPtr<TypeLayout> result;
    auto key = TypeLayoutKey{type, rules};
    if (getTypeLayouts().tryGetValue(key, result))
        return result.Ptr();
    result = createTypeLayout(layoutContext, type);
    getTypeLayouts()[key] = result;
    return result.Ptr();
}

} // namespace Slang
