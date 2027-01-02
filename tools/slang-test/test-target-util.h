#ifndef TEST_TARGET_UTIL_H
#define TEST_TARGET_UTIL_H

#include "core/slang-list.h"
#include "core/slang-render-api-util.h"
#include "core/slang-string.h"
#include "slang.h"

namespace Slang
{

// A target that a test line can name in its `targets=` option. There is one bit for each target,
// so that a list of targets is a set of bits: `all-vk-cuda` is `AllOf & ~(Vk | Cuda)`. A
// `COMPARE_COMPUTE` line can name every target, and an `EXECUTABLE` line can name `cpp` and `llvm`
// (see `getSupportedTestTargets`).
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
        Cpp = 1 << 6,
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

    // The render API that the target runs on. The options `-api` and `-synthesizedTestApi` of
    // `slang-test` select tests by this API, and not by the label. For example, `-api cpu` runs
    // the tests of the target `cpp`.
    RenderApiType api;

    // The arguments that select the target in `render-test`. The list ends with a null pointer.
    const char* renderTestArgs[3];

    // The arguments that select the target in `slangc`, for a command that builds a program for
    // the host (`EXECUTABLE`). The list ends with a null pointer. It is empty for a target that
    // no such command supports.
    const char* slangcArgs[2];

    // The label that the target had before it was renamed, or null. `targets=` accepts this name
    // as another name of the target, and `slang-test` prints a warning that names `label` (see
    // `replaceDeprecatedTestTargetNames`). We keep the old name for some time, because the test
    // lines of the branches and pull requests that started before the rename have it: without
    // it, they fail with an unknown name after they merge the rename. The old name can be removed
    // when the test runs of CI print the warning no more.
    const char* deprecatedLabel;
};

// Returns the number of targets, and the target at `index`. The targets have the order of the bits.
Index getTestTargetCount();
const TestTarget& getTestTargetAt(Index index);

// Returns the target that has the bit `flag`. `flag` must have exactly one bit of `AllOf`.
const TestTarget& getTestTarget(TestTargetFlags flag);

// Returns true if the test command accepts the `targets=` option.
//
// The commands that run `render-test` and compare a buffer accept it, because the buffer is the
// same on every target. `EXECUTABLE` accepts it, because the output of a program is the same
// whether the C++ compiler or LLVM builds it. Commands that check the text from `slangc` do not
// accept it yet, because that text is different on every target.
bool isTargetsOptionSupportedByCommand(const UnownedStringSlice& command);

// Returns the targets that a line of the test command can name in `targets=`, which are also the
// targets of `all`. The result is 0 for a command that does not accept `targets=`.
TestTargetFlags getSupportedTestTargets(const UnownedStringSlice& command);

// Returns the targets of a line of the test command that has no `targets=`. Such a line means
// `targets=all`: a `COMPARE_COMPUTE` line runs on every target, and an `EXECUTABLE` line runs on
// `cpp` and on `llvm`. A test that belongs to one target names it in `targets=`.
TestTargetFlags getDefaultTestTargets(const UnownedStringSlice& command);

// Appends the arguments that select `target` in a test of `command` to `ioArgs`. They are the
// `render-test` arguments of the target, or its `slangc` arguments for `EXECUTABLE`.
void appendTestTargetArgs(
    const UnownedStringSlice& command,
    const TestTarget& target,
    List<String>& ioArgs);

// Returns the macro definition that `slang-test` passes to the Slang compiler (as
// `-Xslang <definition>`) for the test of `target`. The name of the macro is `TARGETS_` and the
// label in capital letters. For example, `metal` gives `-DTARGETS_METAL` and `glsl` gives
// `-DTARGETS_GLSL`. A shader uses the macro to pick the code for one target:
//
//     #if defined(TARGETS_METAL)
//
// A label has only letters and digits, so the result is a valid macro name. The deprecated label
// of a target has no macro.
String getTestTargetDefinition(const TestTarget& target);

// Returns true if `name` is `all`, `none`, or a name of a target: its label or its deprecated
// label.
bool isTestTargetName(const UnownedStringSlice& name);

// Returns `value`, the value of a `targets=` option, with each deprecated label replaced by the
// label of its target. For example, `all-cpu` gives `all-cpp`. The result equals `value` if it
// has no deprecated label, so the caller compares the two to decide whether to print a warning.
String replaceDeprecatedTestTargetNames(const UnownedStringSlice& value);

// Turns the value of a `targets=` option into a set of targets. `supportedTargets` are the targets
// that the command of the test line supports (see `getSupportedTestTargets`).
//
// The value is a list of tokens that a plus sign separates, for example `vk+cpp`. A comma does
// not work as a separator, because it separates the options of a test line. A token is one of
// these:
//
//   all         every target that the command supports;
//   none        no target, so the line makes no test. It is the whole value;
//   <name>      the target with that label;
//   all-<name>  every target that the command supports except the target with that label.
//
// An `all-<name>` token can remove more than one target: a hyphen between the names adds one. For
// example, `all-vk-cuda` is every target except `vk` and `cuda`, and `vk+cpp` is these two
// targets. There is no other way to remove a target: a token such as `-vk` is an unknown name.
//
// A `<name>` can also be the deprecated label of a target (`TestTarget::deprecatedLabel`), which
// selects the same target as its label.
//
// The result is the union (the OR) of the tokens. The result of `none` is 0, and it is a valid
// result. Every other value must select at least one target.
//
// Returns `SLANG_E_INVALID_ARG` and sets `outError` for an unknown name, a target that the command
// does not support, an empty token, or an empty result that is not `none`. A name that is wrong
// must be an error, because a silent skip would run the test on fewer targets than the author
// wants.
SlangResult parseTestTargets(
    const UnownedStringSlice& value,
    TestTargetFlags supportedTargets,
    TestTargetFlags& outTargets,
    String& outError);

} // namespace Slang

#endif
