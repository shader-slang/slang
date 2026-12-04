#include "test-target-util.h"

#include "core/slang-char-util.h"

namespace Slang
{

// `vk` and `glsl` use the Vulkan API, but the Slang compiler takes a different path for each of
// them: `vk` emits SPIR-V directly, and `glsl` emits GLSL and then compiles it to SPIR-V. They are
// two targets. Each one has its path in its arguments, so a run that changes the default path of
// the suite (`-emit-spirv-via-glsl`) does not make them the same test.
static const TestTarget kTestTargets[] = {
    {TestTargetFlag::Vk, "vk", RenderApiType::Vulkan, {"-vk", "-emit-spirv-directly", nullptr}},
    {TestTargetFlag::Glsl, "glsl", RenderApiType::Vulkan, {"-vk", "-emit-spirv-via-glsl", nullptr}},
    {TestTargetFlag::Dx11, "dx11", RenderApiType::D3D11, {"-dx11", nullptr, nullptr}},
    {TestTargetFlag::Dx12, "dx12", RenderApiType::D3D12, {"-dx12", nullptr, nullptr}},
    {TestTargetFlag::Metal, "metal", RenderApiType::Metal, {"-metal", nullptr, nullptr}},
    {TestTargetFlag::Cuda, "cuda", RenderApiType::CUDA, {"-cuda", nullptr, nullptr}},
    {TestTargetFlag::Cpu, "cpu", RenderApiType::CPU, {"-cpu", nullptr, nullptr}},
    {TestTargetFlag::Wgpu, "wgpu", RenderApiType::WebGPU, {"-wgpu", nullptr, nullptr}},
    {TestTargetFlag::Llvm, "llvm", RenderApiType::LLVM, {"-llvm", nullptr, nullptr}},
};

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
    return command == "COMPARE_COMPUTE" || command == "COMPARE_COMPUTE_EX" ||
           command == "COMPARE_RENDER_COMPUTE";
}

void appendTestTargetArgs(const TestTarget& target, List<String>& ioArgs)
{
    for (const char* const* arg = target.renderTestArgs; *arg; ++arg)
        ioArgs.add(*arg);
}

String getTestTargetDefinition(const TestTarget& target)
{
    StringBuilder definition;
    definition << "-DSLANG_TEST_";
    for (const char* c = target.label; *c; ++c)
        definition.appendChar(CharUtil::toUpper(*c));
    return definition.produceString();
}

// Returns the bit of the target that has the label `label`, or 0 if there is none.
static TestTargetFlags findTargetFlag(const UnownedStringSlice& label)
{
    for (const auto& target : kTestTargets)
    {
        if (label == target.label)
            return target.flag;
    }
    return 0;
}

bool isTestTargetName(const UnownedStringSlice& name)
{
    return name == "all" || name == "none" || findTargetFlag(name) != 0;
}

static String getValidNames()
{
    StringBuilder names;
    names << "all";
    for (const auto& target : kTestTargets)
        names << ", " << target.label;
    return names.produceString();
}

static SlangResult reportUnknownTarget(
    const UnownedStringSlice& token,
    const UnownedStringSlice& name,
    String& outError)
{
    StringBuilder error;
    error << "unknown target '" << name << "'";
    if (token != name)
        error << " in '" << token << "'";
    error << ". Valid names are: " << getValidNames();
    outError = error.produceString();
    return SLANG_E_INVALID_ARG;
}

