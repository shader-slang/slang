// Synchronous Node-API binding. Only the VM thread touches native handles. A worker
// can own its own VM when the application needs to keep the UI event loop free.
#ifdef _WIN32
#include <windows.h>

// Delay-load declarations use the Windows SDK types above.
#include <delayimp.h>
#endif

#include "core/slang-exception.h"
#include "core/slang-file-system.h"
#include "core/slang-math.h"
#include "core/slang-shared-library.h"
#include "hgvm-stats.h"
#include "slang-hgvm/slang-hgvm-compiler.h"
#include "slang-hgvm/slang-hgvm-texture-blitter.h"
#include "slang-hgvm/slang-hgvm.h"
#include "slang-standard-module-config.h"
#include "slangvm-node-reflection.h"
#if defined(SLANG_NODE_SHARED_TEXTURES)
#include "slangvm-node-textures.h"
#endif

#include <algorithm>
#include <atomic>
#include <cmath>
#include <limits>
#include <memory>
#include <node_api.h>
#include <unordered_map>

#ifdef _WIN32
// Resolve Node-API in the embedding executable, even when it has a different name.
static FARPROC WINAPI loadNode(unsigned event, PDelayLoadInfo info)
{
    if (event == dliNotePreLoadLibrary && !_stricmp(info->szDll, "node.exe"))
        return reinterpret_cast<FARPROC>(GetModuleHandleW(nullptr));
    return nullptr;
}
extern "C" const PfnDliHook __pfnDliNotifyHook2 = loadNode;
#endif

namespace
{
using namespace Slang;
using namespace Slang::HGVM;

// Tag each wrapped object before unwrapping. Other addons may use napi_wrap too.
constexpr napi_type_tag kFrame = {0x2dc99b60bd3a48ba, 0xb136602576896a11};
constexpr napi_type_tag kWindow = {0x148eeccd4873f375, 0xaa749e76b861d265};
constexpr napi_type_tag kScope = {0x939071a4595c47b1, 0x95a0127667eddbad};
constexpr napi_type_tag kModule = {0x241cc59896ae4504, 0x8b24b18f641cb159};
constexpr napi_type_tag kVM = {0x96616cc62e381d91, 0xa4a5e1485805c05f};
constexpr napi_type_tag kValue = {0x3d39969dccb8fa96, 0xb21a7885d11edbf8};
constexpr napi_type_tag kRef = {0x046fe21bb517bbb9, 0x83a937efe74d13b5};

void check(napi_status status)
{
    if (status != napi_ok)
        throw Exception("Unexpected Node-API failure");
}

void require(bool condition, const char* message)
{
    if (!condition)
        throw Exception(message);
}

void check(SlangResult result, const String& error)
{
    if (SLANG_FAILED(result))
        throw Exception(error.getLength() ? error.getBuffer() : "HGVM operation failed");
}

void release(napi_env, void* data, void*)
{
    static_cast<RefObject*>(data)->releaseReference();
}

void wrap(napi_env env, napi_value object, const napi_type_tag& tag, RefObject* state)
{
    check(napi_type_tag_object(env, object, &tag));
    check(napi_wrap(env, object, state, release, nullptr, nullptr));
    state->addReference();
}

template<typename T>
T* unwrap(napi_env env, napi_value object, const napi_type_tag& tag)
{
    napi_valuetype kind;
    check(napi_typeof(env, object, &kind));
    bool matches = false;
    if (kind == napi_object)
        check(napi_check_object_type_tag(env, object, &tag, &matches));
    if (!matches)
        return nullptr;
    void* data = nullptr;
    check(napi_unwrap(env, object, &data));
    return static_cast<T*>(static_cast<RefObject*>(data));
}

struct Call
{
    napi_env env;
    napi_value self;
    void* data;
    List<napi_value> args;

    Call(napi_env e, napi_callback_info info)
        : env(e)
    {
        size_t count = 0;
        check(napi_get_cb_info(env, info, &count, nullptr, &self, &data));
        args.setCount(Index(count));
        if (count)
            check(napi_get_cb_info(env, info, &count, args.getBuffer(), nullptr, nullptr));
    }

    napi_value single()
    {
        require(args.getCount() == 1, "Expected one argument");
        return args[0];
    }

    template<typename T>
    T* receiver(const napi_type_tag& tag)
    {
        auto result = unwrap<T>(env, self, tag);
        require(result != nullptr, "Invalid HGVM receiver");
        return result;
    }
};

/// No C++ exception can cross a Node-API callback boundary. Keep a pending JS
/// exception intact if a Node-API operation already raised one.
template<napi_value (*action)(Call&)>
napi_value callback(napi_env env, napi_callback_info info)
{
    try
    {
        Call call(env, info);
        return action(call);
    }
    catch (const Exception& ex)
    {
        bool pending = false;
        napi_is_exception_pending(env, &pending);
        if (!pending)
            napi_throw_error(env, nullptr, ex.Message.getBuffer());
    }
    catch (...)
    {
        napi_throw_error(env, nullptr, "Unexpected native error in HGVM");
    }
    return nullptr;
}

napi_value object(napi_env env)
{
    napi_value result;
    check(napi_create_object(env, &result));
    return result;
}

napi_value undefined(napi_env env)
{
    napi_value result;
    check(napi_get_undefined(env, &result));
    return result;
}

void define(napi_env env, napi_value target, const char* name, napi_value value)
{
    napi_property_descriptor prop = {};
    prop.utf8name = name;
    prop.value = value;
    prop.attributes = napi_enumerable;
    check(napi_define_properties(env, target, 1, &prop));
}

#include "slangvm-node-window.inl"

/// The VM wrapper retains onPrint. A weak native link avoids a cycle when a print
/// callback closes over that same VM or one of its functions.
struct PrintSink : IHGVMOutputSink
{
    napi_env env;
    napi_ref callback;
    PrintSink(napi_env env, napi_value fn)
        : env(env)
    {
        check(napi_create_reference(env, fn, 0, &callback));
    }
    ~PrintSink() { napi_delete_reference(env, callback); }

