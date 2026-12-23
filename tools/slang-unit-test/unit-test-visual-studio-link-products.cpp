// unit-test-visual-studio-link-products.cpp

#include "compiler-core/slang-artifact-desc-util.h"
#include "compiler-core/slang-artifact-helper.h"
#include "compiler-core/slang-artifact.h"
#include "compiler-core/slang-downstream-compiler-set.h"
#include "compiler-core/slang-downstream-compiler-util.h"
#include "compiler-core/slang-downstream-compiler.h"
#include "compiler-core/slang-slice-allocator.h"
#include "compiler-core/slang-visual-studio-compiler-util.h"
#include "core/slang-io.h"
#include "core/slang-shared-library.h"
#include "core/slang-string.h"
#include "slang-com-ptr.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

// The linker of Visual Studio writes an import library and an export file beside every image
// that exports a function: beside a shared library, and beside an executable that has a
// `[DllExport]` function. The artifact of a compile owns every file that the compile created, so
// the files are gone once the artifact is released. `slangc` builds an image in the directory
// of temporary files, where a file that the artifact does not own stays for good. The artifact
// does not own a file that was at the path of a product before the compile, such as a static
// library `image.lib` beside an executable `image.exe` that exports nothing.

namespace VisualStudioLinkProductsTest
{

// The name of the source file in the directory of the test.
static const char kSourceName[] = "source.c";

// A source that exports a function and that has a `main`, so that a shared library and an
// executable built from it both export a function.
static const char kSource[] = "__declspec(dllexport) int addOne(int value)\n"
                              "{\n"
                              "    return value + 1;\n"
                              "}\n"
                              "int main(void)\n"
                              "{\n"
                              "    return addOne(-1);\n"
                              "}\n";

// A source that exports nothing, so that the linker writes no import library and no export
// file beside its executable.
static const char kSourceWithoutExport[] = "int main(void)\n"
                                           "{\n"
                                           "    return 0;\n"
                                           "}\n";

// A source that compiles and does not link, because nothing defines `missing`.
static const char kSourceThatDoesNotLink[] = "int missing(void);\n"
                                             "int main(void)\n"
                                             "{\n"
                                             "    return missing();\n"
                                             "}\n";

// The text of a file that the caller has at the path of a product before the compile.
static const char kTextOfExistingFile[] = "a file that the compile did not write";

// Removes the directory of the test, with what is left in it, when the test ends.
struct TemporaryDirectory
{
    String path;

    ~TemporaryDirectory()
    {
        if (path.getLength())
            Path::removeNonEmpty(path);
    }
};

// Collects the names of the entries of a directory.
struct EntryNames : Path::Visitor
{
    List<String> names;

    void accept(Path::Type type, const UnownedStringSlice& name) override
    {
        SLANG_UNUSED(type);
        names.add(name);
    }
};

// Writes `source` into `directory` and builds an image of `targetType` from it with `compiler`,
// which writes every file of the compile into `directory`. The module path of the compile is
// `image` in that directory.
static ComPtr<IArtifact> compileSource(
    IDownstreamCompiler* compiler,
    const String& directory,
    const char* source,
    SlangCompileTarget targetType)
{
    const String sourcePath = Path::combine(directory, kSourceName);
    const String modulePath = Path::combine(directory, "image");

    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(File::writeAllText(sourcePath, String(source))));

    ComPtr<IArtifact> sourceArtifact;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(DefaultArtifactHelper::getSingleton()->createOSFileArtifact(
        ArtifactDescUtil::makeDescForSourceLanguage(SLANG_SOURCE_LANGUAGE_C),
        asCharSlice(sourcePath.getUnownedSlice()),
        sourceArtifact.writeRef())));

    DownstreamCompileOptions options;
    options.sourceLanguage = SLANG_SOURCE_LANGUAGE_C;
    options.targetType = targetType;
    options.sourceArtifacts = makeSlice(sourceArtifact.readRef(), 1);
    options.modulePath = SliceUtil::asTerminatedCharSlice(modulePath);

    ComPtr<IArtifact> artifact;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(compiler->compile(options, artifact.writeRef())));
    return artifact;
}

