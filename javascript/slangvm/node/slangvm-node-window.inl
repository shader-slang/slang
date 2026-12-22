// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Included inside the native addon's private namespace after its Node-API helpers.

/// Bound the lifetime of JS handles even when one Slang invocation presents thousands of frames.
struct HandleScope
{
    napi_env env;
    napi_handle_scope scope;
    explicit HandleScope(napi_env env)
        : env(env)
    {
        check(napi_open_handle_scope(env, &scope));
    }
    ~HandleScope() { napi_close_handle_scope(env, scope); }
};

uint32_t arrayLength(napi_env env, napi_value array)
{
    bool isArray;
    check(napi_is_array(env, array, &isArray));
    require(isArray, "Expected an array");
    uint32_t count;
    check(napi_get_array_length(env, array, &count));
    return count;
}

double number(napi_env env, napi_value value)
{
    double x;
    require(
        napi_get_value_double(env, value, &x) == napi_ok && std::isfinite(x),
        "Expected a finite number");
    return x;
}

uint32_t unsignedInteger(double x)
{
    require(x >= 0 && x <= UINT32_MAX && std::trunc(x) == x, "Expected an unsigned integer");
    return uint32_t(x);
}

HGVMInputEvent parseEvent(napi_env env, napi_value row)
{
    require(arrayLength(env, row) == 7, "Expected [kind, key, button, x, y, dx, dy]");
    double data[7];
    for (uint32_t i = 0; i < SLANG_COUNT_OF(data); ++i)
    {
        napi_value item;
        check(napi_get_element(env, row, i, &item));
        data[i] = number(env, item);
        require(
            std::abs(data[i]) <= (std::numeric_limits<float>::max)(),
            "Window input value out of range");
    }
    HGVMInputEvent event;
    event.type = HGVMInputEventType(unsignedInteger(data[0]));
    require(
        event.type > HGVMInputEventType::None &&
            event.type <= HGVMInputEventType::MouseDoubleClick &&
            event.type != HGVMInputEventType::WindowResize,
        "Invalid input event kind");
    event.key = unsignedInteger(data[1]);
    event.button = unsignedInteger(data[2]);
    event.position[0] = float(data[3]);
    event.position[1] = float(data[4]);
    event.scroll[0] = float(data[5]);
    event.scroll[1] = float(data[6]);
    return event;
}

/// HGVM presents to an offscreen render target on the same Vulkan device as its shaders.
/// The JS host runs synchronously on the calling thread at the two window instructions.
class WindowHost : public IHGVMHostServices
{
    using Object = HGVMHostObject;
    using Kind = HGVMHostObjectKind;

public:
    static constexpr uint32_t kMaxSide = 4096;

    explicit WindowHost(rhi::IDevice* device)
        : m_device(device), m_blitter(device)
    {
    }

    struct Window : Object
    {
        Window(WindowHost* host, uint32_t width, uint32_t height)
            : Object(Kind::Window, host), width(width), height(height)
        {
            // A viewer can initialize its camera before the first surface acquisition.
            HGVMInputEvent resize;
            resize.type = HGVMInputEventType::WindowResize;
            resize.size[0] = width;
            resize.size[1] = height;
            events.add(resize);
        }

        uint32_t width;
        uint32_t height;
        bool open = true;
        bool shared = false;
        List<HGVMInputEvent> events;
        Index nextEvent = 0;
    };

    /// The JS window owns its callbacks as frozen properties. Borrow their handles only
    /// during the enclosing invoke() so a closure capturing the window remains collectable.
    void attach(napi_env env, Window* window, napi_value wrapper)
    {
        Callbacks cb = {env, window};
        check(napi_get_named_property(env, wrapper, "onEvents", &cb.events));
        check(napi_get_named_property(env, wrapper, "onPresent", &cb.present));

#if defined(SLANG_NODE_SHARED_TEXTURES)
        if (window->shared)
        {
            bool has;
            check(napi_has_own_property(env, wrapper, stringValue(env, "waitForRelease"), &has));
            if (has)
                check(napi_get_named_property(env, wrapper, "waitForRelease", &cb.waitForRelease));
        }
#endif
        m_callbacks.add(cb);
    }

    // Only the event hook suspends the interpreter at a field-safe instruction.
    bool inEvents = false;

    void detachAll() { m_callbacks.clear(); }

