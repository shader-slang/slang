// slang-code-gen.cpp
#include "slang-code-gen.h"

#include "compiler-core/slang-slice-allocator.h"
#include "core/slang-platform.h"
#include "core/slang-type-convert-util.h"
#include "core/slang-type-text-util.h"
#include "slang-compiler.h"
#include "slang-rich-diagnostics.h"
#include "slang/emission/slang-emit-cuda.h"         // for `CUDAExtensionTracker`
#include "slang/emission/slang-emit-llvm.h"         // for `doesTargetRequireLinkingWithCRT`
#include "slang/emission/slang-emit-metal.h"        // for `MetalExtensionTracker`
#include "slang/emission/slang-extension-tracker.h" // for `ShaderExtensionTracker`

// TODO: The "artifact" system is a scourge.
#include "compiler-core/slang-artifact-desc-util.h"
#include "compiler-core/slang-artifact-impl.h"
#include "compiler-core/slang-artifact-util.h"
#include "slang-artifact-output-util.h"

namespace Slang
{

EndToEndCompileRequest* CodeGenContext::isPassThroughEnabled()
{
    auto endToEndReq = isEndToEndCompile();

    // If there isn't an end-to-end compile going on,
    // there can be no pass-through.
    //
    if (!endToEndReq)
        return nullptr;

    // And if pass-through isn't set on that end-to-end compile,
    // then we clearly areb't doing a pass-through compile.
    //
    if (endToEndReq->m_passThrough == PassThroughMode::None)
        return nullptr;

    // If we have confirmed that pass-through compilation is going on,
    // we return the end-to-end request, because it has all the
    // relevant state that we need to implement pass-through mode.
    //
    return endToEndReq;
}

/// If there is a pass-through compile going on, find the translation unit for the given entry
/// point. Assumes isPassThroughEnabled has already been called
TranslationUnitRequest* getPassThroughTranslationUnit(
    EndToEndCompileRequest* endToEndReq,
    Int entryPointIndex)
{
    SLANG_ASSERT(endToEndReq);
    SLANG_ASSERT(endToEndReq->m_passThrough != PassThroughMode::None);
    auto frontEndReq = endToEndReq->getFrontEndReq();
    auto entryPointReq = frontEndReq->getEntryPointReq(entryPointIndex);
    auto translationUnit = entryPointReq->getTranslationUnit();
    return translationUnit;
}

TranslationUnitRequest* CodeGenContext::findPassThroughTranslationUnit(Int entryPointIndex)
{
    if (auto endToEndReq = isPassThroughEnabled())
        return getPassThroughTranslationUnit(endToEndReq, entryPointIndex);
    return nullptr;
}

static void _appendCodeWithPath(
    const UnownedStringSlice& filePath,
    const UnownedStringSlice& fileContent,
    StringBuilder& outCodeBuilder)
{
    outCodeBuilder << "#line 1 \"";
    auto handler = StringEscapeUtil::getHandler(StringEscapeUtil::Style::Cpp);
    handler->appendEscaped(filePath, outCodeBuilder);
    outCodeBuilder << "\"\n";
    outCodeBuilder << fileContent << "\n";
}

#if SLANG_VC
// TODO(JS): This is a workaround
// In debug VS builds there is a warning on line about it being unreachable.
// for (auto entryPointIndex : getEntryPointIndices())
// It's not clear how that could possibly be unreachable
//
// Note(tfoley): The diagnostic noted above arises because the `for`
// loop in question unconditionally exits on its first iteration.
// As a result the automatically-generated code for the "continue clause"
// (more or less the `operator++` on the iterator) is identified
// as unreachable code.
//
// The actual fix would be to make this code more explicit about its
// expectations. Either it expects there to be only a single entry
// point (in which case it should diagnose if that expectation is
// not met), or it just wants to query for the *first* entry point
// more explicitly, and include a comment explaining why that is valid.
//
#pragma warning(push)
#pragma warning(disable : 4702)
#endif
SlangResult CodeGenContext::emitEntryPointsSource(ComPtr<IArtifact>& outArtifact)
{
    outArtifact.setNull();

    SLANG_RETURN_ON_FAIL(requireTranslationUnitSourceFiles());

    auto endToEndReq = isPassThroughEnabled();
    if (endToEndReq)
    {
        for (auto entryPointIndex : getEntryPointIndices())
        {
            auto translationUnit = getPassThroughTranslationUnit(endToEndReq, entryPointIndex);
            SLANG_ASSERT(translationUnit);

            /// Make sure we have the source files
            SLANG_RETURN_ON_FAIL(translationUnit->requireSourceFiles());

            // Generate a string that includes the content of
            // the source file(s), along with a line directive
            // to ensure that we get reasonable messages
            // from the downstream compiler when in pass-through
            // mode.

            StringBuilder codeBuilder;
            if (getTargetFormat() == CodeGenTarget::GLSL)
            {
                // Special case GLSL
                int translationUnitCounter = 0;
                for (auto sourceFile : translationUnit->getSourceFiles())
                {
                    int translationUnitIndex = translationUnitCounter++;

                    // We want to output `#line` directives, but we need
                    // to skip this for the first file, since otherwise
                    // some GLSL implementations will get tripped up by
                    // not having the `#version` directive be the first
                    // thing in the file.
                    if (translationUnitIndex != 0)
                    {
                        codeBuilder << "#line 1 " << translationUnitIndex << "\n";
                    }
                    codeBuilder << sourceFile->getContent() << "\n";
                }
            }
            else
            {
                for (auto sourceFile : translationUnit->getSourceFiles())
                {
                    _appendCodeWithPath(
                        sourceFile->getPathInfo().foundPath.getUnownedSlice(),
                        sourceFile->getContent(),
                        codeBuilder);
                }
            }

            auto artifact =
                ArtifactUtil::createArtifactForCompileTarget(asExternal(getTargetFormat()));
            artifact->addRepresentationUnknown(StringBlob::moveCreate(codeBuilder));

            outArtifact.swap(artifact);
            return SLANG_OK;
        }
        return SLANG_OK;
    }
    else
    {
        return emitEntryPointsSourceFromIR(outArtifact);
    }
}
#if SLANG_VC
#pragma warning(pop)
#endif

SlangResult CodeGenContext::emitPrecompiledDownstreamIR(ComPtr<IArtifact>& outArtifact)
{
    return _emitEntryPoints(outArtifact);
}

static String _getDisplayPath(DiagnosticSink* sink, SourceFile* sourceFile)
{
    if (sink->isFlagSet(DiagnosticSink::Flag::VerbosePath))
    {
        return sourceFile->calcVerbosePath();
    }
    else
    {
        return sourceFile->getPathInfo().foundPath;
    }
}

String CodeGenContext::calcSourcePathForEntryPoints()
{
    String failureMode = "slang-generated";
    if (getEntryPointCount() != 1)
        return failureMode;
    auto entryPointIndex = getSingleEntryPointIndex();
    auto translationUnitRequest = findPassThroughTranslationUnit(entryPointIndex);
    if (!translationUnitRequest)
        return failureMode;

    const auto& sourceFiles = translationUnitRequest->getSourceFiles();

    auto sink = getSink();

    const Index numSourceFiles = sourceFiles.getCount();

    switch (numSourceFiles)
    {
    case 0:
        return "unknown";
    case 1:
        return _getDisplayPath(sink, sourceFiles[0]);
    default:
        {
            StringBuilder builder;
            builder << _getDisplayPath(sink, sourceFiles[0]);
            for (int i = 1; i < numSourceFiles; ++i)
            {
                builder << ";" << _getDisplayPath(sink, sourceFiles[i]);
            }
            return builder;
        }
    }
}

static RefPtr<ExtensionTracker> _newExtensionTracker(CodeGenTarget target)
{
    switch (target)
    {
    case CodeGenTarget::PTX:
    case CodeGenTarget::CUDASource:
    case CodeGenTarget::CUDAHeader:
        {
            return new CUDAExtensionTracker;
        }
    case CodeGenTarget::SPIRV:
    case CodeGenTarget::GLSL:
    case CodeGenTarget::WGSL:
    case CodeGenTarget::WGSLSPIRV:
    case CodeGenTarget::WGSLSPIRVAssembly:
        {
            return new ShaderExtensionTracker;
        }
    case CodeGenTarget::Metal:
    case CodeGenTarget::MetalLib:
    case CodeGenTarget::MetalLibAssembly:
        {
            return new MetalExtensionTracker;
        }
    default:
        return nullptr;
    }
}

static CodeGenTarget _getDefaultSourceForTarget(CodeGenTarget target)
{
    switch (target)
    {
    case CodeGenTarget::ShaderHostCallable:
    case CodeGenTarget::ShaderSharedLibrary:
        {
            return CodeGenTarget::CPPSource;
        }
    case CodeGenTarget::HostHostCallable:
    case CodeGenTarget::HostExecutable:
    case CodeGenTarget::HostSharedLibrary:
        {
            return CodeGenTarget::HostCPPSource;
        }
    case CodeGenTarget::PTX:
        return CodeGenTarget::CUDASource;
    case CodeGenTarget::DXBytecode:
        return CodeGenTarget::HLSL;
    case CodeGenTarget::DXIL:
        return CodeGenTarget::HLSL;
    case CodeGenTarget::SPIRV:
        return CodeGenTarget::GLSL;
    case CodeGenTarget::MetalLib:
        return CodeGenTarget::Metal;
    case CodeGenTarget::WGSLSPIRV:
        return CodeGenTarget::WGSL;
    default:
        break;
    }
    return CodeGenTarget::Unknown;
}

void trackGLSLTargetCaps(ShaderExtensionTracker* extensionTracker, CapabilitySet const& caps)
{
    for (auto& conjunctions : caps.getAtomSets())
    {
        for (auto atom : conjunctions)
        {
            switch (asAtom(atom))
            {
            default:
                break;

            case CapabilityAtom::glsl_spirv_1_0:
                extensionTracker->requireSPIRVVersion(SemanticVersion(1, 0));
                break;
            case CapabilityAtom::glsl_spirv_1_1:
                extensionTracker->requireSPIRVVersion(SemanticVersion(1, 1));
                break;
            case CapabilityAtom::glsl_spirv_1_2:
                extensionTracker->requireSPIRVVersion(SemanticVersion(1, 2));
                break;
            case CapabilityAtom::glsl_spirv_1_3:
                extensionTracker->requireSPIRVVersion(SemanticVersion(1, 3));
                break;
            case CapabilityAtom::glsl_spirv_1_4:
                extensionTracker->requireSPIRVVersion(SemanticVersion(1, 4));
                break;
            case CapabilityAtom::glsl_spirv_1_5:
                extensionTracker->requireSPIRVVersion(SemanticVersion(1, 5));
                break;
            case CapabilityAtom::glsl_spirv_1_6:
                extensionTracker->requireSPIRVVersion(SemanticVersion(1, 6));
                break;
            }
        }
    }
}

// True if it's best to use 'emitted' source for complication. For a downstream compiler
// that is not file based, this is always ok.
///
/// If the downstream compiler is file system based, we may want to just use the file that was
/// passed to be compiled. That the downstream compiler can determine if it will then save the file
/// or not based on if it's a match - and generally there will not be a match with emitted source.
///
/// This test is only used for pass through mode.
static bool _useEmittedSource(
    IDownstreamCompiler* compiler,
    TranslationUnitRequest* translationUnit)
{
    // We only bother if it's a file based compiler.
    if (compiler->isFileBased())
    {
        // It can only have *one* source file as otherwise we have to combine to make a new source
        // file anyway
        return translationUnit->getSourceArtifacts().getCount() != 1;
    }
    return true;
}

static bool _shouldSetEntryPointName(TargetProgram* targetProgram)
{
    if (!isKhronosTarget(targetProgram->getTargetReq()))
        return true;
    if (targetProgram->getOptionSet().getBoolOption(CompilerOptionName::VulkanUseEntryPointName))
        return true;
    return false;
}

static bool _isCPUHostTarget(CodeGenTarget target)
{
    auto desc = ArtifactDescUtil::makeDescForCompileTarget(asExternal(target));
    return desc.style == ArtifactStyle::Host;
}

/// Returns an artifact for the library `name`, which the linker finds in its library paths.
static ComPtr<IArtifact> _createNamedLibraryArtifact(const UnownedStringSlice& name)
{
    auto artifact = Artifact::create(
        ArtifactDesc::make(ArtifactKind::Library, Artifact::Payload::HostCPU),
        name);

    ComPtr<IOSFileArtifactRepresentation> fileRep(new OSFileArtifactRepresentation(
        IOSFileArtifactRepresentation::Kind::NameOnly,
        name,
        nullptr));
    artifact->addRepresentation(fileRep);
    return artifact;
}

/// Finds the downstream compiler that compiles the source code of `sourceTarget` to the target
/// format of this context, and loads it. With pass-through, the compiler is the one that the user
/// chose, and `sourceTarget` is not used. The function reports an error and fails if there is no
/// such compiler.
SlangResult CodeGenContext::findDownstreamCompiler(
    CodeGenTarget sourceTarget,
    PassThroughMode& outCompilerType,
    IDownstreamCompiler*& outCompiler)
{
    auto sink = getSink();
    auto session = getSession();
    auto target = getTargetFormat();

    PassThroughMode compilerType;
    if (auto endToEndReq = isPassThroughEnabled())
    {
        compilerType = endToEndReq->m_passThrough;
    }
    else
    {
        // If we are not in pass through, lookup the default compiler for the emitted source type
        compilerType = (PassThroughMode)session->getDownstreamCompilerForTransition(
            (SlangCompileTarget)sourceTarget,
            (SlangCompileTarget)target);
        // We should have a downstream compiler set at this point
        if (compilerType == PassThroughMode::None)
        {
            auto sourceName = TypeTextUtil::getCompileTargetName(SlangCompileTarget(sourceTarget));
            auto targetName = TypeTextUtil::getCompileTargetName(SlangCompileTarget(target));

            sink->diagnose(Diagnostics::CompilerNotDefinedForTransition{
                .sourceTarget = sourceName,
                .destTarget = targetName});
            return SLANG_FAIL;
        }
    }

    SLANG_ASSERT(compilerType != PassThroughMode::None);

    // Get the required downstream compiler
    IDownstreamCompiler* compiler = session->getOrLoadDownstreamCompiler(compilerType, sink);
    if (!compiler)
    {
        auto compilerName = TypeTextUtil::getPassThroughAsHumanText((SlangPassThrough)compilerType);
        sink->diagnose(Diagnostics::PassThroughCompilerNotFound{.compiler = compilerName});
        return SLANG_FAIL;
    }

    outCompilerType = compilerType;
    outCompiler = compiler;
    return SLANG_OK;
}

/// Emits the entry points with the downstream compiler that matches the target format of this
/// context. The source code for the compiler is the original source with pass-through, or the code
/// that Slang emits for the default source target of the target format.
SlangResult CodeGenContext::emitWithDownstreamForEntryPoints(ComPtr<IArtifact>& outArtifact)
{
    outArtifact.setNull();

    auto target = getTargetFormat();
    CodeGenTarget sourceTarget = _getDefaultSourceForTarget(target);

    PassThroughMode compilerType = PassThroughMode::None;
    IDownstreamCompiler* compiler = nullptr;
    SLANG_RETURN_ON_FAIL(findDownstreamCompiler(sourceTarget, compilerType, compiler));

    DownstreamCompileInput input;
    input.extensionTracker = _newExtensionTracker(target);

    /* This is more convoluted than the other scenarios, because when we invoke C/C++ compiler we
    would ideally like to use the original file. We want to do this because we want includes
    relative to the source file to work, and for that to work most easily we want to use the
    original file, if there is one */
    if (auto endToEndReq = isPassThroughEnabled())
    {
        // If we are pass through, we may need to set extension tracker state.
        if (ShaderExtensionTracker* glslTracker =
                as<ShaderExtensionTracker>(input.extensionTracker))
        {
            trackGLSLTargetCaps(glslTracker, getTargetCaps());
        }

        auto translationUnit =
            getPassThroughTranslationUnit(endToEndReq, getSingleEntryPointIndex());

        // We are just passing thru, so it's whatever it originally was
        SourceLanguage sourceLanguage = translationUnit->sourceLanguage;

        // TODO(JS): This seems like a bit of a hack
        // That if a pass-through is being performed and the source language is Slang
        // no downstream compiler knows how to deal with that, so probably means 'HLSL'
        sourceLanguage =
            (sourceLanguage == SourceLanguage::Slang) ? SourceLanguage::HLSL : sourceLanguage;
        input.language = sourceLanguage;
        sourceTarget = CodeGenTarget(TypeConvertUtil::getCompileTargetFromSourceLanguage(
            (SlangSourceLanguage)sourceLanguage));

        // If it's pass through we accumulate the preprocessor definitions.
        for (const auto& define :
             endToEndReq->getOptionSet().getArray(CompilerOptionName::MacroDefine))
            input.preprocessorDefinitions.add(define.stringValue, define.stringValue2);
        for (const auto& define : translationUnit->preprocessorDefinitions)
            input.preprocessorDefinitions.add(define);

        {
            /* TODO(JS): Not totally clear what options should be set here. If we are using the pass
            through - then using say the defines/includes all makes total sense. If we are
            generating C++ code from slang, then should we really be using these values -> aren't
            they what is being set for the *slang* source, not for the C++ generated code. That
            being the case it implies that there needs to be a mechanism (if there isn't already) to
            specify such information on a particular pass/pass through etc.

            On invoking DXC for example include paths do not appear to be set at all (even with
            pass-through).
            */

            auto linkage = getLinkage();

            // Add all the search paths

            const auto searchDirectories = linkage->getSearchDirectories();
            const SearchDirectoryList* searchList = &searchDirectories;
            while (searchList)
            {
                for (const auto& searchDirectory : searchList->searchDirectories)
                {
                    input.includePaths.add(searchDirectory.path);
                }
                searchList = searchList->parent;
            }
        }

        // If emitted source is required, emit and set the path
        if (_useEmittedSource(compiler, translationUnit))
        {
            CodeGenContext sourceCodeGenContext(this, sourceTarget, input.extensionTracker);

            SLANG_RETURN_ON_FAIL(sourceCodeGenContext.emitEntryPointsSource(input.artifact));

            // If it's not file based we can set an appropriate path name, and it doesn't matter if
            // it doesn't exist on the file system. We set the name to the path as this will be used
            // for downstream reporting.
            auto sourcePath = calcSourcePathForEntryPoints();
            input.artifact->setName(sourcePath.getBuffer());

            sourceCodeGenContext.maybeDumpIntermediate(input.artifact);
        }
        else
        {
            // Special case if we have a single file, so that we pass the path, and the contents as
            // is.
            const auto& sourceArtifacts = translationUnit->getSourceArtifacts();
            SLANG_ASSERT(sourceArtifacts.getCount() == 1);

            input.artifact = sourceArtifacts[0];
            SLANG_ASSERT(input.artifact);
        }
    }
    else
    {
        CodeGenContext sourceCodeGenContext(this, sourceTarget, input.extensionTracker);

        sourceCodeGenContext.removeAvailableInDownstreamIR = true;

        SLANG_RETURN_ON_FAIL(sourceCodeGenContext.emitEntryPointsSource(input.artifact));
        sourceCodeGenContext.maybeDumpIntermediate(input.artifact);

        input.language = (SourceLanguage)TypeConvertUtil::getSourceLanguageFromTarget(
            (SlangCompileTarget)sourceTarget);
    }


    return compileSourceWithDownstream(input, compilerType, compiler, outArtifact);
}

/// Links `objectCode`, the object code that the LLVM backend emitted for the entry points, to the
/// executable or shared library of the target format. The C++ compiler of the host is the linker
/// driver, as it is for the C++ that Slang emits for the same target.
SlangResult CodeGenContext::linkLLVMObjectCodeWithDownstream(
    IArtifact* objectCode,
    ComPtr<IArtifact>& outArtifact)
{
    const auto target = getTargetFormat();

    PassThroughMode compilerType = PassThroughMode::None;
    IDownstreamCompiler* compiler = nullptr;
    SLANG_RETURN_ON_FAIL(
        findDownstreamCompiler(_getDefaultSourceForTarget(target), compilerType, compiler));

    DownstreamCompileInput input;
    input.artifact = objectCode;

    // The link names `slang-rt` and the libraries below for the functions that the object code
    // can refer to. An image that refers to none of the functions of a library does not need
    // that library when it runs.
    input.linkOnlyUsedLibraries = true;

    if (!doesTargetRequireLinkingWithCRT(target))
    {
        // The image is freestanding: the object code defines its entry point, and it takes the
        // functions of the C library from `slang-rt` through the symbol aliases that the object
        // code carries (`addCLibrarySymbolAliases` in slang-emit-llvm.cpp). We implement this
        // link for the Visual Studio toolchain, which is the one that builds `slang-rt` with
        // these exports. `compilerType` can be the generic C++ compiler, so we ask the compiler
        // that was found.
        if (compiler->getDesc().type != SLANG_PASS_THROUGH_VISUAL_STUDIO)
        {
            getSink()->diagnose(Diagnostics::LlvmImageLinkNeedsVisualStudio{
                .target = TypeTextUtil::getCompileTargetName(SlangCompileTarget(target)),
                .compiler = TypeTextUtil::getPassThroughAsHumanText(compiler->getDesc().type)});
            return SLANG_FAIL;
        }

        input.disableCRT = true;
        input.entryPointName = getLLVMFreestandingImageEntryPointName();

        // An executable of the LLVM backend is a console program, as the one that the C++ route
        // builds from the same code is. The link names the subsystem, and does not leave it to
        // the linker to derive it from the `main` that the image defines.
        if (target == CodeGenTarget::HostExecutable)
            input.subsystem = DownstreamCompileOptions::Subsystem::Console;
    }
    else
    {
        // The C library of the system starts the image and provides the functions that the
        // object code refers to. The math functions are in a library of their own, `libm`.
        // Windows has no such library, and it does not take this branch, because the image is
        // freestanding there.
        input.systemLibraries.add("m");
    }

    return compileSourceWithDownstream(input, compilerType, compiler, outArtifact);
}

/// Compiles `input`, source code that is ready for a downstream compiler or object code that it
/// links, to the target format of this context with `compiler`. The caller finds the compiler
/// with `findDownstreamCompiler`.
///
/// The function does not emit source code. So a caller that has emitted the source already, for
/// example to return it to the user, can validate it with the compiler that produces the binary
/// target, and the IR passes do not run a second time.
SlangResult CodeGenContext::compileSourceWithDownstream(
    const DownstreamCompileInput& input,
    PassThroughMode compilerType,
    IDownstreamCompiler* compiler,
    ComPtr<IArtifact>& outArtifact)
{
    outArtifact.setNull();

    auto sink = getSink();

    auto target = getTargetFormat();
    ExtensionTracker* extensionTracker = input.extensionTracker;
    const ComPtr<IArtifact>& sourceArtifact = input.artifact;
    const SourceLanguage sourceLanguage = input.language;

    SliceAllocator allocator;

    Dictionary<String, String> preprocessorDefinitions = input.preprocessorDefinitions;
    List<String> includePaths;

    typedef DownstreamCompileOptions CompileOptions;
    CompileOptions options;

    List<DownstreamCompileOptions::CapabilityVersion> requiredCapabilityVersions;
    List<String> compilerSpecificArguments;
    List<ComPtr<IArtifact>> libraries;
    List<ComPtr<IArtifact>> runtimeLibraries;
    List<String> libraryPaths;

    // Set compiler specific args
    {
        auto name = TypeTextUtil::getPassThroughName((SlangPassThrough)compilerType);
        List<String> downstreamArgs = getTargetProgram()->getOptionSet().getDownstreamArgs(name);
        for (const auto& arg : downstreamArgs)
        {
            // We special case some kinds of args, that can be handled directly
            if (arg.startsWith("-I"))
            {
                // We handle the -I option, by just adding to the include paths
                includePaths.add(arg.getUnownedSlice().tail(2));
            }
            else
            {
                compilerSpecificArguments.add(arg);
            }
        }
    }

    // The search paths of the pass-through source follow the ones from the downstream arguments.
    includePaths.addRange(input.includePaths.getBuffer(), input.includePaths.getCount());

    if (sourceArtifact)
    {
        // Set the source artifacts
        options.sourceArtifacts = makeSlice(sourceArtifact.readRef(), 1);
    }

    // Add any preprocessor definitions associated with the linkage
    {
        // TODO(JS): This is somewhat arguable - should defines passed to Slang really be
        // passed to downstream compilers? It does appear consistent with the behavior if
        // there is an endToEndReq.
        //
        // That said it's very convenient and provides way to control aspects
        // of downstream compilation.

        for (const auto& define :
             getTargetProgram()->getOptionSet().getArray(CompilerOptionName::MacroDefine))
        {
            preprocessorDefinitions.addIfNotExists(define.stringValue, define.stringValue2);
        }
    }


    // If we have an extension tracker, we may need to set options such as SPIR-V version
    // and CUDA Shader Model.
    if (extensionTracker)
    {
        // Look for the version
        if (auto cudaTracker = as<CUDAExtensionTracker>(extensionTracker))
        {
            cudaTracker->finalize();

            if (cudaTracker->m_smVersion.isSet())
            {
                DownstreamCompileOptions::CapabilityVersion version;
                version.kind = DownstreamCompileOptions::CapabilityVersion::Kind::CUDASM;
                version.version = cudaTracker->m_smVersion;

                requiredCapabilityVersions.add(version);
            }

            if (cudaTracker->isBaseTypeRequired(BaseType::Half))
            {
                options.flags |= CompileOptions::Flag::EnableFloat16;
            }
            if (cudaTracker->isBfloat16Required())
            {
                options.flags |= CompileOptions::Flag::EnableBfloat16;
            }
            if (cudaTracker->isFp8Required())
            {
                options.flags |= CompileOptions::Flag::EnableFloat8;
            }
            if (cudaTracker->isOptiXRequired())
            {
                options.flags |= CompileOptions::Flag::RequiresOptix;
            }
        }
        else if (ShaderExtensionTracker* glslTracker = as<ShaderExtensionTracker>(extensionTracker))
        {
            DownstreamCompileOptions::CapabilityVersion version;
            version.kind = DownstreamCompileOptions::CapabilityVersion::Kind::SPIRV;
            version.version = glslTracker->getSPIRVVersion();

            requiredCapabilityVersions.add(version);
        }
    }

    CapabilitySet targetCaps = getTargetCaps();
    for (const auto& atomSets : targetCaps.getAtomSets())
    {
        for (auto atomVal : atomSets)
        {
            auto atom = CapabilityAtom(atomVal);
            // Each present CUDA SM atom contributes its version; the downstream `-arch`
            // selection takes the maximum across them.
            if (SemanticVersion cudaSMVersion = getCUDASMVersionForAtom(atom);
                cudaSMVersion.isSet())
            {
                requiredCapabilityVersions.add(DownstreamCompileOptions::CapabilityVersion{
                    DownstreamCompileOptions::CapabilityVersion::Kind::CUDASM,
                    cudaSMVersion});
            }
        }
    }

    // Set the file sytem and source manager, as *may* be used by downstream compiler
    options.fileSystemExt = getFileSystemExt();
    options.sourceManager = getSourceManager();

    // Set the source type
    options.sourceLanguage = SlangSourceLanguage(sourceLanguage);

    switch (target)
    {
    case CodeGenTarget::ShaderHostCallable:
    case CodeGenTarget::ShaderSharedLibrary:
        // Disable exceptions and security checks
        options.flags &=
            ~(CompileOptions::Flag::EnableExceptionHandling |
              CompileOptions::Flag::EnableSecurityChecks);
        break;
    }

    Profile profile;

    if (compilerType == PassThroughMode::Fxc || compilerType == PassThroughMode::Dxc ||
        compilerType == PassThroughMode::Glslang)
    {
        const auto entryPointIndices = getEntryPointIndices();
        auto targetReq = getTargetReq();

        const auto entryPointIndicesCount = entryPointIndices.getCount();

        // Whole program means
        // * can have 0-N entry points
        // * 'doesn't build into an executable/kernel'
        //
        // So in some sense it is a library
        if (getTargetProgram()->getOptionSet().getBoolOption(
                CompilerOptionName::GenerateWholeProgram))
        {
            if (compilerType == PassThroughMode::Dxc)
            {
                // Can support no entry points on DXC because we can build libraries
                profile = getEffectiveTargetProfile(targetReq, getTargetProgram()->getOptionSet());
                profile.setStage(Stage::Unknown);
            }
            else
            {
                auto downstreamCompilerName =
                    TypeTextUtil::getPassThroughName((SlangPassThrough)compilerType);

                sink->diagnose(Diagnostics::DownstreamCompilerDoesntSupportWholeProgramCompilation{
                    .compiler = downstreamCompilerName});
                return SLANG_FAIL;
            }
        }
        else if (entryPointIndicesCount == 1)
        {
            // All support a single entry point
            const Index entryPointIndex = entryPointIndices[0];

            auto entryPoint = getEntryPoint(entryPointIndex);
            profile = getEffectiveProfile(entryPoint, targetReq);

            if (_shouldSetEntryPointName(getTargetProgram()))
            {
                options.entryPointName = allocator.allocate(getText(entryPoint->getName()));
                auto entryPointNameOverride =
                    getProgram()->getEntryPointNameOverride(entryPointIndex);
                if (entryPointNameOverride.getLength() != 0)
                {
                    options.entryPointName = allocator.allocate(entryPointNameOverride);
                }
            }
        }
        else
        {
            // We only support a single entry point on this target
            SLANG_ASSERT(!"Can only compile with a single entry point on this target");
            return SLANG_FAIL;
        }

        options.stage = SlangStage(profile.getStage());

        if (compilerType == PassThroughMode::Dxc)
        {
            // We will enable the flag to generate proper code for 16 - bit types
            // by default, as long as the user is requesting a sufficiently
            // high shader model.
            //
            // TODO: Need to check that this is safe to enable in all cases,
            // or if it will make a shader demand hardware features that
            // aren't always present.
            //
            // TODO: Ideally the dxc back-end should be passed some information
            // on the "capabilities" that were used and/or requested in the code.
            //
            if (profile.getVersion() >= ProfileVersion::DX_6_2)
            {
                options.flags |= CompileOptions::Flag::EnableFloat16;
            }

            // Set the matrix layout
            options.matrixLayout =
                (SlangMatrixLayoutMode)getTargetProgram()->getOptionSet().getMatrixLayoutMode();
        }

        // Set the profile
        options.profileName = allocator.allocate(getHLSLProfileName(profile));
    }

    // If we aren't using LLVM 'host callable', we want downstream compile to produce a shared
    // library
    if (compilerType != PassThroughMode::LLVM &&
        ArtifactDescUtil::makeDescForCompileTarget(asExternal(target)).kind ==
            ArtifactKind::HostCallable)
    {
        target = CodeGenTarget::ShaderSharedLibrary;
    }

    if (!isPassThroughEnabled())
    {
        if (_isCPUHostTarget(target))
        {
            libraryPaths.add(Path::getParentDirectory(Path::getExecutablePath()));
            libraryPaths.add(
                Path::combine(Path::getParentDirectory(Path::getExecutablePath()), "../lib"));

            // `slang-rt` is a runtime library: the code that the user links with the program
            // can call it as well, so the link has it after the inputs of the user.
            runtimeLibraries.add(_createNamedLibraryArtifact(toSlice("slang-rt")));

            // A static `slang-rt` does not record the libraries that it needs, so the link names
            // after it the library of `dlopen`, which is a library of its own in C libraries
            // such as glibc before 2.34.
            if (PlatformUtil::isFamily(PlatformFamily::Linux, PlatformUtil::getPlatformKind()))
                runtimeLibraries.add(_createNamedLibraryArtifact(toSlice("dl")));
        }
    }

    for (const auto& systemLibrary : input.systemLibraries)
        libraries.add(_createNamedLibraryArtifact(systemLibrary.getUnownedSlice()));
    if (input.linkOnlyUsedLibraries)
        options.flags |= CompileOptions::Flag::LinkOnlyUsedLibraries;

    options.disableCRT = input.disableCRT;
    options.subsystem = input.subsystem;
    if (input.entryPointName.getLength())
        options.entryPointName = allocator.allocate(input.entryPointName);

    options.targetType = (SlangCompileTarget)target;

    // The `-std` handed to the metal compiler must cover the newest syntax the emitter used, which
    // the target capability alone does not describe: `printf` emits `<metal_logging>` (metal3.2)
    // even though no metallib atom is present. Leaving it unset keeps the historical default.
    if (compilerType == PassThroughMode::MetalC)
    {
        SemanticVersion metalLanguageVersion;
        if (getTargetCaps().implies(CapabilityAtom::metallib_4_0))
            metalLanguageVersion = SemanticVersion(4, 0);

        if (auto metalTracker = as<MetalExtensionTracker>(extensionTracker))
        {
            auto emittedVersion = metalTracker->getRequiredMetalLanguageVersion();
            if (emittedVersion > metalLanguageVersion)
                metalLanguageVersion = emittedVersion;

            if (metalTracker->getRequiresLogging())
                options.flags |= CompileOptions::Flag::EnableLogging;
        }

        if (metalLanguageVersion.isSet())
            options.metalLanguageVersion = metalLanguageVersion;
    }

    // Need to configure for the compilation

    {
        auto linkage = getLinkage();

        switch (getTargetProgram()->getOptionSet().getOptimizationLevel())
        {
        case OptimizationLevel::None:
            options.optimizationLevel = DownstreamCompileOptions::OptimizationLevel::None;
            break;
        case OptimizationLevel::Default:
            options.optimizationLevel = DownstreamCompileOptions::OptimizationLevel::Default;
            break;
        case OptimizationLevel::High:
            options.optimizationLevel = DownstreamCompileOptions::OptimizationLevel::High;
            break;
        case OptimizationLevel::Maximal:
            options.optimizationLevel = DownstreamCompileOptions::OptimizationLevel::Maximal;
            break;
        default:
            SLANG_ASSERT(!"Unhandled optimization level");
            break;
        }

        switch (getTargetProgram()->getOptionSet().getDebugInfoLevel())
        {
        case DebugInfoLevel::None:
            options.debugInfoType = DownstreamCompileOptions::DebugInfoType::None;
            break;
        case DebugInfoLevel::Minimal:
            options.debugInfoType = DownstreamCompileOptions::DebugInfoType::Minimal;
            break;

        case DebugInfoLevel::Standard:
            options.debugInfoType = DownstreamCompileOptions::DebugInfoType::Standard;
            break;
        case DebugInfoLevel::Maximal:
            options.debugInfoType = DownstreamCompileOptions::DebugInfoType::Maximal;
            break;
        default:
            SLANG_ASSERT(!"Unhandled debug level");
            break;
        }

        switch (getTargetProgram()->getOptionSet().getFloatingPointMode())
        {
        case FloatingPointMode::Default:
            options.floatingPointMode = DownstreamCompileOptions::FloatingPointMode::Default;
            break;
        case FloatingPointMode::Precise:
            options.floatingPointMode = DownstreamCompileOptions::FloatingPointMode::Precise;
            break;
        case FloatingPointMode::Fast:
            options.floatingPointMode = DownstreamCompileOptions::FloatingPointMode::Fast;
            break;
        default:
            SLANG_ASSERT(!"Unhandled floating point mode");
        }

        if (getTargetProgram()->getOptionSet().hasOption(CompilerOptionName::DenormalModeFp16))
        {
            switch (getTargetProgram()->getOptionSet().getDenormalModeFp16())
            {
            case FloatingPointDenormalMode::Any:
                options.denormalModeFp16 = DownstreamCompileOptions::FloatingPointDenormalMode::Any;
                break;
            case FloatingPointDenormalMode::Preserve:
                options.denormalModeFp16 =
                    DownstreamCompileOptions::FloatingPointDenormalMode::Preserve;
                break;
            case FloatingPointDenormalMode::FlushToZero:
                options.denormalModeFp16 =
                    DownstreamCompileOptions::FloatingPointDenormalMode::FlushToZero;
                break;
            default:
                SLANG_ASSERT(!"Unhandled fp16 denormal handling mode");
            }
        }

        if (getTargetProgram()->getOptionSet().hasOption(CompilerOptionName::DenormalModeFp32))
        {
            switch (getTargetProgram()->getOptionSet().getDenormalModeFp32())
            {
            case FloatingPointDenormalMode::Any:
                options.denormalModeFp32 = DownstreamCompileOptions::FloatingPointDenormalMode::Any;
                break;
            case FloatingPointDenormalMode::Preserve:
                options.denormalModeFp32 =
                    DownstreamCompileOptions::FloatingPointDenormalMode::Preserve;
                break;
            case FloatingPointDenormalMode::FlushToZero:
                options.denormalModeFp32 =
                    DownstreamCompileOptions::FloatingPointDenormalMode::FlushToZero;
                break;
            default:
                SLANG_ASSERT(!"Unhandled fp32 denormal handling mode");
            }
        }

        if (getTargetProgram()->getOptionSet().hasOption(CompilerOptionName::DenormalModeFp64))
        {
            switch (getTargetProgram()->getOptionSet().getDenormalModeFp64())
            {
            case FloatingPointDenormalMode::Any:
                options.denormalModeFp64 = DownstreamCompileOptions::FloatingPointDenormalMode::Any;
                break;
            case FloatingPointDenormalMode::Preserve:
                options.denormalModeFp64 =
                    DownstreamCompileOptions::FloatingPointDenormalMode::Preserve;
                break;
            case FloatingPointDenormalMode::FlushToZero:
                options.denormalModeFp64 =
                    DownstreamCompileOptions::FloatingPointDenormalMode::FlushToZero;
                break;
            default:
                SLANG_ASSERT(!"Unhandled fp64 denormal handling mode");
            }
        }

        {
            // We need to look at the stage of the entry point(s) we are
            // being asked to compile, since this will determine the
            // "pipeline" that the result should be compiled for (e.g.,
            // compute vs. ray tracing).
            //
            // TODO: This logic is kind of messy in that it assumes
            // a program to be compiled will only contain kernels for
            // a single pipeline type, but that invariant isn't expressed
            // at all in the front-end today. It also has no error
            // checking for the case where there are conflicts.
            //
            // HACK: Right now none of the above concerns matter
            // because we always perform code generation on a single
            // entry point at a time.
            //
            Index entryPointCount = getEntryPointCount();
            for (Index ee = 0; ee < entryPointCount; ++ee)
            {
                auto stage = getEntryPoint(ee)->getStage();
                switch (stage)
                {
                default:
                    break;

                case Stage::Compute:
                    options.pipelineType = DownstreamCompileOptions::PipelineType::Compute;
                    break;

                case Stage::Vertex:
                case Stage::Hull:
                case Stage::Domain:
                case Stage::Geometry:
                case Stage::Fragment:
                    options.pipelineType = DownstreamCompileOptions::PipelineType::Rasterization;
                    break;

                case Stage::RayGeneration:
                case Stage::Intersection:
                case Stage::AnyHit:
                case Stage::ClosestHit:
                case Stage::Miss:
                case Stage::Callable:
                    options.pipelineType = DownstreamCompileOptions::PipelineType::RayTracing;
                    break;
                }
            }
        }

        if (options.pipelineType == DownstreamCompileOptions::PipelineType::RayTracing)
        {
            options.flags |= DownstreamCompileOptions::Flag::RequiresOptix;
        }

        // Add all the search paths (as calculated earlier - they will only be set if this is a pass
        // through else will be empty)
        options.includePaths = allocator.allocate(includePaths);

        // Add the specified defines (as calculated earlier - they will only be set if this is a
        // pass through else will be empty)
        {
            const auto count = preprocessorDefinitions.getCount();
            auto dst = allocator.getArena().allocateArray<DownstreamCompileOptions::Define>(count);

            Index i = 0;

            for (const auto& [defKey, defValue] : preprocessorDefinitions)
            {
                auto& define = dst[i];

                define.nameWithSig = allocator.allocate(defKey);
                define.value = allocator.allocate(defValue);

                ++i;
            }
            options.defines = makeSlice(dst, count);
        }

        // Add all of the module libraries
        libraries.addRange(linkage->m_libModules.getBuffer(), linkage->m_libModules.getCount());
    }

    auto program = getProgram();

    // Load embedded precompiled libraries from IR into library artifacts
    program->enumerateIRModules(
        [&](IRModule* irModule)
        {
            for (auto globalInst : irModule->getModuleInst()->getChildren())
            {
                if (target == CodeGenTarget::DXILAssembly || target == CodeGenTarget::DXIL)
                {
                    if (auto inst = as<IREmbeddedDownstreamIR>(globalInst))
                    {
                        if (inst->getTarget() == CodeGenTarget::DXIL)
                        {
                            auto slice = inst->getBlob()->getStringSlice();
                            ArtifactDesc desc =
                                ArtifactDescUtil::makeDescForCompileTarget(SLANG_DXIL);
                            desc.kind = ArtifactKind::Library;

                            auto library = ArtifactUtil::createArtifact(desc);

                            library->addRepresentationUnknown(StringBlob::create(slice));
                            libraries.add(library);
                        }
                    }
                }
            }
        });

    options.compilerSpecificArguments = allocator.allocate(compilerSpecificArguments);
    options.requiredCapabilityVersions = SliceUtil::asSlice(requiredCapabilityVersions);
    options.libraries = SliceUtil::asSlice(libraries);
    options.runtimeLibraries = SliceUtil::asSlice(runtimeLibraries);
    options.libraryPaths = allocator.allocate(libraryPaths);

    if (m_targetProfile.getFamily() == ProfileFamily::DX)
    {
        options.enablePAQ = m_targetProfile.getVersion() >= ProfileVersion::DX_6_7;
    }

    // Compile
    ComPtr<IArtifact> artifact;
    auto downstreamStartTime = std::chrono::high_resolution_clock::now();
    SlangResult compileResult = compiler->compile(options, artifact.writeRef());
    auto downstreamElapsedTime =
        (std::chrono::high_resolution_clock::now() - downstreamStartTime).count() * 0.000000001;
    getSession()->addDownstreamCompileTime(downstreamElapsedTime);

    // Extract diagnostics regardless of compile result
    SLANG_RETURN_ON_FAIL(passthroughDownstreamDiagnostics(getSink(), compiler, artifact));

    // Now check if compile failed
    SLANG_RETURN_ON_FAIL(compileResult);

    // Copy over all of the information associated with the source into the output
    if (sourceArtifact)
    {
        for (auto associatedArtifact : sourceArtifact->getAssociated())
        {
            artifact->addAssociated(associatedArtifact);
        }
    }

    // Set the artifact
    outArtifact.swap(artifact);
    return SLANG_OK;
}

SlangResult emitSPIRVForEntryPointsDirectly(
    CodeGenContext* codeGenContext,
    ComPtr<IArtifact>& outArtifact);

SlangResult emitHostVMCode(CodeGenContext* codeGenContext, ComPtr<IArtifact>& outArtifact);

SlangResult emitLLVMForEntryPoints(CodeGenContext* codeGenContext, ComPtr<IArtifact>& outArtifact);

static CodeGenTarget _getIntermediateTarget(CodeGenTarget target)
{
    switch (target)
    {
    case CodeGenTarget::DXBytecodeAssembly:
        return CodeGenTarget::DXBytecode;
    case CodeGenTarget::DXILAssembly:
        return CodeGenTarget::DXIL;
    case CodeGenTarget::SPIRVAssembly:
        return CodeGenTarget::SPIRV;
    case CodeGenTarget::MetalLibAssembly:
        return CodeGenTarget::MetalLib;
    case CodeGenTarget::WGSLSPIRVAssembly:
        return CodeGenTarget::WGSLSPIRV;
    default:
        return CodeGenTarget::None;
    }
}

IArtifact* getSeparateDbgArtifact(IArtifact* artifact)
{
    if (!artifact)
        return nullptr;

    // The first associated artifact of kind ObjectCode and SPIRV payload should be the debug
    // artifact.
    for (auto* associated : artifact->getAssociated())
    {
        auto desc = associated->getDesc();
        if (desc.kind == ArtifactKind::ObjectCode && desc.payload == ArtifactPayload::SPIRV)
            return associated;
    }

    return nullptr;
}

/// Function to simplify the logic around emitting, and dissassembling
SlangResult CodeGenContext::_emitEntryPoints(ComPtr<IArtifact>& outArtifact)
{
    auto target = getTargetFormat();
    switch (target)
    {
    case CodeGenTarget::SPIRVAssembly:
    case CodeGenTarget::DXBytecodeAssembly:
    case CodeGenTarget::DXILAssembly:
    case CodeGenTarget::MetalLibAssembly:
    case CodeGenTarget::WGSLSPIRVAssembly:
        {
            // First compile to an intermediate target for the corresponding binary format.
            const CodeGenTarget intermediateTarget = _getIntermediateTarget(target);
            CodeGenContext intermediateContext(this, intermediateTarget);

            ComPtr<IArtifact> intermediateArtifact;

            SLANG_RETURN_ON_FAIL(intermediateContext._emitEntryPoints(intermediateArtifact));
            intermediateContext.maybeDumpIntermediate(intermediateArtifact);

            // Then disassemble the intermediate binary result to get the desired output
            // Output the disassemble
            ComPtr<IArtifact> disassemblyArtifact;
            SLANG_RETURN_ON_FAIL(ArtifactOutputUtil::dissassembleWithDownstream(
                getSession(),
                intermediateArtifact,
                getSink(),
                disassemblyArtifact.writeRef()));

            auto debugArtifact = getSeparateDbgArtifact(intermediateArtifact);
            auto coverageMetadata =
                findAssociatedRepresentation<slang::ICoverageTracingMetadata>(intermediateArtifact);
            if (debugArtifact || coverageMetadata)
            {
                // Preserve metadata sidecars when disassembly output still needs
                // them: separate debug info historically used this association,
                // and coverage manifests need the coverage metadata on the
                // final disassembly artifact. Keep separate-debug-only behavior
                // to the historical first metadata artifact; copy all metadata
                // only when coverage needs the coverage-specific association.
                for (auto associated : intermediateArtifact->getAssociated())
                {
                    if (associated->getDesc().payload == ArtifactPayload::Metadata ||
                        associated->getDesc().payload == ArtifactPayload::PostEmitMetadata)
                    {
                        disassemblyArtifact->addAssociated(associated);
                        if (!coverageMetadata)
                            break;
                    }
                }
            }

            // Also disassemble the debug artifact if one exists.
            ComPtr<IArtifact> disassemblyDebugArtifact;
            if (debugArtifact)
            {
                SLANG_RETURN_ON_FAIL(ArtifactOutputUtil::dissassembleWithDownstream(
                    getSession(),
                    debugArtifact,
                    getSink(),
                    disassemblyDebugArtifact.writeRef()));
                disassemblyDebugArtifact->setName(debugArtifact->getName());

                // Attach the disassembled debug artifact alongside the primary disassembly.
                disassemblyArtifact->addAssociated(disassemblyDebugArtifact);
            }

            outArtifact.swap(disassemblyArtifact);
            return SLANG_OK;
        }
    case CodeGenTarget::SPIRV:
        if (getTargetProgram()->getOptionSet().shouldEmitSPIRVDirectly())
        {
            SLANG_RETURN_ON_FAIL(emitSPIRVForEntryPointsDirectly(this, outArtifact));
            return SLANG_OK;
        }
        [[fallthrough]];
    case CodeGenTarget::DXIL:
    case CodeGenTarget::DXBytecode:
    case CodeGenTarget::MetalLib:
    case CodeGenTarget::PTX:
    case CodeGenTarget::WGSLSPIRV:
        SLANG_RETURN_ON_FAIL(emitWithDownstreamForEntryPoints(outArtifact));
        return SLANG_OK;
    case CodeGenTarget::ShaderSharedLibrary:
    case CodeGenTarget::HostExecutable:
    case CodeGenTarget::HostSharedLibrary:
    case CodeGenTarget::ShaderHostCallable:
    case CodeGenTarget::HostHostCallable:
    case CodeGenTarget::HostLLVMIR:
    case CodeGenTarget::ShaderLLVMIR:
    case CodeGenTarget::HostObjectCode:
    case CodeGenTarget::ShaderObjectCode:
        if (isCPUTargetViaLLVM(getTargetReq()))
        {
            SLANG_RETURN_ON_FAIL(emitLLVMForEntryPoints(this, outArtifact));
        }
        else
        {
            SLANG_RETURN_ON_FAIL(emitWithDownstreamForEntryPoints(outArtifact));
        }
        return SLANG_OK;
    case CodeGenTarget::HostVM:
        SLANG_RETURN_ON_FAIL(emitHostVMCode(this, outArtifact));
        return SLANG_OK;
    default:
        break;
    }

    return SLANG_FAIL;
}

/// Compiles `emittedSource`, the source code that Slang emitted for `sourceTarget`, with the
/// downstream compiler that matches the target, and discards the result.
///
/// A test that checks only the emitted text cannot find code that the downstream compiler rejects.
/// With `-validate-with-downstream-compiler`, the same compile that produces the binary target
/// (for example `metal` to `metallib`) runs on the emitted source, and its errors make the compile
/// fail. The function compiles the source that the user gets and does not emit it again, so the
/// IR passes do not report their diagnostics twice. `emittedSourceTracker` is the extension
/// tracker that the emitter used for the source. For a target that Slang does not pass to a
/// downstream compiler, the function reports an error instead of skipping the validation silently.
SlangResult CodeGenContext::validateEmittedSourceWithDownstream(
    CodeGenTarget sourceTarget,
    IArtifact* emittedSource,
    ExtensionTracker* emittedSourceTracker)
{
    CodeGenTarget binaryTarget = CodeGenTarget::None;
    switch (sourceTarget)
    {
    case CodeGenTarget::Metal:
        binaryTarget = CodeGenTarget::MetalLib;
        break;
    case CodeGenTarget::HLSL:
        {
            // DXC does not accept the shader models before 6.0, and FXC does not accept the
            // models from 6.0, so the shader model of the entry point selects the compiler.
            Profile profile;
            if (getEntryPointCount() == 1)
                profile =
                    getEffectiveProfile(getEntryPoint(getSingleEntryPointIndex()), getTargetReq());
            else
                profile =
                    getEffectiveTargetProfile(getTargetReq(), getTargetProgram()->getOptionSet());
            binaryTarget = (profile.getFamily() == ProfileFamily::DX &&
                            profile.getVersion() < ProfileVersion::DX_6_0)
                               ? CodeGenTarget::DXBytecode
                               : CodeGenTarget::DXIL;
        }
        break;
    case CodeGenTarget::GLSL:
        binaryTarget = CodeGenTarget::SPIRV;
        break;
    case CodeGenTarget::WGSL:
        binaryTarget = CodeGenTarget::WGSLSPIRV;
        break;
    case CodeGenTarget::CUDASource:
        binaryTarget = CodeGenTarget::PTX;
        break;
    case CodeGenTarget::CPPSource:
        binaryTarget = CodeGenTarget::ShaderSharedLibrary;
        break;
    case CodeGenTarget::HostCPPSource:
        binaryTarget = CodeGenTarget::HostSharedLibrary;
        break;
    default:
        getSink()->diagnose(Diagnostics::ValidateWithDownstreamCompilerUnsupportedTarget{
            .target = TypeTextUtil::getCompileTargetName(SlangCompileTarget(sourceTarget))});
        return SLANG_FAIL;
    }

    // We call the downstream compiler directly instead of `_emitEntryPoints`, because the latter
    // emits SPIR-V without a downstream compiler when the user chooses that.
    CodeGenContext validationContext(this, binaryTarget);
    validationContext.m_targetProfile = m_targetProfile;

    PassThroughMode compilerType = PassThroughMode::None;
    IDownstreamCompiler* compiler = nullptr;
    SLANG_RETURN_ON_FAIL(
        validationContext.findDownstreamCompiler(sourceTarget, compilerType, compiler));

    DownstreamCompileInput input;
    input.artifact = emittedSource;
    input.language = (SourceLanguage)TypeConvertUtil::getSourceLanguageFromTarget(
        (SlangCompileTarget)sourceTarget);
    input.extensionTracker = emittedSourceTracker;

    ComPtr<IArtifact> binaryArtifact;
    return validationContext
        .compileSourceWithDownstream(input, compilerType, compiler, binaryArtifact);
}

// Helper class for recording compile time.
struct CompileTimerRAII
{
    std::chrono::high_resolution_clock::time_point startTime;
    Session* session;
    CompileTimerRAII(Session* inSession)
    {
        startTime = std::chrono::high_resolution_clock::now();
        session = inSession;
    }
    ~CompileTimerRAII()
    {
        double elapsedTime = std::chrono::duration_cast<std::chrono::microseconds>(
                                 std::chrono::high_resolution_clock::now() - startTime)
                                 .count() /
                             1e6;
        session->addTotalCompileTime(elapsedTime);
    }
};

// Do emit logic for a zero or more entry points
SlangResult CodeGenContext::emitEntryPoints(ComPtr<IArtifact>& outArtifact)
{
    CompileTimerRAII recordCompileTime(getSession());

    auto target = getTargetFormat();

    switch (target)
    {
    case CodeGenTarget::SPIRVAssembly:
    case CodeGenTarget::DXBytecodeAssembly:
    case CodeGenTarget::DXILAssembly:
    case CodeGenTarget::SPIRV:
    case CodeGenTarget::DXIL:
    case CodeGenTarget::DXBytecode:
    case CodeGenTarget::MetalLib:
    case CodeGenTarget::MetalLibAssembly:
    case CodeGenTarget::PTX:
    case CodeGenTarget::HostHostCallable:
    case CodeGenTarget::ShaderHostCallable:
    case CodeGenTarget::ShaderSharedLibrary:
    case CodeGenTarget::HostExecutable:
    case CodeGenTarget::HostSharedLibrary:
    case CodeGenTarget::WGSLSPIRVAssembly:
    case CodeGenTarget::HostVM:
    case CodeGenTarget::HostObjectCode:
    case CodeGenTarget::ShaderObjectCode:
    case CodeGenTarget::HostLLVMIR:
    case CodeGenTarget::ShaderLLVMIR:
        {
            // Most of these targets come out of a downstream compiler already, so emitting them
            // validates them. The LLVM backend runs the LLVM verifier on its module, so it
            // validates the LLVM targets and the CPU binary targets that it produces. Slang itself
            // produces the VM target, and no downstream tool checks it.
            if (shouldValidateWithDownstreamCompiler() && target == CodeGenTarget::HostVM)
            {
                getSink()->diagnose(Diagnostics::ValidateWithDownstreamCompilerUnsupportedTarget{
                    .target = TypeTextUtil::getCompileTargetName(SlangCompileTarget(target))});
                return SLANG_FAIL;
            }

            SLANG_RETURN_ON_FAIL(_emitEntryPoints(outArtifact));

            maybeDumpIntermediate(outArtifact);
            return SLANG_OK;
        }
        break;
    case CodeGenTarget::GLSL:
    case CodeGenTarget::HLSL:
    case CodeGenTarget::CUDASource:
    case CodeGenTarget::CUDAHeader:
    case CodeGenTarget::CPPSource:
    case CodeGenTarget::CPPHeader:
    case CodeGenTarget::HostCPPSource:
    case CodeGenTarget::PyTorchCppBinding:
    case CodeGenTarget::CSource:
    case CodeGenTarget::Metal:
    case CodeGenTarget::WGSL:
        {
            RefPtr<ExtensionTracker> extensionTracker = _newExtensionTracker(target);

            CodeGenContext subContext(this, target, extensionTracker);

            ComPtr<IArtifact> sourceArtifact;

            SLANG_RETURN_ON_FAIL(subContext.emitEntryPointsSource(sourceArtifact));

            subContext.maybeDumpIntermediate(sourceArtifact);

            if (shouldValidateWithDownstreamCompiler())
                SLANG_RETURN_ON_FAIL(
                    validateEmittedSourceWithDownstream(target, sourceArtifact, extensionTracker));

            outArtifact = sourceArtifact;
            return SLANG_OK;
        }
        break;

    case CodeGenTarget::None:
        // The user requested no output
        return SLANG_OK;

        // Note(tfoley): We currently hit this case when compiling the core module
    case CodeGenTarget::Unknown:
        return SLANG_OK;

    default:
        SLANG_UNEXPECTED("unhandled code generation target");
        break;
    }
    return SLANG_FAIL;
}

void CodeGenContext::_dumpIntermediateMaybeWithAssembly(IArtifact* artifact)
{
    _dumpIntermediate(artifact);

    ComPtr<IArtifact> assembly;
    ArtifactOutputUtil::maybeDisassemble(getSession(), artifact, nullptr, assembly);

    if (assembly)
    {
        _dumpIntermediate(assembly);
    }
}

void CodeGenContext::_dumpIntermediate(IArtifact* artifact)
{
    ComPtr<ISlangBlob> blob;
    if (SLANG_FAILED(artifact->loadBlob(ArtifactKeep::No, blob.writeRef())))
    {
        return;
    }
    _dumpIntermediate(artifact->getDesc(), blob->getBufferPointer(), blob->getBufferSize());
}

void CodeGenContext::_dumpIntermediate(const ArtifactDesc& desc, void const* data, size_t size)
{
    // Try to generate a unique ID for the file to dump,
    // even in cases where there might be multiple threads
    // doing compilation.
    //
    // This is primarily a debugging aid, so we don't
    // really need/want to do anything too elaborate

    static std::atomic<uint32_t> counter(0);

    const uint32_t id = ++counter;

    // Just use the counter for the 'base name'
    StringBuilder basename;

    // Add the prefix
    basename << getIntermediateDumpPrefix();

    // Add the id
    basename << int(id);

    // Work out the filename based on the desc and the basename
    StringBuilder filename;
    ArtifactDescUtil::calcNameForDesc(desc, basename.getUnownedSlice(), filename);

    // If didn't produce a filename, use basename with .unknown extension
    if (filename.getLength() == 0)
    {
        filename = basename;
        filename << ".unknown";
    }

    // Write to a file
    ArtifactOutputUtil::writeToFile(desc, data, size, filename);
}

void CodeGenContext::maybeDumpIntermediate(IArtifact* artifact)
{
    if (!shouldDumpIntermediates())
        return;


    _dumpIntermediateMaybeWithAssembly(artifact);
}

IRDumpOptions CodeGenContext::getIRDumpOptions()
{
    if (auto endToEndReq = isEndToEndCompile())
    {
        return endToEndReq->getFrontEndReq()->m_irDumpOptions;
    }
    return IRDumpOptions();
}

bool CodeGenContext::shouldValidateIR()
{
    return getTargetProgram()->getOptionSet().getBoolOption(CompilerOptionName::ValidateIr);
}

bool CodeGenContext::shouldSkipSPIRVValidation()
{
    return getTargetProgram()->getOptionSet().getBoolOption(
        CompilerOptionName::SkipSPIRVValidation);
}

bool CodeGenContext::shouldValidateWithDownstreamCompiler()
{
    return getTargetProgram()->getOptionSet().getBoolOption(
        CompilerOptionName::ValidateWithDownstreamCompiler);
}

bool CodeGenContext::shouldDumpIR()
{
    return getTargetProgram()->getOptionSet().shouldDumpIR();
}

bool CodeGenContext::shouldSkipDownstreamLinking()
{
    return getTargetProgram()->getOptionSet().getBoolOption(
        CompilerOptionName::SkipDownstreamLinking);
}

bool CodeGenContext::shouldReportCheckpointIntermediates()
{
    return getTargetProgram()->getOptionSet().getBoolOption(
        CompilerOptionName::ReportCheckpointIntermediates);
}

bool CodeGenContext::shouldReportDynamicDispatchSites()
{
    return getTargetProgram()->getOptionSet().getBoolOption(
        CompilerOptionName::ReportDynamicDispatchSites);
}

bool CodeGenContext::shouldTraceCoverage()
{
    return getTargetProgram()->getOptionSet().getBoolOption(CompilerOptionName::TraceCoverage);
}

bool CodeGenContext::shouldTraceAnyCoverage()
{
    auto& optionSet = getTargetProgram()->getOptionSet();
    return optionSet.getBoolOption(CompilerOptionName::TraceCoverage) ||
           optionSet.getBoolOption(CompilerOptionName::TraceFunctionCoverage) ||
           optionSet.getBoolOption(CompilerOptionName::TraceBranchCoverage);
}

bool CodeGenContext::shouldDumpIntermediates()
{
    return getTargetProgram()->getOptionSet().shouldDumpIntermediates();
}

bool CodeGenContext::shouldTrackLiveness()
{
    return getTargetProgram()->getOptionSet().getBoolOption(CompilerOptionName::TrackLiveness);
}

String CodeGenContext::getIntermediateDumpPrefix()
{
    return getTargetProgram()->getOptionSet().getStringOption(
        CompilerOptionName::DumpIntermediatePrefix);
}

bool CodeGenContext::getUseUnknownImageFormatAsDefault()
{
    return getTargetProgram()->getOptionSet().getBoolOption(
        CompilerOptionName::DefaultImageFormatUnknown);
}

bool CodeGenContext::isSpecializationDisabled()
{
    return getTargetProgram()->getOptionSet().getBoolOption(
        CompilerOptionName::DisableSpecialization);
}

SlangResult CodeGenContext::requireTranslationUnitSourceFiles()
{
    if (auto endToEndReq = isPassThroughEnabled())
    {
        for (auto entryPointIndex : getEntryPointIndices())
        {
            auto translationUnit = getPassThroughTranslationUnit(endToEndReq, entryPointIndex);
            SLANG_ASSERT(translationUnit);
            /// Make sure we have the source files
            SLANG_RETURN_ON_FAIL(translationUnit->requireSourceFiles());
        }
    }

    return SLANG_OK;
}

} // namespace Slang