    void writeLine(std::string_view text) override
    {
        HandleScope scope(env);
        napi_value fn, receiver, line;
        check(napi_get_reference_value(env, callback, &fn));
        if (!fn)
            return;
        check(napi_get_undefined(env, &receiver));
        check(napi_create_string_utf8(env, text.data(), text.size(), &line));
        check(napi_call_function(env, receiver, fn, 1, &line, nullptr));
    }
};

// A live viewer needs pipeline timings but no allocation-site tables.
struct PipelineStats : SlangITool::HGVMStatsSink
{
    void onEvent(const TrackingEvent& event) noexcept override
    {
        switch (event.kind)
        {
        case TrackingEventKind::Dispatch:
        case TrackingEventKind::Draw:
        case TrackingEventKind::Blit:
        case TrackingEventKind::CommandBufferSubmit:
        case TrackingEventKind::PipelineExecutionComplete:
            HGVMStatsSink::onEvent(event);
            break;
        default:
            break;
        }
    }
};

struct Session : RefObject
{
    DebugMessageLog debug;
    ComPtr<slang::IGlobalSession> global;
    RefPtr<HGBCCompiler> compiler;
    // The compiler owns its sessions until close. Give observers VM-local IDs,
    // never the addresses of native objects.
    Dictionary<slang::ISession*, uint32_t> compilerSessionIds;
    ComPtr<rhi::IDevice> device;
    RefPtr<WindowHost> host;
    RefPtr<PrintSink> sink;
    RefPtr<PipelineStats> stats;
    RefPtr<Interpreter> vm;
    bool busy = false;

    // Zero is reserved for the original, unscoped API. Each lifetime gets a
    // fresh identity even when reusing the same prepared Program.
    uint64_t lastScope = 0;
    uint64_t scope = 0;
    bool lockRequired = false;
    bool locked = false;

    void checkScope(uint64_t id, bool field = false) const
    {
        require(id == scope, "Expired or inactive HGVM scope");
        if (field && id && (lockRequired || host->inEvents))
            require(locked, "Field access requires a memory lock");
    }

    Session(napi_env env, napi_value onPrint, bool track, const String& workingDirectory)
    {
        require(
            SLANG_SUCCEEDED(slang_createGlobalSession(SLANG_API_VERSION, global.writeRef())),
            "Failed to create a Slang session");
        compiler = new HGBCCompiler(global);
        rhi::DeviceDesc desc = {};
        desc.deviceType = rhi::DeviceType::Vulkan;
        desc.debugCallback = &debug;
        desc.slang.slangGlobalSession = global;
        slang::CompilerOptionEntry option = {};
        option.name = slang::CompilerOptionName::ExperimentalFeature;
        option.value.intValue0 = 1;
        option.value.kind = slang::CompilerOptionValueKind::Int;
        desc.slang.compilerOptionEntries = &option;
        desc.slang.compilerOptionEntryCount = 1;
        require(
            SLANG_SUCCEEDED(rhi::getRHI()->createDevice(desc, device.writeRef())),
            "Failed to create a Vulkan device");
        host = new WindowHost(device);
        if (onPrint)
            sink = new PrintSink(env, onPrint);
        Desc config;
        config.device = device;
        if (workingDirectory.getLength())
        {
            config.fileSystem = OSFileSystem::getMutableSingleton();
            config.workingDirectory = workingDirectory.getBuffer();
        }
        config.hostServices = host;
        config.outputSink = sink;
        if (track)
        {
            stats = new PipelineStats;
            config.enableEventTracking = true;
            config.eventSink = stats;
        }
        config.debugMessages = &debug;
        vm = new Interpreter(config);
    }

    void close()
    {
        require(!busy, "Cannot close an active HGVM VM");
        require(!scope, "Close the active HGVM scope before closing the VM");
        if (!vm)
            return;
        String error;
        check(vm->close(error), error);
        vm = nullptr;
        host = nullptr;
        sink = nullptr;
        device = nullptr;
        compilerSessionIds.clear();
        compiler = nullptr;
        global = nullptr;
    }
};

/// Block reentrant execution and loading before touching the compiler or invocation
/// arguments. Only typed field operations can run in the event hook.
struct Operation
{
    Session* session;
    explicit Operation(Session* session)
        : session(session)
    {
        require(session->vm.Ptr(), "The HGVM VM is closed");
        require(!session->busy, "HGVM does not support reentrant invocation");
        require(!session->locked, "Cannot enter HGVM inside a memory lock");
        session->busy = true;
    }
    ~Operation()
    {
        session->host->detachAll();
        session->busy = false;
    }
};

struct WindowHandle : RefObject
{
    uint64_t scope = 0;
    RefPtr<Session> session;
    RefPtr<WindowHost::Window> window;
};

struct Function
{
    RefPtr<BoundFunction> binding;
    HGBCId result = 0;
};

// A detached JS accessor can outlive every native reference to its field.
// An allocator may reuse an address, so compare opaque IDs, never pointers.
void* newAccessorId()
{
    static std::atomic<uintptr_t> next{1};
    auto id = next.load(std::memory_order_relaxed);
    do
    {
        require(id != 0, "Exhausted Slang accessor IDs");
    } while (!next.compare_exchange_weak(id, id + 1, std::memory_order_relaxed));
    return reinterpret_cast<void*>(id);
}

struct Field
{
    void* accessorId = nullptr;
    RefPtr<BoundField> binding;
    HGBCId type = 0;
};

struct Method
{
    String name;
    List<Function> overloads;
};

struct Type : RefObject
{
    List<Field> fields;
    List<Method> methods;
};

// Result type IDs belong to their originating module. Two independent modules may
// export the same display name. Only HGVM checks canonical identity across them.
struct Module : RefObject
{
    uint64_t scope = 0;
    RefPtr<Session> session;
    RefPtr<Program> program;
    Dictionary<HGBCId, RefPtr<Type>> types;