    SlangResult processWindowEvents(Object* object, bool& open, String&) override
    {
        auto window = static_cast<Window*>(object);
        open = window->open;
        if (!open)
            return SLANG_OK;
        auto& cb = callbacks(window);
        HandleScope scope(cb.env);
        napi_value receiver, result;
        check(napi_get_undefined(cb.env, &receiver));
        // Reading the returned event array can also invoke JavaScript getters.
        inEvents = true;
        SLANG_DEFER(inEvents = false);
        check(napi_call_function(cb.env, receiver, cb.events, 0, nullptr, &result));
        napi_valuetype kind;
        check(napi_typeof(cb.env, result, &kind));
        if (kind == napi_boolean)
        {
            check(napi_get_value_bool(cb.env, result, &open));
            window->open = open;
            return SLANG_OK;
        }

        const auto count = arrayLength(cb.env, result);
        require(count <= 4096, "Window input batch too large");
        List<HGVMInputEvent> pending;
        for (uint32_t i = 0; i < count; ++i)
        {
            napi_value row;
            check(napi_get_element(cb.env, result, i, &row));
            pending.add(parseEvent(cb.env, row));
        }
        // Some programs only pump the window. Bound memory if they never poll input.
        auto& queue = window->events;
        Index discard =
            (std::max)(window->nextEvent, queue.getCount() + pending.getCount() - Index(4096));
        if (discard)
            queue.removeRange(0, discard);
        window->nextEvent = 0;
        queue.addRange(pending);
        return SLANG_OK;
    }

    SlangResult pollInputEvent(Object* object, HGVMInputEvent& result, String&) override
    {
        auto window = static_cast<Window*>(object);
        result = window->nextEvent < window->events.getCount() ? window->events[window->nextEvent++]
                                                               : HGVMInputEvent{};
        return SLANG_OK;
    }

    SlangResult closeWindow(Object* object, String&) override
    {
        static_cast<Window*>(object)->open = false;
        return SLANG_OK;
    }

    SlangResult setWindowTitle(Object*, std::string_view, String&) override { return SLANG_OK; }

    SlangResult createSurface(
        Object* object,
        rhi::Format format,
        uint32_t,
        RefPtr<Object>& result,
        String& error) override
    {
        if (format != rhi::Format::RGBA8Unorm && format != rhi::Format::RGBA8UnormSrgb)
        {
            error = "The Node window supports rgba8Unorm and rgba8UnormSrgb surfaces";
            return SLANG_FAIL;
        }
        auto window = static_cast<Window*>(object);
        result = new Surface(this, window, format);
        return resizeSurface(result, window->width, window->height, error);
    }

    SlangResult resizeSurface(Object* object, uint32_t width, uint32_t height, String& error)
        override
    {
        auto surface = static_cast<Surface*>(object);
        if (width > kMaxSide || height > kMaxSide)
        {
            error = "The Node window supports at most 4096 pixels per side";
            return SLANG_E_INVALID_ARG;
        }
        surface->image.setNull();
#if defined(SLANG_NODE_SHARED_TEXTURES)
        surface->pool.reset();
        surface->reserved = false;
#endif
        surface->info.width = width;
        surface->info.height = height;
        if (!width || !height)
            return SLANG_E_NOT_AVAILABLE;
        surface->generation = ++m_generation;
        surface->sequence = 0;
#if defined(SLANG_NODE_SHARED_TEXTURES)
        if (surface->window->shared)
        {
            auto pool = std::make_unique<SharedTexturePool>();
            if (pool->initialize(m_device, surface->description()))
            {
                surface->pool = std::move(pool);
                return SLANG_OK;
            }
            surface->window->shared = false;
        }
#endif
        return ensureOffscreen(*surface, error);
    }

    SlangResult getSurfaceDimensions(Object* object, uint32_t& width, uint32_t& height, String&)
        override
    {
        auto surface = static_cast<Surface*>(object);
        width = surface->info.width;
        height = surface->info.height;
        return SLANG_OK;
    }

    SlangResult waitForSurface(Object* object, String& error) override
    {
        auto& surface = *static_cast<Surface*>(object);
        if (!surface.info.width || !surface.info.height)
            return SLANG_E_NOT_AVAILABLE;
#if defined(SLANG_NODE_SHARED_TEXTURES)
        if (surface.pool && surface.window->shared)
        {
            if (!surface.reserved)
                surface.reserved = reserve(callbacks(surface.window), surface);
            if (surface.reserved)
                return SLANG_OK;
            // The consumer still owns the old slot. Never overwrite it, even on timeout.
            surface.window->shared = false;
        }
#endif
        return ensureOffscreen(surface, error);
    }

