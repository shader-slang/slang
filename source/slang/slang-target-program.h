// slang-target-program.h
#pragma once

//
// This file declares the `TargetProgram` class, which is
// primarily used to cache generated target code for a
// linked program/binary and/or its entry points.
//

#include "core/slang-smart-pointer.h"
#include "slang-hlsl-to-vulkan-layout-options.h"
#include "slang-linkable.h"
#include "slang-target.h"
#include "slang/ir/slang-ir.h"

#include <mutex>

namespace Slang
{

struct TargetEntryPoint;

/// A `TargetProgram` represents a `ComponentType` specialized for a particular `TargetRequest`
///
/// TODO: This should probably be renamed to `TargetComponentType`.
///
/// By binding a component type to a specific target, a `TargetProgram` allows
/// for things like layout to be computed, that fundamentally depend on
/// the choice of target.
///
/// A `TargetProgram` handles request for compiled kernel code for
/// entry point functions. In practice, kernel code can only be
/// correctly generated when the underlying `ComponentType` is "fully linked"
/// (has no remaining unsatisfied requirements).
///
class TargetProgram : public RefObject
{
public:
    TargetProgram(ComponentType* componentType, TargetRequest* targetReq);

    /// Get the underlying program
    ComponentType* getProgram() { return m_program; }

    /// Get the underlying target
    TargetRequest* getTargetReq() { return m_targetReq; }

    /// Get the layout for the program on the target.
    ///
    /// If this is the first time the layout has been
    /// requested, report any errors that arise during
    /// layout to the given `sink`. Returns null if layout
    /// reported errors, on this request or an earlier one.
    ///
    ProgramLayout* getOrCreateLayout(DiagnosticSink* sink);

    /// Get the existing layout for the program on the target, if already created.
    ///
    ProgramLayout* getExistingLayout() { return m_layout; }

    /// Returns an occurrence and its target layout after getOrCreateLayout() has completed.
    /// The record belongs to the existing ProgramLayout, which also supplies reflection.
    const TargetEntryPoint& getEntryPoint(Index index) const;

    /// Get the compiled code for an entry point on the target.
    ///
    /// If this is the first time that code generation has
    /// been requested, report any errors that arise during
    /// code generation to the given `sink`.
    ///
    IArtifact* getOrCreateEntryPointResult(Int entryPointIndex, DiagnosticSink* sink);
    IArtifact* getOrCreateWholeProgramResult(DiagnosticSink* sink);

    IArtifact* getExistingWholeProgramResult()
    {
        // These accessors can race a worker thread publishing the cached whole-program result.
        std::lock_guard<std::mutex> lock(m_resultCacheMutex);
        return m_wholeProgramResult;
    }
    /// Get the compiled code for an entry point on the target.
    ///
    /// This routine assumes that `getOrCreateEntryPointResult`
    /// has already been called previously.
    ///
    IArtifact* getExistingEntryPointResult(Int entryPointIndex)
    {
        // Guard both the cache read and the bounds check because the array is resized lazily.
        std::lock_guard<std::mutex> lock(m_resultCacheMutex);
        if (entryPointIndex < 0 || entryPointIndex >= m_entryPointResults.getCount())
            return nullptr;
        return m_entryPointResults[entryPointIndex];
    }

    IArtifact* _createWholeProgramResult(
        DiagnosticSink* sink,
        EndToEndCompileRequest* endToEndReq = nullptr);

    /// Internal helper for `getOrCreateEntryPointResult`.
    ///
    /// This is used so that command-line and API-based
    /// requests for code can bottleneck through the same place.
    ///
    /// Shouldn't be called directly by most code.
    ///
    IArtifact* _createEntryPointResult(
        Int entryPointIndex,
        DiagnosticSink* sink,
        EndToEndCompileRequest* endToEndReq = nullptr);

    RefPtr<IRModule> getOrCreateIRModuleForLayout(DiagnosticSink* sink);

    RefPtr<IRModule> getExistingIRModuleForLayout() { return m_irModuleForLayout; }

    CompilerOptionSet& getOptionSet() { return m_optionSet; }

    HLSLToVulkanLayoutOptions* getHLSLToVulkanLayoutOptions()
    {
        return m_targetReq->getHLSLToVulkanLayoutOptions();
    }

    bool shouldEmitSPIRVDirectly()
    {
        return isSPIRV(m_targetReq->getTarget()) && getOptionSet().shouldEmitSPIRVDirectly();
    }

private:
    RefPtr<IRModule> createIRModuleForLayout(DiagnosticSink* sink);

    /// Seed this program's options with the session's and then the target's `DownstreamArgs`.
    /// The constructor's `overrideWith` of the program's own options then appends the program's
    /// entries, so Slang combines session, target and program arguments in that order, without
    /// any of them merged. `DownstreamArgs` is level-local (see
    /// `CompilerOptionSet::isLevelLocal`), so the levels are combined only here.
    void composeDownstreamArgs();

    // The program being compiled or laid out
    ComponentType* m_program;

    // The target that code/layout will be generated for
    TargetRequest* m_targetReq;

    // The computed layout, if it has been generated yet
    RefPtr<ProgramLayout> m_layout;

    // Whether generating `m_layout` reported errors
    bool m_layoutHasErrors = false;

    CompilerOptionSet m_optionSet;
    // Parallel backend emission shares these lazy result caches across threads.
    mutable std::mutex m_resultCacheMutex;

    // Generated compile results for each entry point
    // in the parent `Program` (indexing matches
    // the order they are given in the `Program`)
    ComPtr<IArtifact> m_wholeProgramResult;
    List<ComPtr<IArtifact>> m_entryPointResults;

    RefPtr<IRModule> m_irModuleForLayout;
};

/// Given a target request returns which (if any) intermediate source language is required
/// to produce it.
///
/// If no intermediate source language is required, will return SourceLanguage::Unknown
SourceLanguage getIntermediateSourceLanguageForTarget(TargetProgram* req);

} // namespace Slang
