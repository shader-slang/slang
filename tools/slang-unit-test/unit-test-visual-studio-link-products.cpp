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
// `[DllExport]` function. The artifact of a compile owns every file that the compile wrote, so
// the files are gone once the artifact is released. `slangc` builds an image in the directory
// of temporary files, where a file that the artifact does not own stays for good.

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

// Builds an image of `targetType` from the source in `directory` with `compiler`, which writes
// every file of the compile into `directory`, and checks that only the source is left there
// once the artifact of the image is released.
static void checkProductsAreRemoved(
    IDownstreamCompiler* compiler,
    const String& directory,
    SlangCompileTarget targetType)
{
    const String sourcePath = Path::combine(directory, kSourceName);
    const String modulePath = Path::combine(directory, "image");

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
    SLANG_CHECK_ABORT(artifact && artifact->exists());

    // The linker wrote the two files that the test is about.
    SLANG_CHECK(File::exists(modulePath + ".lib"));
    SLANG_CHECK(File::exists(modulePath + ".exp"));

    artifact.setNull();

    EntryNames entries;
    SLANG_CHECK(SLANG_SUCCEEDED(Path::find(directory, nullptr, &entries)));
    const bool onlySourceIsLeft = entries.names.getCount() == 1 && entries.names[0] == kSourceName;
    if (!onlySourceIsLeft)
    {
        StringBuilder text;
        text << "the compile left these entries in its directory:";
        for (const auto& name : entries.names)
            text << " " << name;
        getTestReporter()->message(TestMessageType::TestFailure, text.getBuffer());
    }
    SLANG_CHECK(onlySourceIsLeft);
}

} // namespace VisualStudioLinkProductsTest

// The compiler of Visual Studio builds an executable and a shared library that export a
// function, and the directory of the compile holds none of its files afterwards.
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

    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(
        File::writeAllText(Path::combine(directoryPath, kSourceName), String(kSource))));

    checkProductsAreRemoved(compiler, directoryPath, SLANG_HOST_EXECUTABLE);
    checkProductsAreRemoved(compiler, directoryPath, SLANG_HOST_SHARED_LIBRARY);
}