    SlangResult acquireSurfaceTexture(Object* object, ComPtr<rhi::ITexture>& image, String& error)
        override
    {
        auto& surface = *static_cast<Surface*>(object);
        SLANG_RETURN_ON_FAIL(waitForSurface(object, error));
#if defined(SLANG_NODE_SHARED_TEXTURES)
        if (surface.pool && !surface.image)
        {
            // Slang renders directly into the Vulkan image backed by the shared allocation.
            surface.image = surface.pool->acquire(surface.slot());
            if (!surface.image)
            {
                surface.window->shared = false;
                SLANG_RETURN_ON_FAIL(ensureOffscreen(surface, error));
            }
        }
#endif
        image = surface.image;
        return SLANG_OK;
    }

    SlangResult blitTexture2D(rhi::ITexture* dst, rhi::ITexture* src, String& error) override
    {
        return m_blitter.blit(dst, src, error);
    }

    SlangResult presentSurface(Object* target, String&) override
    {
        auto& surface = *static_cast<Surface*>(target);
        auto& cb = callbacks(surface.window);
        if (!surface.image)
            return SLANG_E_NOT_AVAILABLE;
        auto env = cb.env;
        HandleScope scope(env);
        FrameSource source{m_device.get(), surface};
        RefPtr<Frame> borrow = new Frame;
        borrow->source = &source;
        SLANG_DEFER(borrow->source = nullptr);
        auto frame = object(env);
        wrap(env, frame, kFrame, borrow);
        napi_property_descriptor method = {};
        method.utf8name = "readPixels";
        method.method = callback<readPixels>;
        check(napi_define_properties(env, frame, 1, &method));
        define(env, frame, "width", integer(env, surface.info.width));
        define(env, frame, "height", integer(env, surface.info.height));
        define(env, frame, "generation", integer(env, surface.generation));
        define(env, frame, "sequence", integer(env, surface.sequence + 1));
        define(env, frame, "format", stringValue(env, "rgba8"));
        bool srgb = surface.info.format == rhi::Format::RGBA8UnormSrgb;
        define(env, frame, "colorSpace", stringValue(env, srgb ? "srgb" : "unspecified"));
        bool shared = false;
#if defined(SLANG_NODE_SHARED_TEXTURES)
        if (surface.pool)
        {
            surface.reserved = false;
            shared = surface.pool->release(surface.slot());
            if (shared)
                describeShared(env, frame, surface);
            else
                surface.window->shared = false;
        }
#endif
        napi_value result;
        check(napi_call_function(env, undefined(env), cb.present, 1, &frame, &result));
        napi_valuetype kind;
        check(napi_typeof(env, result, &kind));
        if (shared || kind != napi_undefined)
        {
            bool accepted;
            require(
                napi_get_value_bool(env, result, &accepted) == napi_ok,
                "onPresent must return a boolean synchronously for a shared image, "
                "or a boolean or undefined for a private image");
            if (!accepted)
                surface.window->shared = false;
        }
#if defined(SLANG_NODE_SHARED_TEXTURES)
        if (surface.pool)
            surface.image.setNull();
#endif
        ++surface.sequence;
        return SLANG_OK;
    }

private:
    struct Callbacks
    {
        napi_env env;
        Window* window;
        napi_value events = nullptr;
        napi_value present = nullptr;
#if defined(SLANG_NODE_SHARED_TEXTURES)
        napi_value waitForRelease = nullptr;
#endif
    };

    const Callbacks& callbacks(Window* window)
    {
        for (const auto& cb : m_callbacks)
            if (cb.window == window)
                return cb;
        throw Exception("Pass the window to the current HGVM invocation");
    }

    struct Surface : Object
    {
        Surface(WindowHost* host, Window* window, rhi::Format format)
            : Object(Kind::Surface, host), window(window)
        {
            info.format = format;
        }
        RefPtr<Window> window;
        TextureInfo info;
        uint32_t generation = 0;
        uint32_t sequence = 0; // Number of images already presented in this generation.
#if defined(SLANG_NODE_SHARED_TEXTURES)
        std::unique_ptr<SharedTexturePool> pool;
        bool reserved = false;

        unsigned slot() const { return sequence % SharedTexturePool::kCount; }
#endif
        ComPtr<rhi::ITexture> image;

        rhi::TextureDesc description() const
        {
            rhi::TextureDesc desc = {};
            desc.type = rhi::TextureType::Texture2D;
            desc.size = {info.width, info.height, 1};
            desc.format = info.format;
            desc.usage = rhi::TextureUsage::RenderTarget | rhi::TextureUsage::CopySource;
            desc.defaultState = rhi::ResourceState::CopySource;
            return desc;
        }
    };

