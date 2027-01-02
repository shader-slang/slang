// slang-downstream-compiler.cpp
#include "slang-downstream-compiler.h"

#include "core/slang-blob.h"
#include "core/slang-castable.h"
#include "core/slang-char-util.h"
#include "core/slang-common.h"
#include "core/slang-io.h"
#include "core/slang-shared-library.h"
#include "core/slang-string-util.h"
#include "core/slang-type-text-util.h"
#include "slang-artifact-associated-impl.h"
#include "slang-artifact-desc-util.h"
#include "slang-artifact-helper.h"
#include "slang-artifact-impl.h"
#include "slang-artifact-representation-impl.h"
#include "slang-artifact-util.h"
#include "slang-com-helper.h"

namespace Slang
{

/* !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!! DownstreamCompilerBase !!!!!!!!!!!!!!!!!!!!!!!!!!!!!*/

SlangResult DownstreamCompilerBase::convert(
    IArtifact* from,
    const ArtifactDesc& to,
    IArtifact** outArtifact)
{
    SLANG_UNUSED(from);
    SLANG_UNUSED(to);
    SLANG_UNUSED(outArtifact);

    return SLANG_E_NOT_AVAILABLE;
}

void* DownstreamCompilerBase::castAs(const Guid& guid)
{
    if (auto ptr = getInterface(guid))
    {
        return ptr;
    }
    return getObject(guid);
}

void* DownstreamCompilerBase::getInterface(const Guid& guid)
{
    if (guid == ISlangUnknown::getTypeGuid() || guid == ICastable::getTypeGuid() ||
        guid == IDownstreamCompiler::getTypeGuid())
    {
        return static_cast<IDownstreamCompiler*>(this);
    }

    return nullptr;
}

void* DownstreamCompilerBase::getObject(const Guid& guid)
{
    // The path-provider capability is not ISlangUnknown-based, so it is exposed only as a borrowed
    // object via castAs/getObject -- never through getInterface, which also backs the ref-counting
    // queryInterface and so must hand out only releasable ISlangUnknown-derived interfaces.
    if (guid == IDownstreamCompilerPathProvider::getTypeGuid())
    {
        return static_cast<IDownstreamCompilerPathProvider*>(this);
    }
    return nullptr;
}

SlangResult DownstreamCompilerBase::getPathFromSymbol(void* symbolInLib, slang::IBlob** outPath)
{
    String path = SharedLibraryUtils::getSharedLibraryFileName(symbolInLib);
    if (path.getLength() == 0)
        return SLANG_E_NOT_AVAILABLE;
    *outPath = StringBlob::moveCreate(path).detach();
    return SLANG_OK;
}

/* !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!! CommandLineDownstreamCompiler !!!!!!!!!!!!!!!!!!!!!!*/

// Gives up the ownership of each file of `artifacts` that exists, so that releasing the
// artifacts leaves those files in place.
static void disownExistingFiles(const List<ComPtr<IArtifact>>& artifacts)
{
    for (IArtifact* artifact : artifacts)
    {
        if (!artifact->exists())
            continue;
        if (auto fileRep = findRepresentation<IOSFileArtifactRepresentation>(artifact))
            fileRep->disown();
    }
}

SlangResult CommandLineDownstreamCompiler::compile(
    const CompileOptions& inOptions,
    IArtifact** outArtifact)
{
    if (!isVersionCompatible(inOptions))
    {
        // Not possible to compile with this version of the interface.
        // TODO: Fix other `IDownstreamCompiler::compile` implementations not always writing to
        // `outArtifact` when returning early.
        const auto targetDesc = ArtifactDescUtil::makeDescForCompileTarget(inOptions.targetType);
        auto artifact = ArtifactUtil::createArtifact(targetDesc);
        auto diagnostics = ArtifactDiagnostics::create();
        ArtifactUtil::addAssociated(artifact, diagnostics);
        *outArtifact = artifact.detach();
        return SLANG_E_NOT_IMPLEMENTED;
    }

    CompileOptions options = getCompatibleVersion(&inOptions);
    const auto targetDesc = ArtifactDescUtil::makeDescForCompileTarget(options.targetType);

    // Create the result artifact and diagnostics early so every error path can return them.
    auto resultArtifact = ArtifactUtil::createArtifact(targetDesc);
    auto diagnostics = ArtifactDiagnostics::create();
    ArtifactUtil::addAssociated(resultArtifact, diagnostics);

    // Copy the command line options
    CommandLine cmdLine(m_cmdLine);

    auto helper = DefaultArtifactHelper::getSingleton();

    List<ComPtr<IArtifact>> artifactList;

    // It may be necessary to produce a temporary file 'lock file'.
    ComPtr<IOSFileArtifactRepresentation> lockFile;

    // The allocator can be used for items that are not kept in scope by the options
    String modulePath;

    // If no module path is set we will need to generate one
    if (options.modulePath.count == 0)
    {
        // We could use the path to the source, or use the source name/paths as defined on the
        // artifact For now we just go with a lock file based on "slang-generated".
        SlangResult lockRes =
            helper->createLockFile(asCharSlice(toSlice("slang-generated")), lockFile.writeRef());
        if (SLANG_FAILED(lockRes))
        {
            diagnostics->setResult(lockRes);
            *outArtifact = resultArtifact.detach();
            return lockRes;
        }

        auto lockArtifact = Artifact::create(
            ArtifactDesc::make(ArtifactKind::Base, ArtifactPayload::Lock, ArtifactStyle::None));
        lockArtifact->addRepresentation(lockFile);

        artifactList.add(lockArtifact);

        // Add the source files such that they can exist
        modulePath = lockFile->getPath();

        options.modulePath = SliceUtil::asTerminatedCharSlice(modulePath);
    }

    // Append command line args to the end of cmdLine using the target specific function for the
    // specified options
    SlangResult argsRes = calcArgs(options, cmdLine);
    if (SLANG_FAILED(argsRes))
    {
        diagnostics->setResult(argsRes);
        *outArtifact = resultArtifact.detach();
        return argsRes;
    }

    // The 'productArtifact' is the main product produced from the compilation - the
    // executable/sharedlibrary/object etc
    ComPtr<IArtifact> productArtifact;
    {
        List<ComPtr<IArtifact>> artifacts;
        SlangResult productsRes =
            calcCompileProducts(options, DownstreamProductFlag::All, lockFile, artifacts);
        if (SLANG_FAILED(productsRes))
        {
            diagnostics->setResult(productsRes);
            *outArtifact = resultArtifact.detach();
            return productsRes;
        }

        // The compile removes the files that it creates, and none that was there before it.
        // When the caller chose the module path, the path of a product can hold a file of the
        // caller that the compiler does not write: a static library `image.lib` beside the
        // sources of `image.exe`, for which the linker writes no import library. We cannot tell
        // afterwards whether the compiler replaced a file, so every file that is there now stays
        // the caller's. A module path that comes from our lock file is unique to this compile,
        // so only what an earlier compile left behind can be at a path derived from it.
        if (!lockFile)
            disownExistingFiles(artifacts);

        for (IArtifact* artifact : artifacts)
        {
            // The main artifact must be in the list, so add it if we find it
            if (artifact->getDesc() == targetDesc)
            {
                SLANG_ASSERT(productArtifact == nullptr);
                productArtifact = artifact;
            }

            artifactList.add(ComPtr<IArtifact>(artifact));
        }
    }

    SLANG_ASSERT(productArtifact);
    // Somethings gone wrong if we don't find the main artifact
    if (!productArtifact)
    {
        diagnostics->setResult(SLANG_FAIL);
        *outArtifact = resultArtifact.detach();
        return SLANG_FAIL;
    }

    ExecuteResult exeRes;

#if 0
    // Test
    {
        String line = ProcessUtil::getCommandLineString(cmdLine);
        printf("%s", line.getBuffer());
    }
#endif

    // Execute the compiler
    // Note: Don't use SLANG_RETURN_ON_FAIL here because we want to parse diagnostics
    // even if the compiler exits with non-zero code (e.g., link errors)
    SlangResult executeResult = ProcessUtil::execute(cmdLine, exeRes);

#if 0
    {
        printf("stdout=\"%s\"\nstderr=\"%s\"\nret=%d\n", exeRes.standardOutput.getBuffer(), exeRes.standardError.getBuffer(), int(exeRes.resultCode));
    }
#endif

    // If execute completely failed (couldn't run the process), return failure
    if (SLANG_FAILED(executeResult))
    {
        diagnostics->setResult(executeResult);
        *outArtifact = resultArtifact.detach();
        return executeResult;
    }

    // Go through the list of artifacts in the artifactList and check if they exist.
    //
    // This is useful because `calcCompileProducts` is conservative and may produce artifacts for
    // products that aren't actually produced, by the compilation.
    {

        Count count = artifactList.getCount();
        for (Index i = 0; i < count; ++i)
        {
            IArtifact* artifact = artifactList[i];

            if (!artifact->exists())
            {
                // We should find a file rep and if we do we can disown it. Disowning will mean
                // when scope is lost the rep won't try and delete the (apparently non existing)
                // backing file.
                if (auto fileRep = findRepresentation<IOSFileArtifactRepresentation>(artifact))
                {
                    fileRep->disown();
                }

                // If the main artifact doesn't exist, we don't have a main artifact
                if (artifact == productArtifact)
                {
                    productArtifact.setNull();
                }

                // Remove from the list
                artifactList.removeAt(i);
                --count;
                --i;
            }
        }
    }

    // Parse output into diagnostics after the cleanup loop so that non-existent file
    // artifacts are disowned before any early return.
    SlangResult parseRes = parseOutput(exeRes, diagnostics);
    if (SLANG_FAILED(parseRes))
    {
        diagnostics->setResult(parseRes);
        *outArtifact = resultArtifact.detach();
        return parseRes;
    }

    // Add all of the source artifacts, that are temporary on the file system, such that they can
    // stay in scope for debugging
    for (auto sourceArtifact : options.sourceArtifacts)
    {
        if (auto fileRep = findRepresentation<IOSFileArtifactRepresentation>(sourceArtifact))
        {
            // If it has a lock file we can assume it's a temporary
            if (fileRep->getLockFile())
            {
                artifactList.add(ComPtr<IArtifact>(sourceArtifact));
            }
        }
    }

    // Find the rep from the 'main' artifact, we'll just use the same representation on the output
    // artifact. Sharing is desirable, because the rep owns the file.
    if (auto fileRep = productArtifact
                           ? findRepresentation<IOSFileArtifactRepresentation>(productArtifact)
                           : nullptr)
    {
        resultArtifact->addRepresentation(fileRep);
    }

    // Add the artifact list if there is anything in it
    if (artifactList.getCount())
    {
        // Holds all of the artifacts that are related to the final artifact - such as debug
        // files, ancillary file and lock files
        auto artifactContainer = ArtifactUtil::createArtifact(ArtifactDesc::make(
            ArtifactKind::Container,
            ArtifactPayload::Unknown,
            ArtifactStyle::Unknown));

        auto slice = SliceUtil::asSlice(artifactList);

        artifactContainer->setChildren(slice.data, slice.count);

        resultArtifact->addAssociated(artifactContainer);
    }

    *outArtifact = resultArtifact.detach();
    return SLANG_OK;
}

} // namespace Slang
