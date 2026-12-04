#ifndef TEST_TARGET_UTIL_H
#define TEST_TARGET_UTIL_H

#include "core/slang-dictionary.h"
#include "core/slang-list.h"
#include "core/slang-render-api-util.h"
#include "core/slang-string.h"
#include "slang.h"

namespace Slang
{

// A target that a `COMPARE_COMPUTE` test line can name in its `targets=` option. There is one bit
// for each target, so that a list of targets is a set of bits: `all-vk-cuda` is
// `AllOf & ~(Vk | Cuda)`.
//
// `Vk` and `Glsl` use the same render API (Vulkan). The Slang compiler takes a different path for
// each of them, so they are two targets, and `RenderApiFlag` cannot tell them apart.
//
// Use a struct wrapped Enum instead of enum class, as `RenderApiFlag` does, so that the values can
// be manipulated as integrals.
struct TestTargetFlag
{
    enum Enum
    {
        Vk = 1 << 0,
        Glsl = 1 << 1,
        Dx11 = 1 << 2,
        Dx12 = 1 << 3,
        Metal = 1 << 4,
        Cuda = 1 << 5,
        Cpu = 1 << 6,
        Wgpu = 1 << 7,
        Llvm = 1 << 8,
        AllOf = (1 << 9) - 1, ///< All bits set
    };
};
typedef uint32_t TestTargetFlags;

// The description of one target.
struct TestTarget
{
    // The bit of the target.
    TestTargetFlag::Enum flag;

    // The name that the author writes in `targets=`, for example `glsl`. It has no hyphen and no
    // comma, because `all-<name>` and the list of options use them.
    const char* label;

    // The render API that the target runs on.
    RenderApiType api;