// Checks that `directory` holds the source and the entries named in `otherNames`, and nothing
// else.
static void checkEntriesLeft(const String& directory, List<String> otherNames)
{
    otherNames.add(kSourceName);
    otherNames.sort();

    EntryNames entries;
    SLANG_CHECK(SLANG_SUCCEEDED(Path::find(directory, nullptr, &entries)));
    entries.names.sort();

    bool isAsExpected = entries.names.getCount() == otherNames.getCount();
    for (Index i = 0; isAsExpected && i < otherNames.getCount(); i++)
        isAsExpected = entries.names[i] == otherNames[i];
    if (!isAsExpected)
    {
        StringBuilder text;
        text << "the compile left these entries in its directory:";
        for (const auto& name : entries.names)
            text << " " << name;
        getTestReporter()->message(TestMessageType::TestFailure, text.getBuffer());
    }
    SLANG_CHECK(isAsExpected);
}

// Builds an image of `targetType` that exports a function, and checks that only the source is
// left in `directory` once the artifact of the image is released.
static void checkProductsAreRemoved(
    IDownstreamCompiler* compiler,
    const String& directory,
    SlangCompileTarget targetType)
{
    ComPtr<IArtifact> artifact = compileSource(compiler, directory, kSource, targetType);
    SLANG_CHECK_ABORT(artifact && artifact->exists());

    // The linker wrote the two files that the test is about.
    const String modulePath = Path::combine(directory, "image");
    SLANG_CHECK(File::exists(modulePath + ".lib"));
    SLANG_CHECK(File::exists(modulePath + ".exp"));

    artifact.setNull();

    checkEntriesLeft(directory, List<String>());
}

// Builds an executable from `source`, which exports nothing, while a file of the caller is at
// the path of the import library and another one at the path of the export file, and checks
// that both files hold their text once the artifact of the compile is released. `links` says
// whether the linker makes an executable from `source`.
static void checkExistingFilesAreKept(
    IDownstreamCompiler* compiler,
    const String& directory,
    const char* source,
    bool links)
{
    List<String> existingNames;
    existingNames.add("image.lib");
    existingNames.add("image.exp");
    for (const auto& name : existingNames)
    {
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(
            File::writeAllText(Path::combine(directory, name), String(kTextOfExistingFile))));
    }

    ComPtr<IArtifact> artifact = compileSource(compiler, directory, source, SLANG_HOST_EXECUTABLE);
    SLANG_CHECK_ABORT(artifact);
    SLANG_CHECK(artifact->exists() == links);

    artifact.setNull();

    for (const auto& name : existingNames)
    {
        String text;
        SLANG_CHECK(SLANG_SUCCEEDED(File::readAllText(Path::combine(directory, name), text)));
        SLANG_CHECK(text == kTextOfExistingFile);
    }

    // The files that the compile created are gone, as they are without the files of the caller.
    checkEntriesLeft(directory, existingNames);

    for (const auto& name : existingNames)
        File::remove(Path::combine(directory, name));
}

} // namespace VisualStudioLinkProductsTest

// The compiler of Visual Studio builds an executable and a shared library that export a
// function, and the directory of the compile holds none of its files afterwards. It also builds
// an executable that exports nothing, and tries to build one that does not link, beside files
// that have the names of the import library and of the export file, and those files stay.
SLANG_UNIT_TEST(visualStudioLinkProducts, NoRenderApi)
{
    using namespace VisualStudioLinkProductsTest;

    // Only the compiler of Visual Studio writes these files, so the test looks for no other
    // compiler, and it has nothing to check on a host without Visual Studio.
    RefPtr<DownstreamCompilerSet> compilerSet(new DownstreamCompilerSet());
    VisualStudioCompilerUtil::locateCompilers(
        String(),
        DefaultSharedLibraryLoader::getSingleton(),
        compilerSet);
    DownstreamCompilerUtil::updateDefaults(compilerSet);
    IDownstreamCompiler* compiler = compilerSet->getDefaultCompiler(SLANG_SOURCE_LANGUAGE_C);
    if (!compiler)
    {
        SLANG_IGNORE_TEST;
    }

    // `generateTemporary` makes a file with a name that no other file has. The test replaces
    // the file by a directory of the same name.
    TemporaryDirectory directory;
    String directoryPath;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(
        File::generateTemporary(UnownedStringSlice("slang-link-products"), directoryPath)));
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(File::remove(directoryPath)));
    SLANG_CHECK_ABORT(Path::createDirectory(directoryPath));
    directory.path = directoryPath;

    checkProductsAreRemoved(compiler, directoryPath, SLANG_HOST_EXECUTABLE);
    checkProductsAreRemoved(compiler, directoryPath, SLANG_HOST_SHARED_LIBRARY);

    checkExistingFilesAreKept(compiler, directoryPath, kSourceWithoutExport, true);
    checkExistingFilesAreKept(compiler, directoryPath, kSourceThatDoesNotLink, false);
}