    Function bind(HGBCId id)
    {
        Function fn;
        String error;
        FunctionSignature signature;
        check(program->getFunctionSignature(id, signature, error), error);
        fn.result = signature.resultType;
        check(session->vm->bindFunction(program, id, fn.binding, error), error);
        return fn;
    }
};

struct Instance : RefObject
{
    RefPtr<Module> module;
    HGBCId type = 0;
    Value value;
    FieldReference reference;
    void* accessorId = nullptr;
};

// Functions may be detached from the module, so each callback owns its bindings.
// No native binding holds a persistent strong JS reference or a process-wide napi_env.
struct Callable : RefObject
{
    RefPtr<Module> module;
    List<Function> overloads;
    Field projection;
    HGBCId ownerType = 0;
    Value receiver;
};

/// Preserve native arguments, including scalar field references, through overload
/// selection. A reference is read once, before any user function executes.
struct Input
{
    napi_valuetype kind = napi_undefined;
    Value value;
    RefPtr<WindowHost::Window> window;
    double number = 0;
    bool boolean = false;
    float lanes[4] = {};
    uint32_t width = 0;
    Input() = default;
    Input(napi_env env, Session* session, napi_value arg)
    {
        check(napi_typeof(env, arg, &kind));
        switch (kind)
        {
        case napi_boolean:
            check(napi_get_value_bool(env, arg, &boolean));
            break;
        case napi_number:
            check(napi_get_value_double(env, arg, &number));
            break;
        case napi_object:
            {
                bool isArray;
                check(napi_is_array(env, arg, &isArray));
                if (isArray)
                {
                    check(napi_get_array_length(env, arg, &width));
                    require(width >= 2 && width <= 4, "Expected a float2, float3 or float4");
                    // Read every lane once, before overload resolution or field mutation.
                    for (uint32_t i = 0; i < width; ++i)
                    {
                        napi_value item;
                        check(napi_get_element(env, arg, i, &item));
                        lanes[i] = float(::number(env, item));
                    }
                    break;
                }
                if (auto handle = unwrap<WindowHandle>(env, arg, kWindow))
                {
                    require(handle->session.Ptr() == session, "The window belongs to another VM");
                    session->checkScope(handle->scope);
                    window = handle->window;
                    break;
                }
                auto instance = unwrap<Instance>(env, arg, kValue);
                if (!instance)
                    instance = unwrap<Instance>(env, arg, kRef);
                require(
                    instance && instance->module->session.Ptr() == session,
                    "Expected a Slang value or reference from this VM");
                session->checkScope(instance->module->scope, instance->value.isVoid());
                if (instance->value.isVoid())
                {
                    String error;
                    check(instance->reference.read(value, error), error);
                }
                else
                    value = instance->value;
                break;
            }
        default:
            throw Exception("Expected a number, boolean, vector, Slang value or field reference");
        }
    }

    template<typename T>
    bool integer(ScalarType type, Argument& result) const
    {
        if (number < double((std::numeric_limits<T>::min)()) ||
            number > double((std::numeric_limits<T>::max)()) || std::trunc(number) != number)
            return false;
        T bits = T(number);
        result = Argument::fromScalar(type, &bits, sizeof(bits));
        return true;
    }