    // The arguments that select the target in `render-test`. The list ends with a null pointer.
    const char* renderTestArgs[3];
};

// Returns the number of targets, and the target at `index`. The targets have the order of the bits.
Index getTestTargetCount();
const TestTarget& getTestTargetAt(Index index);

// Returns the target that has the bit `flag`. `flag` must have exactly one bit of `AllOf`.
const TestTarget& getTestTarget(TestTargetFlags flag);

// Returns true if the test command accepts the `targets=` option.
//
// The commands that run `render-test` and compare a buffer accept it, because the buffer is the
// same on every target. Commands that check the text from `slangc` do not accept it yet, because
// that text is different on every target.
bool isTargetsOptionSupportedByCommand(const UnownedStringSlice& command);

// Appends the `render-test` arguments of `target` to `ioArgs`.
void appendTestTargetArgs(const TestTarget& target, List<String>& ioArgs);

// Returns the macro definition that `slang-test` passes to the Slang compiler (as
// `-Xslang <definition>`) for the test of `target`. The name of the macro is `SLANG_TEST_` and the
// label in capital letters. For example, `metal` gives `-DSLANG_TEST_METAL` and `glsl` gives
// `-DSLANG_TEST_GLSL`. A shader uses the macro to pick the code for one target:
//
//     #if defined(SLANG_TEST_METAL)
//
// A label has only letters and digits, so the result is a valid macro name.
String getTestTargetDefinition(const TestTarget& target);

// Returns true if `name` is `all` or the label of a target.
bool isTestTargetName(const UnownedStringSlice& name);

// Turns the value of a `targets=` option into a set of targets.
//
// The value is a list of tokens that a plus sign separates, for example `vk+cpu`. A comma does
// not work as a separator, because it separates the options of a test line. A token is one of
// these:
//
//   all         every target;
//   none        no target, so the line makes no test. It is the whole value;
//   <name>      the target with that label;
//   all-<name>  every target except the target with that label.
//
// An `all-<name>` token can remove more than one target: a hyphen between the names adds one. For
// example, `all-vk-cuda` is every target except `vk` and `cuda`, and `vk+cpu` is these two
// targets. There is no other way to remove a target: a token such as `-vk` is an unknown name.
//
// The result is the union (the OR) of the tokens. The result of `none` is 0, and it is a valid
// result. Every other value must select at least one target.
//
// Returns `SLANG_E_INVALID_ARG` and sets `outError` for an unknown name, an empty token, or an
// empty result that is not `none`. A name that is wrong must be an error, because a silent skip
// would run the test on fewer targets than the author wants.
SlangResult parseTestTargets(
    const UnownedStringSlice& value,
    TestTargetFlags& outTargets,
    String& outError);

// Returns the render API that an argument of `args` names, for example Vulkan for `-vk`. It
// returns `RenderApiType::Unknown` if no argument names one. The path arguments of the compiler
// (`-emit-spirv-via-glsl`) do not name an API; `getTargetsOptionForArgs` classifies those.
RenderApiType getRenderApiFromArgs(const List<String>& args);

// Returns true if an argument of `args` names a language that implies a render API, for example
// `-hlsl-rewrite` (Direct3D 11) or `-wgsl` (WebGPU). The language `slang` does not count, because
// it is the default.
bool hasImplicitDeviceLanguageArg(const List<String>& args);

// Returns the option `targets=` that replaces the arguments of the test line that choose the
// target, for example `targets=vk` for `-vk`, or `targets=glsl` for `-emit-spirv-via-glsl`. The
// arguments are a render API (`-vk`), a language that implies one (`-wgsl`), or the path of the
// compiler to the code of the target (`-emit-spirv-via-glsl`). A language argument maps to no
// single target, so the returned option is the literal `targets=<name>`: the author picks the
// actual name from the labels of the targets. It returns an empty string if the arguments do not
// choose the target.
String getTargetsOptionForArgs(const List<String>& args);

// Returns true if the test is a line that runs once for each of its targets: a line of a command
// that accepts `targets=`, whose `target` is 0 (it is not the test of one target of such a line),
// and whose arguments do not choose the target with an argument.
//
// Consider this line:
//
//     //TEST:COMPARE_COMPUTE(filecheck-buffer=CHECK): -output-using-type
//
// The author does not choose an API. `slang-test` runs the line for each target (`targets=all`),
// and the line itself does not run. A line with an argument that chooses the target, as in
// `-output-using-type -vk`, has the old format. It is not a line of this kind: the check
// (`checkTestLineTargets`) rejects it and the caller reports an invalid test line. The test of
// one target has the same command, but it carries its target in the `target` parameter, so it is
// not a line.
bool isMultiTargetLine(
    const UnownedStringSlice& command,
    const List<String>& args,
    TestTargetFlags target);

// The result of checking one test line against the old-format rule:
//
//   `Ok`                        the line is fine; the caller adds it to the test list;
//   `ErrorBoth`                 the line has the option `targets=` and an argument that chooses
//                               the target, so the two choose the target twice;
//   `ErrorOldFormatArgument`    an enabled line chooses the target with an argument.
//
// A line that `DISABLE_TEST` disables does not run, so an old-format argument on it is no error:
// the check returns `Ok`, and the caller adds the line like any other line without `targets=`.
// The two-choose-twice error fires even when `DISABLE_TEST` disables the line, because the line
// is wrong in every state. A command that does not accept `targets=` accepts the arguments as
// plain arguments, so the check returns `Ok` for its lines.
//
// A test whose `target` is not 0 is the test of one target of a line with `targets=`: its
// arguments include the target's own arguments by construction, so the check returns `Ok` — the
// rule validates authored lines, which have `target` 0.
//
// The check returns the error text in `outError` (the caller prefixes it with "Invalid test line
// in file '<file>': "), or an empty string for `Ok`.
enum class TestLineTargetsCheck
{
    Ok,
    ErrorBoth,
    ErrorOldFormatArgument,
};
TestLineTargetsCheck checkTestLineTargets(
    const UnownedStringSlice& command,
    const Dictionary<String, String>& commandOptions,
    const List<String>& args,
    bool isEnabled,
    TestTargetFlags target,
    String& outError);

} // namespace Slang

#endif
