#include "test-target-util.h"

#include "core/slang-char-util.h"

namespace Slang
{

// `vk` and `glsl` use the Vulkan API, but the Slang compiler takes a different path for each of
// them: `vk` emits SPIR-V directly, and `glsl` emits GLSL and then compiles it to SPIR-V. They are
// two targets. Each one has its path in its arguments, so a run that changes the default path of
// the suite (`-emit-spirv-via-glsl`) does not make them the same test.
//
// `cpp` and `llvm` are also the two paths of the compiler to a program for the host: `cpp` emits
// C++ and compiles it, and `llvm` emits object code with LLVM. They name the path in their `slangc`
// arguments for the same reason. Both are CPU targets, so the label names the back end. The render
// API of `cpp` keeps the name `cpu` (`RenderApiType::CPU`), which is also what `render-test` calls
// it (`-cpu`).
//
// The label of `cpp` was `cpu`, and `targets=` still accepts that name (see
// `TestTarget::deprecatedLabel`).
static const TestTarget kTestTargets[] = {
    {TestTargetFlag::Vk, "vk", RenderApiType::Vulkan, {"-vk", "-emit-spirv-directly", nullptr}, {}},
    {TestTargetFlag::Glsl,
     "glsl",
     RenderApiType::Vulkan,
     {"-vk", "-emit-spirv-via-glsl", nullptr},
     {}},
    {TestTargetFlag::Dx11, "dx11", RenderApiType::D3D11, {"-dx11", nullptr, nullptr}, {}},
    {TestTargetFlag::Dx12, "dx12", RenderApiType::D3D12, {"-dx12", nullptr, nullptr}, {}},
    {TestTargetFlag::Metal, "metal", RenderApiType::Metal, {"-metal", nullptr, nullptr}, {}},
    {TestTargetFlag::Cuda, "cuda", RenderApiType::CUDA, {"-cuda", nullptr, nullptr}, {}},
    {TestTargetFlag::Cpp,
     "cpp",
     RenderApiType::CPU,
     {"-cpu", nullptr, nullptr},
     {"-emit-cpu-via-cpp", nullptr},
     "cpu"},
    {TestTargetFlag::Wgpu, "wgpu", RenderApiType::WebGPU, {"-wgpu", nullptr, nullptr}, {}},
    {TestTargetFlag::Llvm,
     "llvm",
     RenderApiType::LLVM,
     {"-llvm", nullptr, nullptr},
     {"-emit-cpu-via-llvm", nullptr}},
};

// The way that the lines of one test command use the targets.
struct TestCommandTargets
{
    const char* command;

    // The targets that a line can name in `targets=`. A line that has no `targets=` runs on
    // all of them.
    TestTargetFlags supported;

