#include "slang-ir-entry-point-decorations.h"

#include "compiler-core/slang-diagnostic-sink.h"
#include "core/slang-signal.h"
#include "core/slang-string.h"
#include "core/slang-type-text-util.h"
#include "slang-compiler.h"
#include "slang-ir-insts.h"
#include "slang-ir-util.h"
#include "slang-ir.h"
#include "slang-options.h"
#include "slang-profile.h"
#include "slang-rich-diagnostics.h"

namespace Slang
{

class CheckEntryPointDecorationsContext
{
public:
    CheckEntryPointDecorationsContext(IRModule* module, CodeGenTarget target, DiagnosticSink* sink)
        : m_module(module), m_target(target), m_sink(sink)
    {
    }

    void check()
    {
        for (auto inst : m_module->getGlobalInsts())
        {
            const auto func = as<IRFunc>(inst);
            if (!func)
                continue;
            const auto entryPointDecoration = func->findDecoration<IREntryPointDecoration>();
            if (!entryPointDecoration)
                continue;

            checkEntryPoint(func, entryPointDecoration->getProfile().getStage());
        }
    }

private:
    void checkEntryPoint(IRFunc* entryPoint, Stage stage)
    {
        for (auto decoration : entryPoint->getDecorations())
        {
            if (auto outputTopologyDecoration = as<IROutputTopologyDecoration>(decoration))
            {
                checkOutputTopologyDecoration(outputTopologyDecoration, stage);
            }
            else if (auto postDepthCoverage = as<IRPostDepthCoverageDecoration>(decoration))
            {
                checkPostDepthCoverageDecoration(postDepthCoverage);
            }
        }
        checkMetalThreadGroupSizeSpecConst(entryPoint);
    }

    // Metal cannot take the threadgroup size from a function constant, and reflection reports it as
    // 0, so we warn unless [metal_runtime_threads_per_threadgroup] states that the host dispatches
    // it.
    void checkMetalThreadGroupSizeSpecConst(IRFunc* entryPoint)
    {
        if (!isMetalTarget(m_target))
            return;
        if (entryPoint->findDecoration<IRMetalRuntimeThreadsPerThreadgroupDecoration>() ||
            !isMetalThreadGroupSizeSetByDispatch(entryPoint))
            return;

        auto numThreads = entryPoint->findDecoration<IRNumThreadsDecoration>();
        SLANG_ASSERT(numThreads);
        m_sink->diagnose(Diagnostics::MetalThreadGroupSizeFromSpecializationConstant{
            .location = numThreads->sourceLoc});
    }

    // `[postdepthcoverage]` only lowers to an execution mode on the Khronos targets (SPIR-V and
    // GLSL). On any other target the decoration is silently dropped, which would leave a shader
    // that reads `SV_Coverage` running with ordinary pre-depth coverage — a different result with
    // no compile-time signal. Warn so that mismatch is visible rather than silent.
    void checkPostDepthCoverageDecoration(IRPostDepthCoverageDecoration* decoration)
    {
        if (isKhronosTarget(m_target))
            return;
        m_sink->diagnose(Diagnostics::PostDepthCoverageTargetNotSupported{
            .target = String(TypeTextUtil::getCompileTargetName(SlangCompileTarget(m_target))),
            .location = decoration->sourceLoc});
    }

    void checkOutputTopologyDecoration(IROutputTopologyDecoration* decoration, Stage stage)
    {
        const auto outputTopologyType = OutputTopologyType(decoration->getTopologyType());
        if (stage == Stage::Domain || stage == Stage::Hull)
        {
            if (outputTopologyType != OutputTopologyType::Point &&
                outputTopologyType != OutputTopologyType::Line &&
                outputTopologyType != OutputTopologyType::TriangleCW &&
                outputTopologyType != OutputTopologyType::TriangleCCW)
            {
                diagnoseInvalidStageOutputTopology(
                    decoration,
                    stage,
                    "'point', 'line', 'triangle_cw', 'triangle_ccw'");
            }
            return;
        }

        if (stage == Stage::Mesh)
        {
            if (isTargetGLSL() || isTargetSPIRV() || isTargetMetal())
            {
                if (outputTopologyType != OutputTopologyType::Point &&
                    outputTopologyType != OutputTopologyType::Line &&
                    outputTopologyType != OutputTopologyType::Triangle)
                {
                    diagnoseInvalidMeshStageOutputTopology(
                        decoration,
                        "'point', 'line', 'triangle'");
                }
            }
            else if (isTargetHLSL())
            {
                if (outputTopologyType != OutputTopologyType::Line &&
                    outputTopologyType != OutputTopologyType::Triangle)
                {
                    diagnoseInvalidMeshStageOutputTopology(decoration, "'line', 'triangle'");
                }
            }
            else
            {
                SLANG_UNEXPECTED("Invalid compilation target for mesh stage");
            }
        }
    }

    void diagnoseInvalidStageOutputTopology(
        IROutputTopologyDecoration* decoration,
        Stage stage,
        String validTopologies)
    {
        auto stageName = getStageName(stage);
        m_sink->diagnose(Diagnostics::InvalidStageOutputTopology{
            .topology = String(decoration->getTopology()->getStringSlice()),
            .stage = String(stageName ? stageName : "unknown"),
            .validTopologies = validTopologies,
            .location = decoration->sourceLoc});
    }

    void diagnoseInvalidMeshStageOutputTopology(
        IROutputTopologyDecoration* decoration,
        String validTopologies)
    {
        m_sink->diagnose(Diagnostics::InvalidMeshStageOutputTopology{
            .topology = String(decoration->getTopology()->getStringSlice()),
            .target = String(TypeTextUtil::getCompileTargetName(SlangCompileTarget(m_target))),
            .validTopologies = validTopologies,
            .location = decoration->sourceLoc});
    }

    bool isTargetHLSL() const { return m_target == CodeGenTarget::HLSL; }

    bool isTargetGLSL() const { return m_target == CodeGenTarget::GLSL; }

    bool isTargetSPIRV() const
    {
        return m_target == CodeGenTarget::SPIRV || m_target == CodeGenTarget::SPIRVAssembly;
    }

    bool isTargetMetal() const
    {
        return m_target == CodeGenTarget::Metal || m_target == CodeGenTarget::MetalLib ||
               m_target == CodeGenTarget::MetalLibAssembly;
    }

    IRModule* m_module;
    const CodeGenTarget m_target;
    DiagnosticSink* m_sink;
};

void checkEntryPointDecorations(IRModule* module, CodeGenTarget target, DiagnosticSink* sink)
{
    CheckEntryPointDecorationsContext(module, target, sink).check();
}

OutputTopologyType convertOutputTopologyStringToEnum(String rawOutputTopology)
{
    auto name = rawOutputTopology.toLower();

    OutputTopologyType outputTopologyType = OutputTopologyType::Unknown;

#define CASE(ID, NAME)                               \
    if (name == String(#NAME).toLower())             \
    {                                                \
        outputTopologyType = OutputTopologyType::ID; \
    }                                                \
    else

    OUTPUT_TOPOLOGY_TYPES(CASE)
#undef CASE
    {
        outputTopologyType = OutputTopologyType::Unknown;
        // no match
    }
    return outputTopologyType;
}

} // namespace Slang