    bool convert(const HostValueType& expected, Argument& result) const
    {
        if (window)
        {
            if (expected.kind != HostValueType::Kind::HostObject ||
                expected.hostObjectKind != HGVMHostObjectKind::Window)
                return false;
            result = Argument::fromHostObject(window);
            return true;
        }
        if (!value.isVoid())
        {
            result = Argument::fromValue(value);
            return true;
        }
        if (width)
        {
            if (expected.vectorWidth != width || expected.arrayLength ||
                expected.scalarType != ScalarType::Float32)
                return false;
            result = Argument::fromFloatVector(makeConstArrayView(lanes, width));
            return true;
        }
        if (expected.kind != HostValueType::Kind::Scalar)
            return false;
        const auto type = expected.scalarType;
        if (kind == napi_boolean && type == ScalarType::Bool)
            result = Argument::scalar(boolean);
        else if (kind == napi_number)
        {
            switch (type)
            {
            case ScalarType::Int32:
                return integer<int32_t>(type, result);
            case ScalarType::UInt32:
                return integer<uint32_t>(type, result);
            case ScalarType::Float16:
                {
                    uint16_t bits = FloatToHalf(float(number));
                    result = Argument::fromScalar(type, &bits, sizeof(bits));
                    break;
                }
            case ScalarType::Float32:
                result = Argument::scalar(float(number));
                break;
            case ScalarType::Float64:
                result = Argument::scalar(number);
                break;
            default:
                return false;
            }
        }
        else
            return false;
        return true;
    }
};

template<typename T>
T readScalar(const Value& value)
{
    T bits;
    String error;
    check(value.getScalarData(value.getType().scalarType, &bits, sizeof(bits), error), error);
    return bits;
}

napi_value scalar(napi_env env, const Value& value)
{
    napi_value result;
    double number = 0;
    switch (value.getType().scalarType)
    {
    case ScalarType::Bool:
        check(napi_get_boolean(env, readScalar<uint8_t>(value) != 0, &result));
        return result;
    case ScalarType::Int32:
        number = readScalar<int32_t>(value);
        break;
    case ScalarType::UInt32:
        number = readScalar<uint32_t>(value);
        break;
    case ScalarType::Float16:
        number = HalfToFloat(readScalar<uint16_t>(value));
        break;
    case ScalarType::Float32:
        number = readScalar<float>(value);
        break;
    case ScalarType::Float64:
        number = readScalar<double>(value);
        break;
    default:
        throw Exception("Unsupported Slang scalar result");
    }
    check(napi_create_double(env, number, &result));
    return result;
}

/// Copy packed numeric fields into JavaScript arrays. Keep arrays of vectors nested
/// so samples[i] has exactly the same shape as a stand-alone float2 field.
template<typename T>
napi_value numericArray(napi_env env, const Value& value)
{
    const auto& type = value.getType();
    List<T> data;
    data.setCount(Index(type.byteSize / sizeof(T)));
    String error;
    check(value.getNumericData(type.scalarType, data.getBuffer(), type.byteSize, error), error);
    const auto count = type.arrayLength ? type.arrayLength : type.vectorWidth;
    const auto columns = type.arrayLength ? type.vectorWidth : 0;
    napi_value result;
    check(napi_create_array_with_length(env, count, &result));
    auto store = [&](napi_value array, uint32_t index, T x)
    {
        napi_value item;
        check(napi_create_double(env, double(x), &item));
        check(napi_set_element(env, array, index, item));
    };
    for (uint32_t i = 0; i < count; ++i)
    {
        HandleScope scope(env);
        if (!columns)
            store(result, i, data[i]);
        else
        {
            napi_value row;
            check(napi_create_array_with_length(env, columns, &row));
            for (uint32_t j = 0; j < columns; ++j)
                store(row, j, data[i * columns + j]);
            check(napi_set_element(env, result, i, row));
        }
    }
    return result;
}

bool isFloatVector(const HostValueType& type)
{
    return type.scalarType == ScalarType::Float32 && type.vectorWidth >= 2 && type.vectorWidth <= 4;
}

napi_value encode(napi_env env, Module* module, HGBCId type, const Value& value);

/// Accessor callbacks can be extracted from a descriptor. Validate the receiver
/// and locate the binding in its own type before using any callback data.
template<bool write, bool explicitReference>
napi_value accessField(Call& call)
{
    auto instance = call.receiver<Instance>(explicitReference ? kRef : kValue);
    auto module = instance->module;
    module->session->checkScope(module->scope, true);
    FieldReference ref;
    HGBCId type = instance->type;
    if constexpr (explicitReference)
    {
        ref = instance->reference;
        require(instance->accessorId == call.data, "Incorrect receiver for Slang reference");
    }
    else
    {
        auto owner = instance->module->types.tryGetValue(instance->type);
        require(owner, "Expected an exported Slang receiver");
        String error;
        for (const auto& field : (*owner)->fields)
        {
            if (field.accessorId != call.data)
                continue;
            check(field.binding->project(instance->value, ref, error), error);
            type = field.type;
            break;
        }
        require(ref.isValid(), "Incorrect receiver for Slang field");
    }
    String error;
    if constexpr (write)
    {
        Input input(call.env, instance->module->session, call.single());
        Argument arg;
        require(input.convert(ref.getField()->getType(), arg), "Invalid Slang field argument");
        // Array element getters can synchronously return control to JS.
        module->session->checkScope(module->scope, true);
        check(ref.write(arg, error), error);
        return undefined(call.env);
    }
    else
    {
        Value result;
        check(ref.read(result, error), error);
        const auto& shape = result.getType();
        if (shape.arrayLength)
        {
            if (isFloatVector(shape) ||
                (!shape.vectorWidth && shape.scalarType == ScalarType::Float32))
                return numericArray<float>(call.env, result);
            if (!shape.vectorWidth && shape.scalarType == ScalarType::Int32)
                return numericArray<int32_t>(call.env, result);
            if (!shape.vectorWidth && shape.scalarType == ScalarType::UInt32)
                return numericArray<uint32_t>(call.env, result);
        }
        return encode(call.env, instance->module, type, result);
    }
}

template<bool explicitReference>
void defineField(napi_env env, napi_value target, const char* name, const Field& field)
{
    napi_property_descriptor prop = {};
    prop.utf8name = name;
    prop.getter = callback<accessField<false, explicitReference>>;
    prop.setter = callback<accessField<true, explicitReference>>;
    prop.attributes = napi_enumerable;
    prop.data = field.accessorId;
    check(napi_define_properties(env, target, 1, &prop));
}

/// Let widgets inspect a projection before choosing a control or constructing an instance.
void describeField(napi_env env, napi_value target, const BoundField* field)
{
    napi_value typeName, writable;
    const auto& type = field->getType();
    const auto name = !type.arrayLength && isFloatVector(type)
                          ? String("float") + String(type.vectorWidth)
                          : type.name;
    check(napi_create_string_utf8(env, name.getBuffer(), NAPI_AUTO_LENGTH, &typeName));
    check(napi_get_boolean(env, field->isWritable(), &writable));
    define(env, target, "typeName", typeName);
    define(env, target, "writable", writable);
}

napi_value project(Call& call)
{
    auto fn = static_cast<Callable*>(call.data);
    auto owner = unwrap<Instance>(call.env, call.single(), kValue);
    require(owner, "Expected a Slang field receiver");
    fn->module->session->checkScope(fn->module->scope, true);
    owner->module->session->checkScope(owner->module->scope, true);
    RefPtr<Instance> ref = new Instance;
    ref->module = fn->module;
    ref->type = fn->projection.type;
    ref->accessorId = fn->projection.accessorId;
    String error;
    check(fn->projection.binding->project(owner->value, ref->reference, error), error);
    auto result = object(call.env);
    wrap(call.env, result, kRef, ref);
    defineField<true>(call.env, result, "value", fn->projection);
    describeField(call.env, result, fn->projection.binding);
    check(napi_object_freeze(call.env, result));
    return result;
}

napi_value invoke(Call& call)
{
    auto fn = static_cast<Callable*>(call.data);
    fn->module->session->checkScope(fn->module->scope);
    Operation operation(fn->module->session);
    List<Input> inputs;
    for (auto arg : call.args)
        inputs.add(Input(call.env, fn->module->session, arg));

    // A JS number can match both float and int. Reject an ambiguous call before
    // executing any candidate, so overload selection never has side effects.
    const Function* selected = nullptr;
    List<Argument> arguments;
    for (const auto& candidate : fn->overloads)
    {
        auto params = candidate.binding->getParameterTypes();
        Index start = fn->receiver.isVoid() ? 0 : 1;
        if (params.getCount() != inputs.getCount() + start)
            continue;
        List<Argument> args;
        if (start)
            args.add(Argument::fromValue(fn->receiver));
        for (Index i = 0; i < inputs.getCount(); ++i)
        {
            const auto& input = inputs[i];
            Argument arg;
            if (!input.convert(params[i + start], arg) ||
                (!input.value.isVoid() && !candidate.binding->acceptsValue(i + start, input.value)))
                break;
            args.add(arg);
        }
        if (args.getCount() != params.getCount())
            continue;
        require(!selected, "Ambiguous Slang overload for these arguments");
        selected = &candidate;
        arguments = std::move(args);
    }
    require(selected, "No Slang overload matches the argument count and types");
    String error;
    Value result;
    for (Index i = 0; i < inputs.getCount(); ++i)
        if (inputs[i].window)
            fn->module->session->host->attach(call.env, inputs[i].window, call.args[i]);
    check((*selected->binding)(arguments.getArrayView(), result, error), error);
    return encode(call.env, fn->module, selected->result, result);
}

napi_value hasInstance(Call& call)
{
    auto ctor = static_cast<Callable*>(call.data);
    ctor->module->session->checkScope(ctor->module->scope);
    auto value = unwrap<Instance>(call.env, call.single(), kValue);
    napi_value result;
    check(napi_get_boolean(
        call.env,
        value && value->module == ctor->module && value->type == ctor->ownerType,
        &result));
    return result;
}

napi_value makeCallable(
    napi_env env,
    const char* name,
    Callable* fn,
    napi_callback entry = callback<invoke>)
{
    napi_value result;
    check(napi_create_function(env, name, NAPI_AUTO_LENGTH, entry, fn, &result));
    check(napi_add_finalizer(env, result, fn, release, nullptr, nullptr));
    fn->addReference();
    return result;
}

napi_value encode(napi_env env, Module* module, HGBCId type, const Value& value)
{
    if (value.isVoid())
        return undefined(env);
    if (value.getType().kind == HostValueType::Kind::Scalar)
        return scalar(env, value);
    if (!value.getType().arrayLength && isFloatVector(value.getType()))
        return numericArray<float>(env, value);
    RefPtr<Instance> instance = new Instance;
    instance->module = module;
    instance->type = type;
    instance->value = value;
    auto result = object(env);
    wrap(env, result, kValue, instance);
    if (auto found = module->types.tryGetValue(type))
    {
        for (const auto& field : (*found)->fields)
            defineField<false>(env, result, field.binding->getName().getBuffer(), field);
        for (const auto& method : (*found)->methods)
        {
            RefPtr<Callable> fn = new Callable;
            fn->module = module;
            fn->receiver = value;
            fn->overloads = method.overloads;
            auto name = method.name.getBuffer();
            define(env, result, name, makeCallable(env, name, fn));
        }
    }
    check(napi_object_freeze(env, result));
    return result;
}

#include "slangvm-node-types.inl"

/// Bind the actual constructor and member export IDs. A type with no exported
/// constructor still exposes projections for objects returned from other functions.
void exportType(
    napi_env env,
    napi_value target,
    Module* module,
    const char* name,
    HGBCId id,
    napi_value key,
    napi_value types)
{
    const auto& api = module->program->getIndex();
    RefPtr<Type> type = new Type;
    module->types.add(id, type);
    RefPtr<Callable> ctor = new Callable;
    ctor->module = module;
    ctor->ownerType = id;
    auto constructors = api.constructorExports.find(id);
    if (constructors != api.constructorExports.end())
        for (auto function : constructors->second)
            ctor->overloads.add(module->bind(function));
    auto factory = makeCallable(env, name, ctor);
    define(env, target, name, factory);
    napi_value info;
    check(napi_get_named_property(env, types, name, &info));
    TypeInfo::attach(env, factory, key, info);

    // Returned instances are also constructed by Slang functions and field reads.
    // Branding must not require calling a Slang constructor again.
    napi_value global, symbol;
    napi_property_descriptor brand = {};
    check(napi_get_global(env, &global));
    check(napi_get_named_property(env, global, "Symbol", &symbol));
    check(napi_get_named_property(env, symbol, "hasInstance", &brand.name));
    brand.value = makeCallable(env, "hasInstance", ctor, callback<hasInstance>);
    check(napi_define_properties(env, factory, 1, &brand));
    const auto* desc = module->program->findClassType(id);
    if (!desc)
        desc = module->program->findStructType(id);
    if (desc)
    {
        for (const auto& field : desc->fields)
        {
            if (!field.isPublic)
                continue;
            RefPtr<Callable> projection = new Callable;
            projection->module = module;
            projection->projection.accessorId = newAccessorId();
            projection->projection.type = field.typeId;
            auto member = field.name.c_str();
            String error;
            check(
                module->session->vm
                    ->bindField(module->program, id, member, projection->projection.binding, error),
                error);
            type->fields.add(projection->projection);
            auto selector = makeCallable(env, member, projection, callback<project>);
            describeField(env, selector, projection->projection.binding);
            define(env, factory, member, selector);
        }
    }
    auto methods = api.methodExports.find(id);
    if (methods != api.methodExports.end())
    {
        for (const auto& [member, functions] : methods->second)
        {
            Method method;
            method.name = member.c_str();
            for (auto function : functions)
                method.overloads.add(module->bind(function));
            type->methods.add(std::move(method));
        }
    }
    auto statics = api.staticMethodExports.find(id);
    if (statics != api.staticMethodExports.end())
    {
        for (const auto& [member, functions] : statics->second)
        {
            RefPtr<Callable> fn = new Callable;
            fn->module = module;
            for (auto function : functions)
                fn->overloads.add(module->bind(function));
            define(env, factory, member.c_str(), makeCallable(env, member.c_str(), fn));
        }
    }
}

String readPath(napi_env env, napi_value path)
{
    size_t length;
    check(napi_get_value_string_utf8(env, path, nullptr, 0, &length));
    List<char> file;
    file.setCount(Index(length + 1));
    check(napi_get_value_string_utf8(env, path, file.getBuffer(), length + 1, &length));
    require(length && std::strlen(file.getBuffer()) == length, "Invalid Slang module path");
    return String(file.getBuffer());
}

String standardModulePath()
{
    // Resolve imports such as slang.runtime through the same versioned module tree
    // shipped with the loaded compiler. Explicit user search paths retain priority.
    const auto library =
        SharedLibraryUtils::getSharedLibraryFileName((void*)slang_createGlobalSession);
    auto directory = Path::getParentDirectory(library);
    if (directory.getLength())
    {
        auto root = Path::combine(directory, SLANG_STANDARD_MODULE_DIR_NAME);
        if (File::exists(root))
            return root;
    }
    return {};
}

void requireFunction(napi_env env, napi_value value)
{
    napi_valuetype kind;
    check(napi_typeof(env, value, &kind));
    require(kind == napi_function, "Expected a synchronous callback");
}

// Snapshot names and paths for JavaScript. Native observers can also inspect
// the original declarations while the caller holds the VM's operation guard.
void observeModule(
    napi_env env,
    Session* session,
    napi_value observer,
    const HGBCCompiler::Reflection& reflection,
    napi_value types,
    napi_value entry)
{
    auto module = reflection.module.get();
    auto compilerSession = module->getSession();
    auto id = session->compilerSessionIds.tryGetValue(compilerSession);
    if (!id)
    {
        session->compilerSessionIds.add(
            compilerSession,
            uint32_t(session->compilerSessionIds.getCount() + 1));
        id = session->compilerSessionIds.tryGetValue(compilerSession);
    }

    auto info = object(env);
    napi_value number;
    check(napi_create_uint32(env, *id, &number));
    define(env, info, "sessionId", number);
    define(env, info, "types", types);
    define(env, info, "entry", entry);
    auto strings = [&](const char* name, SlangInt count, auto get)
    {
        napi_value items;
        check(napi_create_array(env, &items));
        uint32_t index = 0;
        for (SlangInt i = 0; i < count; ++i)
        {
            if (auto text = get(i))
            {
                napi_value item;
                check(napi_create_string_utf8(env, text, NAPI_AUTO_LENGTH, &item));
                check(napi_set_element(env, items, index++, item));
            }
        }
        check(napi_object_freeze(env, items));
        define(env, info, name, items);
    };
    strings(
        "dependencies",
        module->getDependencyFileCount(),
        [&](SlangInt i) { return module->getDependencyFilePath(SlangInt32(i)); });
    strings(
        "loadedModules",
        compilerSession->getLoadedModuleCount(),
        [&](SlangInt i) { return compilerSession->getLoadedModule(i)->getName(); });

    auto owner = std::make_unique<Node::ModuleReflection>();
    check(napi_type_tag_object(env, info, &Node::kModuleReflectionV1));
    check(napi_wrap(
        env,
        info,
        owner.get(),
        [](napi_env, void* data, void*) { delete static_cast<Node::ModuleReflection*>(data); },
        nullptr,
        nullptr));
    auto view = owner.release();
    check(napi_object_freeze(env, info));
    *view = {module, reflection.entryPoint.get()};
    SLANG_DEFER(*view = {});
    napi_value result;
    check(napi_call_function(env, undefined(env), observer, 1, &info, &result));
    bool async = false;
    check(napi_is_promise(env, result, &async));
    require(!async, "The module reflection callback must be synchronous");
}

napi_value exportModule(napi_env env, Module* module, napi_value types, napi_value entry)
{
    auto result = object(env);
    wrap(env, result, kModule, module);
    TypeInfo::attach(env, result, TypeInfo::symbol(env, "slangvm.types"), types);
    TypeInfo::attach(env, result, TypeInfo::symbol(env, "slangvm.entry"), entry);
    auto key = TypeInfo::symbol(env, "slangvm.type");
    const auto& api = module->program->getIndex();
    for (const auto& [name, id] : api.typeExports)
        exportType(env, result, module, name.c_str(), id, key, types);
    for (const auto& [name, id] : api.exports)
    {
        if (!module->program->findFunctionExport(name))
            continue;
        RefPtr<Callable> fn = new Callable;
        fn->module = module;
        fn->overloads.add(module->bind(id));
        define(env, result, name.c_str(), makeCallable(env, name.c_str(), fn));
    }
    check(napi_object_freeze(env, result));
    return result;
}

struct Scope : RefObject
{
    RefPtr<Session> session;
    uint64_t id = 0;