    // True if a test of the command runs `slangc`, and false if it runs `render-test`. A test
    // gets the arguments of its target for that tool.
    bool runsSlangc;
};

static const TestCommandTargets kTestCommandTargets[] = {
    {"COMPARE_COMPUTE", TestTargetFlag::AllOf, false},
    {"COMPARE_COMPUTE_EX", TestTargetFlag::AllOf, false},
    {"COMPARE_RENDER_COMPUTE", TestTargetFlag::AllOf, false},
    {"EXECUTABLE", TestTargetFlag::Cpp | TestTargetFlag::Llvm, true},
};

// Returns the entry of `command` in `kTestCommandTargets`, or null if the command does not accept
// `targets=`.
static const TestCommandTargets* findTestCommandTargets(const UnownedStringSlice& command)
{
    for (const auto& commandTargets : kTestCommandTargets)
    {
        if (command == commandTargets.command)
            return &commandTargets;
    }
    return nullptr;
}

Index getTestTargetCount()
{
    return SLANG_COUNT_OF(kTestTargets);
}

const TestTarget& getTestTargetAt(Index index)
{
    SLANG_ASSERT(index >= 0 && index < getTestTargetCount());
    return kTestTargets[index];
}

const TestTarget& getTestTarget(TestTargetFlags flag)
{
    for (const auto& target : kTestTargets)
    {
        if (TestTargetFlags(target.flag) == flag)
            return target;
    }
    SLANG_ASSERT_FAILURE("The flag is not the bit of one target.");
    return kTestTargets[0];
}

bool isTargetsOptionSupportedByCommand(const UnownedStringSlice& command)
{
    return findTestCommandTargets(command) != nullptr;
}

TestTargetFlags getSupportedTestTargets(const UnownedStringSlice& command)
{
    const TestCommandTargets* commandTargets = findTestCommandTargets(command);
    return commandTargets ? commandTargets->supported : 0;
}

TestTargetFlags getDefaultTestTargets(const UnownedStringSlice& command)
{
    return getSupportedTestTargets(command);
}

void appendTestTargetArgs(
    const UnownedStringSlice& command,
    const TestTarget& target,
    List<String>& ioArgs)
{
    const TestCommandTargets* commandTargets = findTestCommandTargets(command);
    SLANG_RELEASE_ASSERT(commandTargets && (commandTargets->supported & target.flag));

    const char* const* args =
        commandTargets->runsSlangc ? target.slangcArgs : target.renderTestArgs;
    for (const char* const* arg = args; *arg; ++arg)
        ioArgs.add(*arg);
}

String getTestTargetDefinition(const TestTarget& target)
{
    StringBuilder definition;
    definition << "-DTARGETS_";
    for (const char* c = target.label; *c; ++c)
        definition.appendChar(CharUtil::toUpper(*c));
    return definition.produceString();
}

// Returns the target that `name` names in `targets=`, or null if there is none. The name of a
// target is its label or its deprecated label.
static const TestTarget* findTestTargetByName(const UnownedStringSlice& name)
{
    for (const auto& target : kTestTargets)
    {
        if (name == target.label || (target.deprecatedLabel && name == target.deprecatedLabel))
            return &target;
    }
    return nullptr;
}

// Returns the bit of the target that `name` names in `targets=`, or 0 if there is none.
static TestTargetFlags findTargetFlag(const UnownedStringSlice& name)
{
    const TestTarget* target = findTestTargetByName(name);
    return target ? target->flag : 0;
}

bool isTestTargetName(const UnownedStringSlice& name)
{
    return name == "all" || name == "none" || findTargetFlag(name) != 0;
}

String replaceDeprecatedTestTargetNames(const UnownedStringSlice& value)
{
    // A label has no plus sign and no hyphen, so these two characters and white space end a name
    // in every form of the value (`vk+cpp`, `all-vk-cpp`).
    auto endsName = [](char c) { return c == '+' || c == '-' || CharUtil::isWhitespace(c); };

    StringBuilder result;
    const char* const end = value.end();
    for (const char* cursor = value.begin(); cursor < end;)
    {
        const char* nameEnd = cursor;
        while (nameEnd < end && !endsName(*nameEnd))
            ++nameEnd;

        const UnownedStringSlice name(cursor, nameEnd);
        if (const TestTarget* target = findTestTargetByName(name))
            result << target->label;
        else
            result << name;

        if (nameEnd < end)
            result.appendChar(*nameEnd++);
        cursor = nameEnd;
    }
    return result.produceString();
}

static String getValidNames(TestTargetFlags supportedTargets)
{
    StringBuilder names;
    names << "all";
    for (const auto& target : kTestTargets)
    {
        if (supportedTargets & target.flag)
            names << ", " << target.label;
    }
    return names.produceString();
}

// Sets `outError` for the name `name` of the token `token`, which is not the label of a target
// in `supportedTargets`, and returns the failure.
static SlangResult reportUnknownTarget(
    const UnownedStringSlice& token,
    const UnownedStringSlice& name,
    TestTargetFlags supportedTargets,
    String& outError)
{
    StringBuilder error;
    if (findTargetFlag(name) != 0)
        error << "the command does not support the target '" << name << "'";
    else
        error << "unknown target '" << name << "'";
    if (token != name)
        error << " in '" << token << "'";
    error << ". Valid names are: " << getValidNames(supportedTargets);
    outError = error.produceString();
    return SLANG_E_INVALID_ARG;
}

SlangResult parseTestTargets(
    const UnownedStringSlice& value,
    TestTargetFlags supportedTargets,
    TestTargetFlags& outTargets,
    String& outError)
{
    outTargets = 0;
    TestTargetFlags result = 0;

    // `none` selects no target. It is the whole value, because a union with it has no use.
    if (value.trim() == "none")
        return SLANG_OK;

    // A split that drops the empty segments would hide an empty token, which is an error here.
    UnownedStringSlice rest = value;
    for (bool isLast = false; !isLast;)
    {
        const Index plus = rest.indexOf('+');
        isLast = (plus < 0);
        const UnownedStringSlice token = (isLast ? rest : rest.head(plus)).trim();
        if (!isLast)
            rest = rest.tail(plus + 1);

        if (token.getLength() == 0)
        {
            outError = "'targets=' has an empty name. Add a name, or remove the extra '+'.";
            return SLANG_E_INVALID_ARG;
        }

        if (token == "none")
        {
            outError = "'targets=none' selects no target, so it cannot have another name.";
            return SLANG_E_INVALID_ARG;
        }

        if (token == "all")
        {
            result |= supportedTargets;
        }
        else if (token.startsWith(UnownedStringSlice("all-")))
        {
            // `all-name` is every target without the named targets. A label has no hyphen, so a
            // hyphen between two names, as in `all-vk-cuda`, adds a name.
            TestTargetFlags removed = 0;

            UnownedStringSlice names = token.tail(4);
            for (bool isLastName = false; !isLastName;)
            {
                const Index hyphen = names.indexOf('-');
                isLastName = (hyphen < 0);
                const UnownedStringSlice name = isLastName ? names : names.head(hyphen);
                if (!isLastName)
                    names = names.tail(hyphen + 1);

                const TestTargetFlags flag = findTargetFlag(name) & supportedTargets;
                if (flag == 0)
                    return reportUnknownTarget(token, name, supportedTargets, outError);
                removed |= flag;
            }

            result |= supportedTargets & ~removed;
        }
        else
        {
            const TestTargetFlags flag = findTargetFlag(token) & supportedTargets;
            if (flag == 0)
                return reportUnknownTarget(token, token, supportedTargets, outError);
            result |= flag;
        }
    }

    if (result == 0)
    {
        outError = "'targets=' selects no target. Write 'targets=none' to select no target.";
        return SLANG_E_INVALID_ARG;
    }
    outTargets = result;
    return SLANG_OK;
}

} // namespace Slang