SlangResult parseTestTargets(
    const UnownedStringSlice& value,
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
            result |= TestTargetFlag::AllOf;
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

                const TestTargetFlags flag = findTargetFlag(name);
                if (flag == 0)
                    return reportUnknownTarget(token, name, outError);
                removed |= flag;
            }

            result |= TestTargetFlag::AllOf & ~removed;
        }
        else
        {
            const TestTargetFlags flag = findTargetFlag(token);
            if (flag == 0)
                return reportUnknownTarget(token, token, outError);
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

RenderApiType getRenderApiFromArgs(const List<String>& args)
{
    for (const auto& arg : args)
    {
        if (arg.getLength() > 1 && arg[0] == '-')
        {
            UnownedStringSlice name(arg.getUnownedSlice().begin() + 1, arg.getUnownedSlice().end());
            RenderApiType apiType = RenderApiUtil::findApiTypeByName(name);
            if (apiType != RenderApiType::Unknown)
                return apiType;
        }
    }
    return RenderApiType::Unknown;
}

// Returns the first target that runs on the render API of the arguments, for example `vk` for `-vk`
// and `metal` for `-mtl`. It returns null if the arguments have no render API. The function only
// tells the author which option replaces the argument; the target a test runs on is recorded on
// the test itself, not derived from its arguments.
static const TestTarget* findTestTargetOfArgs(const List<String>& args)
{
    const RenderApiType api = getRenderApiFromArgs(args);
    for (Index i = 0; i < getTestTargetCount(); ++i)
    {
        if (getTestTargetAt(i).api == api)
            return &getTestTargetAt(i);
    }
    return nullptr;
}

bool hasImplicitDeviceLanguageArg(const List<String>& args)
{
    for (const auto& arg : args)
    {
        if (arg.getLength() < 2 || arg[0] != '-')
            continue;

        const UnownedStringSlice name(
            arg.getUnownedSlice().begin() + 1,
            arg.getUnownedSlice().end());
        if (name == "slang")
            continue;
        if (name == "glsl" ||
            RenderApiUtil::findImplicitLanguageRenderApiType(name) != RenderApiType::Unknown)
            return true;
    }
    return false;
}

String getTargetsOptionForArgs(const List<String>& args)
{
    // The path of the compiler is part of the target: `vk` and `glsl` differ in this path, and so
    // do `cpu` and `llvm`.
    static const struct
    {
        const char* argument;
        const char* target;
    } kPathArguments[] = {
        {"-emit-spirv-directly", "vk"},
        {"-emit-spirv-via-glsl", "glsl"},
        {"-emit-cpu-via-cpp", "cpu"},
        {"-emit-cpu-via-llvm", "llvm"},
    };
    for (const auto& path : kPathArguments)
    {
        if (args.contains(path.argument))
            return String("targets=") + path.target;
    }

    if (const TestTarget* target = findTestTargetOfArgs(args))
    {
        StringBuilder option;
        option << "targets=" << target->label;
        return option.produceString();
    }

    return hasImplicitDeviceLanguageArg(args) ? String("targets=<name>") : String();
}

bool isMultiTargetLine(
    const UnownedStringSlice& command,
    const List<String>& args,
    TestTargetFlags target)
{
    return isTargetsOptionSupportedByCommand(command) && target == 0 &&
           getTargetsOptionForArgs(args).getLength() == 0;
}

TestLineTargetsCheck checkTestLineTargets(
    const UnownedStringSlice& command,
    const Dictionary<String, String>& commandOptions,
    const List<String>& args,
    bool isEnabled,
    TestTargetFlags target,
    String& outError)
{
    outError = String();

    // A test with a target is the test of one target of a line with `targets=`: its arguments
    // include the target's own by construction, so the rule for authored lines does not apply.
    if (target != 0)
        return TestLineTargetsCheck::Ok;

    if (!isTargetsOptionSupportedByCommand(command))
        return TestLineTargetsCheck::Ok;

    const String option = getTargetsOptionForArgs(args);
    if (option.getLength() == 0)
        return TestLineTargetsCheck::Ok;

    // A line of the old format chooses its target with an argument. `targets=` would choose it a
    // second time, and that error comes first, so it fires even when `DISABLE_TEST` disables the
    // line.
    String targetsValue;
    if (commandOptions.tryGetValue("targets", targetsValue))
    {
        outError = "the test line has the option 'targets=' and an argument that chooses the "
                   "target. Remove the argument. The value of 'targets=' is " +
                   targetsValue;
        return TestLineTargetsCheck::ErrorBoth;
    }

    if (isEnabled)
    {
        outError = "the test line chooses the target with an argument — a render API, a language "
                   "that implies one, or the path of the compiler to the code of the target. "
                   "Remove the argument and add the option '" +
                   option + "'.";
        return TestLineTargetsCheck::ErrorOldFormatArgument;
    }

    return TestLineTargetsCheck::Ok;
}

} // namespace Slang