    static Session* active(Call& call)
    {
        auto self = call.receiver<Scope>(kScope);
        self->session->checkScope(self->id);
        return self->session;
    }
};

// Rebind the prepared native program, never the original JS object. Captured
// constructors, methods, projections and returned values inherit this scope.
napi_value bindModule(Call& call)
{
    auto session = Scope::active(call);
    Operation operation(session);
    auto original = unwrap<Module>(call.env, call.single(), kModule);
    require(
        original && original->session.Ptr() == session && !original->scope,
        "Expected an unscoped module loaded by this VM");
    RefPtr<Module> module = new Module;
    module->program = original->program;
    module->session = session;
    module->scope = session->scope;
    auto metadata = [&](const char* key)
    {
        napi_value value;
        auto symbol = TypeInfo::symbol(call.env, key);
        check(napi_get_property(call.env, call.single(), symbol, &value));
        return value;
    };
    return exportModule(call.env, module, metadata("slangvm.types"), metadata("slangvm.entry"));
}

napi_value requireLock(Call& call)
{
    auto session = Scope::active(call);
    require(!session->busy && !session->locked, "Cannot change an active memory scope");
    session->lockRequired = true;
    return undefined(call.env);
}

napi_value obtainMemoryLock(Call& call)
{
    auto session = Scope::active(call);
    require(!session->locked, "Already inside a memory lock");
    require(
        !session->busy || session->host->inEvents,
        "A memory lock requires an idle VM or a window event callback");
    auto fn = call.single();
    requireFunction(call.env, fn);
    napi_value result;
    {
        session->locked = true;
        SLANG_DEFER(session->locked = false);
        check(napi_call_function(call.env, undefined(call.env), fn, 0, nullptr, &result));
    }
    // Inspect user-defined thenables only after leaving the critical section.
    napi_valuetype kind;
    check(napi_typeof(call.env, result, &kind));
    if (kind == napi_object || kind == napi_function)
    {
        bool promise;
        check(napi_is_promise(call.env, result, &promise));
        require(!promise, "Memory lock callbacks must be synchronous");
        napi_value then;
        check(napi_get_named_property(call.env, result, "then", &then));
        check(napi_typeof(call.env, then, &kind));
        require(kind != napi_function, "Memory lock callbacks must be synchronous");
    }
    return result;
}

napi_value closeScope(Call& call)
{
    auto session = Scope::active(call);
    require(!session->busy && !session->locked, "Cannot close an active memory scope");
    session->scope = 0;
    session->lockRequired = false;
    return undefined(call.env);
}

napi_value createScope(Call& call)
{
    auto session = call.receiver<Session>(kVM);
    Operation operation(session);
    require(!session->scope, "An HGVM scope is already active");
    RefPtr<Scope> scope = new Scope;
    scope->session = session;
    auto result = object(call.env);
    wrap(call.env, result, kScope, scope);
    napi_property_descriptor methods[] = {
        {"bind", nullptr, callback<bindModule>, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"requireLock",
         nullptr,
         callback<requireLock>,
         nullptr,
         nullptr,
         nullptr,
         napi_default,
         nullptr},
        {"obtainMemoryLock",
         nullptr,
         callback<obtainMemoryLock>,
         nullptr,
         nullptr,
         nullptr,
         napi_default,
         nullptr},
        {"close", nullptr, callback<closeScope>, nullptr, nullptr, nullptr, napi_default, nullptr},
    };
    check(napi_define_properties(call.env, result, SLANG_COUNT_OF(methods), methods));
    check(napi_object_freeze(call.env, result));
    scope->id = session->scope = ++session->lastScope;
    return result;
}

napi_value load(Call& call)
{
    auto session = call.receiver<Session>(kVM);
    Operation operation(session);
    require(
        call.args.getCount() >= 1 && call.args.getCount() <= 4,
        "Expected a Slang path, optional search paths, entry point and reflection callback");
    napi_value observer = call.args.getCount() == 4 ? call.args[3] : nullptr;
    if (observer)
        requireFunction(call.env, observer);
    auto file = readPath(call.env, call.args[0]);
    List<String> paths;
    List<const char*> searchPaths;
    // A program may contain generic [host] helpers that cannot themselves
    // be exported without specialization. Compile the requested root alone.
    String entry;
    if (call.args.getCount() >= 3)
    {
        napi_valuetype kind;
        check(napi_typeof(call.env, call.args[2], &kind));
        if (kind != napi_undefined)
            entry = readPath(call.env, call.args[2]);
    }
    if (call.args.getCount() >= 2)
    {
        auto count = arrayLength(call.env, call.args[1]);
        for (uint32_t i = 0; i < count; ++i)
        {
            napi_value path;
            check(napi_get_element(call.env, call.args[1], i, &path));
            paths.add(readPath(call.env, path));
        }
    }

    auto standard = standardModulePath();
    if (standard.getLength())
        paths.add(standard);
    for (const auto& path : paths)
        searchPaths.add(path.getBuffer());

    RefPtr<Module> module = new Module;
    module->session = session;
    ComPtr<slang::IBlob> code;
    HGBCCompiler::Reflection reflection;
    String error;
    check(
        session->compiler->compile(
            file.getBuffer(),
            entry.getLength() ? entry.getBuffer() : nullptr,
            searchPaths.getBuffer(),
            searchPaths.getCount(),
            SLANG_DEBUG_INFO_LEVEL_MINIMAL,
            SLANG_DIAGNOSTIC_COLOR_NEVER,
            code,
            error,
            false,
            false,
            &reflection),
        error);
    check(
        Program::load(
            code->getBufferPointer(),
            code->getBufferSize(),
            file.getBuffer(),
            module->program,
            error),
        error);
    uint64_t stage = 0;
    check(session->vm->prepareProgram(module->program, stage, error), error);

    auto types = TypeInfo::snapshot(call.env, module->program, reflection.module);
    auto selected = TypeInfo::entrySnapshot(call.env, reflection);
    auto result = exportModule(call.env, module, types, selected);
    if (observer)
        observeModule(call.env, session, observer, reflection, types, selected);
    return result;
}

// Snapshotting the sink never enters the interpreter. This is safe even in onPresent.
napi_value takeStats(Call& call)
{
    auto session = call.receiver<Session>(kVM);
    require(session->vm && session->stats, "Create a live VM with tracking enabled");
    auto data = session->stats->takeSnapshot();
    auto env = call.env;
    auto result = object(env);
    auto number = [&](napi_value target, const char* name, double value)
    {
        napi_value item;
        check(napi_create_double(env, value, &item));
        define(env, target, name, item);
    };
    auto text = [&](napi_value target, const char* name, const char* value)
    {
        napi_value item;
        check(napi_create_string_utf8(env, value, NAPI_AUTO_LENGTH, &item));
        define(env, target, name, item);
    };
    number(result, "dispatches", double(data.get(TrackingEventKind::Dispatch).count));
    number(result, "draws", double(data.get(TrackingEventKind::Draw).count));
    number(result, "blits", double(data.get(TrackingEventKind::Blit).count));
    number(result, "submits", double(data.get(TrackingEventKind::CommandBufferSubmit).count));
    napi_value pipelines;
    check(napi_create_array(env, &pipelines));
    SlangITool::HGVMStatsValues total;
    uint32_t i = 0;
    for (const auto& entry : data.pipelines)
    {
        const auto& key = entry.first;
        const auto& value = entry.second;
        total.merge(value);
        if (!value.timedCount)
            continue;
        const char* kind = getTrackedPipelineKindName(key.pipelineKind);
        auto map = data.debugMaps.tryGetValue(key.programId);
        auto name = map ? (*map)->findPipelineName(key.wordOffset) : nullptr;
        auto row = object(env);
        text(row, "kind", kind);
        text(row, "name", name && name->getLength() ? name->getBuffer() : kind);
        number(row, "timed", double(value.timedCount));
        number(row, "ms", double(value.durationNanoseconds) / 1e6);
        check(napi_set_element(env, pipelines, i++, row));
    }
    number(result, "executions", double(total.count));
    number(result, "timed", double(total.timedCount));
    number(result, "gpuMs", double(total.durationNanoseconds) / 1e6);
    define(env, result, "pipelines", pipelines);
    return result;
}

napi_value closeVM(Call& call)
{
    call.receiver<Session>(kVM)->close();
    return undefined(call.env);
}

napi_value createOffscreenWindow(Call& call)
{
    auto session = call.receiver<Session>(kVM);
    Operation operation(session);
    require(
        call.args.getCount() == 3 || call.args.getCount() == 4,
        "Expected width, height, options or width, height, onEvents, onPresent");
    auto width = unsignedInteger(number(call.env, call.args[0]));
    auto height = unsignedInteger(number(call.env, call.args[1]));
    require(
        width && height && width <= WindowHost::kMaxSide && height <= WindowHost::kMaxSide,
        "Window dimensions must be between 1 and 4096 pixels");
    napi_value events, present, waitForRelease = nullptr;
    bool shared = false;
    if (call.args.getCount() == 4)
    {
        events = call.args[2];
        present = call.args[3];
    }
    else
    {
        auto options = call.args[2];
        check(napi_get_named_property(call.env, options, "onEvents", &events));
        check(napi_get_named_property(call.env, options, "onPresent", &present));
        bool has;
        check(napi_has_named_property(call.env, options, "shared", &has));
        if (has)
        {
            napi_value value;
            check(napi_get_named_property(call.env, options, "shared", &value));
            require(
                napi_get_value_bool(call.env, value, &shared) == napi_ok,
                "Expected a boolean for shared");
        }
        check(napi_has_named_property(call.env, options, "waitForRelease", &has));
        if (has)
        {
            check(napi_get_named_property(call.env, options, "waitForRelease", &waitForRelease));
            requireFunction(call.env, waitForRelease);
        }
    }
    requireFunction(call.env, events);
    requireFunction(call.env, present);
    RefPtr<WindowHandle> handle = new WindowHandle;
    handle->session = session;
    handle->scope = session->scope;
    handle->window = new WindowHost::Window(session->host, width, height);
    auto result = object(call.env);
    wrap(call.env, result, kWindow, handle);
    handle->window->shared = shared;
    define(call.env, result, "onEvents", events);
    define(call.env, result, "onPresent", present);
    if (waitForRelease)
        define(call.env, result, "waitForRelease", waitForRelease);
    check(napi_object_freeze(call.env, result));
    return result;
}

napi_value createVM(Call& call)
{
    napi_value onPrint = nullptr;
    if (call.args.getCount())
    {
        require(call.args.getCount() <= 2, "Expected a print callback and optional VM options");
        onPrint = call.args[0];
        requireFunction(call.env, onPrint);
    }
    bool track = false;
    String workingDirectory;
    if (call.args.getCount() == 2)
    {
        auto options = call.args[1];
        bool present;
        napi_value value;
        check(napi_has_named_property(call.env, options, "track", &present));
        if (present)
        {
            check(napi_get_named_property(call.env, options, "track", &value));
            check(napi_get_value_bool(call.env, value, &track));
        }
        check(napi_has_named_property(call.env, options, "workingDirectory", &present));
        if (present)
        {
            check(napi_get_named_property(call.env, options, "workingDirectory", &value));
            workingDirectory = readPath(call.env, value);
        }
    }
    RefPtr<Session> session = new Session(call.env, onPrint, track, workingDirectory);
    auto result = object(call.env);
    wrap(call.env, result, kVM, session);
    if (onPrint)
        define(call.env, result, "onPrint", onPrint);
    napi_property_descriptor methods[] = {
        {"createWindow",
         nullptr,
         callback<createOffscreenWindow>,
         nullptr,
         nullptr,
         nullptr,
         napi_default,
         nullptr},
        {"createScope",
         nullptr,
         callback<createScope>,
         nullptr,
         nullptr,
         nullptr,
         napi_default,
         nullptr},
        {"load", nullptr, callback<load>, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"takeStats",
         nullptr,
         callback<takeStats>,
         nullptr,
         nullptr,
         nullptr,
         napi_default,
         nullptr},
        {"close", nullptr, callback<closeVM>, nullptr, nullptr, nullptr, napi_default, nullptr},
    };
    check(napi_define_properties(call.env, result, SLANG_COUNT_OF(methods), methods));
    return result;
}
} // namespace