    SlangResult ensureOffscreen(Surface& surface, String& error)
    {
#if defined(SLANG_NODE_SHARED_TEXTURES)
        if (surface.pool)
        {
            surface.image.setNull();
            surface.pool.reset();
        }
#endif
        if (!surface.image)
            surface.image = m_device->createTexture(surface.description());
        if (surface.image)
            return SLANG_OK;
        error = "Cannot create an offscreen Node window surface";
        return SLANG_FAIL;
    }

    uint32_t m_generation = 0;

    /// The callback only borrows GPU state. Keep the readback alive for repeated
    /// reads within the callback, even if the JS wrapper outlives the window.
    struct FrameSource
    {
        rhi::IDevice* device;
        Surface& surface;
        ComPtr<slang::IBlob> data;
        rhi::SubresourceLayout layout = {};
    };

    struct Frame : RefObject
    {
        FrameSource* source = nullptr;
    };

    static napi_value readPixels(Call& call)
    {
        auto source = call.receiver<Frame>(kFrame)->source;
        require(source, "readPixels is only valid during onPresent");
        auto& surface = source->surface;
        if (!source->data)
        {
#if defined(SLANG_NODE_SHARED_TEXTURES)
            // The consumer must finish external reads before requesting pixels.
            if (surface.pool)
                require(surface.pool->acquire(surface.slot()), "Cannot reclaim the window image");
#endif
            auto result =
                source->device
                    ->readTexture(surface.image, 0, 0, source->data.writeRef(), &source->layout);
            require(SLANG_SUCCEEDED(result) && source->data, "Cannot read the window image");
        }

        // RHI rows may include padding. Give JS an independent, tightly packed copy.
        const auto row = size_t(surface.info.width) * 4;
        const auto height = surface.info.height;
        const auto pitch = source->layout.rowPitch;
        const auto size = source->data->getBufferSize();
        require(
            pitch >= row && size >= row && (size - row) / pitch >= height - 1,
            "Invalid window image layout");
        const auto pixels = static_cast<const uint8_t*>(source->data->getBufferPointer());
        napi_value result;
        void* buffer;
        check(napi_create_buffer(call.env, row * height, &buffer, &result));
        for (uint32_t y = 0; y < height; ++y)
            memcpy(static_cast<uint8_t*>(buffer) + y * row, pixels + y * pitch, row);
        return result;
    }

    static napi_value stringValue(napi_env env, const char* name)
    {
        napi_value result;
        check(napi_create_string_utf8(env, name, NAPI_AUTO_LENGTH, &result));
        return result;
    }

    static napi_value integer(napi_env env, uint32_t value)
    {
        napi_value result;
        check(napi_create_uint32(env, value, &result));
        return result;
    }

#if defined(SLANG_NODE_SHARED_TEXTURES)
    static bool accepted(napi_env env, napi_value fn, size_t count, napi_value* args)
    {
        napi_value receiver, result;
        check(napi_get_undefined(env, &receiver));
        check(napi_call_function(env, receiver, fn, count, args, &result));
        bool ok;
        require(
            napi_get_value_bool(env, result, &ok) == napi_ok,
            "Shared texture callbacks must return a boolean synchronously");
        return ok;
    }

    static bool reserve(const Callbacks& cb, const Surface& surface)
    {
        constexpr auto count = SharedTexturePool::kCount;
        if (surface.sequence < count || !cb.waitForRelease)
            return true;
        HandleScope scope(cb.env);
        napi_value args[] = {
            integer(cb.env, surface.generation),
            integer(cb.env, surface.sequence + 1 - count)};
        return accepted(cb.env, cb.waitForRelease, 2, args);
    }

    static void describeShared(napi_env env, napi_value frame, const Surface& surface)
    {
        constexpr auto count = SharedTexturePool::kCount;
        napi_value handles;
        check(napi_create_array_with_length(env, count, &handles));
        for (unsigned i = 0; i < count; ++i)
            check(napi_set_element(env, handles, i, integer(env, surface.pool->handle(i))));
        define(env, frame, "handles", handles);
        define(env, frame, "vendor", integer(env, surface.pool->vendor()));
        define(env, frame, "device", integer(env, surface.pool->deviceId()));
        define(env, frame, "handle", integer(env, surface.pool->handle(surface.slot())));
    }
#endif

    List<Callbacks> m_callbacks;
    ComPtr<rhi::IDevice> m_device;
    TextureBlitter m_blitter;
};