NAPI_MODULE_INIT()
{
    napi_value open;
    if (napi_create_function(
            env,
            "createVM",
            NAPI_AUTO_LENGTH,
            callback<createVM>,
            nullptr,
            &open) != napi_ok ||
        napi_set_named_property(env, exports, "createVM", open) != napi_ok)
        return nullptr;
    // Let additional compiler sessions (for example, user-attribute reflection)
    // resolve exactly the same versioned standard modules as vm.load.
    auto path = standardModulePath();
    napi_value standard;
    if (napi_create_string_utf8(env, path.getBuffer(), path.getLength(), &standard) != napi_ok ||
        napi_set_named_property(env, exports, "standardModulePath", standard) != napi_ok)
        return nullptr;
#if defined(SLANG_NODE_SHARED_TEXTURES)
    constexpr bool shared = true;
#else
    constexpr bool shared = false;
#endif
    napi_value version, supported;
    if (napi_create_uint32(env, 1, &version) != napi_ok ||
        napi_set_named_property(env, exports, "memoryScopeVersion", version) != napi_ok ||
        napi_set_named_property(env, exports, "moduleReflectionVersion", version) != napi_ok ||
        napi_set_named_property(env, exports, "typeReflectionVersion", version) != napi_ok ||
        napi_set_named_property(env, exports, "entryReflectionVersion", version) != napi_ok ||
        napi_set_named_property(env, exports, "windowFrameVersion", version) != napi_ok ||
        napi_get_boolean(env, shared, &supported) != napi_ok ||
        napi_set_named_property(env, exports, "supportsSharedTextures", supported) != napi_ok)
        return nullptr;
    return exports;
}
