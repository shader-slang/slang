// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

// Slang declarations are borrowed while compiling. Copy only data, with no
// retained compiler pointers, JS handles, callbacks or references to the VM.
namespace TypeInfo
{
napi_value symbol(napi_env env, const char* key)
{
    napi_value global, ctor, get, name, result;
    check(napi_get_global(env, &global));
    check(napi_get_named_property(env, global, "Symbol", &ctor));
    check(napi_get_named_property(env, ctor, "for", &get));
    check(napi_create_string_utf8(env, key, NAPI_AUTO_LENGTH, &name));
    check(napi_call_function(env, ctor, get, 1, &name, &result));
    return result;
}

void attach(napi_env env, napi_value target, napi_value key, napi_value snapshot)
{
    napi_property_descriptor prop = {};
    prop.name = key;
    prop.value = snapshot;
    check(napi_define_properties(env, target, 1, &prop));
}

napi_value text(napi_env env, const char* string, size_t length = NAPI_AUTO_LENGTH)
{
    napi_value result;
    check(napi_create_string_utf8(env, string, length, &result));
    return result;
}

napi_value boolean(napi_env env, bool value)
{
    napi_value result;
    check(napi_get_boolean(env, value, &result));
    return result;
}

napi_value number(napi_env env, double value)
{
    napi_value result;
    check(napi_create_double(env, value, &result));
    return result;
}

template<typename F>
napi_value list(napi_env env, size_t count, F get)
{
    napi_value result;
    check(napi_create_array_with_length(env, count, &result));
    for (uint32_t i = 0; i < count; ++i)
        check(napi_set_element(env, result, i, get(i)));
    check(napi_object_freeze(env, result));
    return result;
}

napi_value literal(napi_env env, slang::Attribute* attr, uint32_t i)
{
    using Type = slang::TypeReflection;
    size_t size;
    if (auto value = attr->getArgumentValueString(i, &size))
        return text(env, value, size);
    int integer;
    if (SLANG_SUCCEEDED(attr->getArgumentValueInt(i, &integer)))
    {
        auto type = attr->getArgumentType(i);
        if (type && type->getScalarType() == Type::Bool)
            return boolean(env, integer != 0);
        if (type && type->getScalarType() == Type::UInt32)
            return number(env, uint32_t(integer));
        return number(env, integer);
    }
    float real;
    if (SLANG_SUCCEEDED(attr->getArgumentValueFloat(i, &real)))
        return number(env, real);
    // Keep argument positions for expressions the reflection API cannot evaluate.
    return undefined(env);
}

template<typename T>
napi_value attributes(napi_env env, slang::ProgramLayout* layout, T* owner, bool nested = false)
{
    return list(
        env,
        owner ? owner->getUserAttributeCount() : 0,
        [&](uint32_t index)
        {
            auto attr = owner->getUserAttributeByIndex(index);
            auto result = object(env);
            define(env, result, "name", text(env, attr->getName()));
            define(
                env,
                result,
                "args",
                list(
                    env,
                    attr->getArgumentCount(),
                    [&](uint32_t i) { return literal(env, attr, i); }));
            // Reflect the attribute declaration itself to one level. Recursive
            // attribute declarations need no special treatment.
            if (!nested)
            {
                auto name = String(attr->getName()) + "Attribute";
                auto type = layout ? layout->findTypeByName(name.getBuffer()) : nullptr;
                define(
                    env,
                    result,
                    "parameters",
                    list(
                        env,
                        type ? type->getFieldCount() : 0,
                        [&](uint32_t i)
                        { return text(env, type->getFieldByIndex(i)->getName()); }));
                define(env, result, "attributes", attributes(env, layout, type, true));
            }
            check(napi_object_freeze(env, result));
            return result;
        });
}

// Keep names of exported classes compatible with the constructor keys. For
// types without a simple name, preserve the compiler's spelling.
napi_value typeName(napi_env env, slang::TypeReflection* type)
{
    if (type->getKind() == slang::TypeReflection::Kind::Vector &&
        type->getScalarType() == slang::TypeReflection::Float32)
        return text(env, ("float" + std::to_string(type->getElementCount())).c_str());
    if (auto name = type->getName())
        return text(env, name);
    ComPtr<slang::IBlob> full;
    if (SLANG_SUCCEEDED(type->getFullName(full.writeRef())) && full)
        return text(env, static_cast<const char*>(full->getBufferPointer()), full->getBufferSize());
    return undefined(env);
}

napi_value entrySnapshot(napi_env env, const HGBCCompiler::Reflection& reflection)
{
    if (!reflection.entryPoint)
        return undefined(env);

    auto function = reflection.entryPoint->getFunctionReflection();
    auto result = object(env);
    define(env, result, "name", text(env, function->getName()));
    define(env, result, "returnTypeName", typeName(env, function->getReturnType()));
    slang::ProgramLayout* layout = nullptr;
    define(
        env,
        result,
        "parameters",
        list(
            env,
            function->getParameterCount(),
            [&](uint32_t index)
            {
                auto parameter = function->getParameterByIndex(index);
                auto item = object(env);
                auto name = parameter->getName();
                define(env, item, "name", name ? text(env, name) : undefined(env));
                define(env, item, "typeName", typeName(env, parameter->getType()));
                if (!layout && parameter->getUserAttributeCount())
                    layout = reflection.module->getLayout();
                define(env, item, "attributes", attributes(env, layout, parameter));
                check(napi_object_freeze(env, item));
                return item;
            }));
    check(napi_object_freeze(env, result));
    return result;
}

template<typename T>
T unpack(const uint8_t* bytes)
{
    T result;
    std::memcpy(&result, bytes, sizeof(T));
    return result;
}

void addDefault(napi_env env, napi_value target, slang::VariableReflection* field)
{
    using Type = slang::TypeReflection;
    auto type = field->getType();
    bool vector = type->getKind() == Type::Kind::Vector;
    if (!vector && type->getKind() != Type::Kind::Scalar)
        return;
    auto width = vector ? type->getElementCount() : 1;
    if (!width || width > 4)
        return;
    auto scalar = type->getScalarType();
    ComPtr<slang::IBlob> value;
    if (SLANG_FAILED(field->getDefaultValueBlob(value.writeRef())) || !value)
        return;
    // Reflection returns packed, native-endian defaults including 32-bit bools.
    size_t stride = scalar == Type::Float16 ? 2 : scalar == Type::Float64 ? 8 : 4;
    if (value->getBufferSize() != width * stride)
        return;
    auto component = [&](uint32_t index)
    {
        auto bytes = static_cast<const uint8_t*>(value->getBufferPointer()) + index * stride;
        switch (scalar)
        {
        case Type::Bool:
            return boolean(env, unpack<uint32_t>(bytes) != 0);
        case Type::Int32:
            return number(env, unpack<int32_t>(bytes));
        case Type::UInt32:
            return number(env, unpack<uint32_t>(bytes));
        case Type::Float16:
            return number(env, HalfToFloat(unpack<uint16_t>(bytes)));
        case Type::Float32:
            return number(env, unpack<float>(bytes));
        case Type::Float64:
            return number(env, unpack<double>(bytes));
        default:
            return undefined(env);
        }
    };
    define(env, target, "defaultValue", vector ? list(env, width, component) : component(0));
}

// Classes expose fields on their declaration. Imports can have namesakes in
// other modules of this session, so match the resolved type as well as its name.
slang::DeclReflection* findDeclaration(
    slang::IModule* module,
    slang::ProgramLayout* layout,
    const char* name)
{
    auto type = layout ? layout->findTypeByName(name) : nullptr;
    if (!type)
        return nullptr;
    auto search = [&](slang::IModule* candidate) -> slang::DeclReflection*
    {
        auto root = candidate->getModuleReflection();
        for (unsigned i = 0; i < root->getChildrenCount(); ++i)
        {
            auto decl = root->getChild(i);
            auto member = decl->getName();
            if (member && !std::strcmp(name, member) && decl->getType() == type)
                return decl;
        }
        return nullptr;
    };
    if (auto decl = search(module))
        return decl;
    auto session = module->getSession();
    for (SlangInt i = 0; i < session->getLoadedModuleCount(); ++i)
    {
        auto imported = session->getLoadedModule(i);
        if (imported != module)
            if (auto decl = search(imported))
                return decl;
    }
    return nullptr;
}

napi_value snapshot(napi_env env, Program* program, slang::IModule* module)
{
    auto result = object(env);
    auto& types = program->getIndex().typeExports;
    auto layout = types.empty() ? nullptr : module->getLayout();
    for (const auto& [name, id] : types)
    {
        auto info = object(env);
        auto cls = program->findClassType(id);
        auto desc = cls ? cls : program->findStructType(id);
        define(env, info, "name", text(env, name.c_str()));
        define(env, info, "kind", text(env, cls ? "class" : "struct"));
        auto decl = findDeclaration(module, layout, name.c_str());
        define(env, info, "attributes", attributes(env, layout, decl ? decl->getType() : nullptr));
        std::unordered_map<std::string, slang::VariableReflection*> fields;
        for (unsigned i = 0; decl && i < decl->getChildrenCount(); ++i)
        {
            auto field = decl->getChild(i)->asVariable();
            if (field && field->getName() && !field->findModifier(slang::Modifier::Static))
                fields.emplace(field->getName(), field);
        }
        // HGBC is authoritative for the field order, access flags and types
        // available to the host, including fields with no source annotation.
        define(
            env,
            info,
            "fields",
            list(
                env,
                desc ? desc->fields.size() : 0,
                [&](uint32_t i)
                {
                    const auto& member = desc->fields[i];
                    auto field = object(env);
                    auto source = fields.find(member.name);
                    auto variable = source != fields.end() ? source->second : nullptr;
                    auto name = program->getSlangTypeName(member.typeId).value_or("");
                    auto fieldType = text(env, name.c_str());
                    if (variable)
                    {
                        using Type = slang::TypeReflection;
                        auto type = variable->getType();
                        if (type->getKind() == Type::Kind::Vector &&
                            type->getScalarType() == Type::Float32)
                            fieldType = typeName(env, type);
                        if (type->isArray())
                        {
                            auto element = typeName(env, type->getElementType());
                            define(env, field, "elementTypeName", element);
                            size_t count = type->getElementCount();
                            if (count != SLANG_UNBOUNDED_SIZE && count != SLANG_UNKNOWN_SIZE)
                                define(env, field, "elementCount", number(env, double(count)));
                        }
                        addDefault(env, field, variable);
                    }
                    define(env, field, "name", text(env, member.name.c_str()));
                    define(env, field, "typeName", fieldType);
                    define(env, field, "public", boolean(env, member.isPublic));
                    define(env, field, "writable", boolean(env, member.isWritable));
                    define(env, field, "attributes", attributes(env, layout, variable));
                    check(napi_object_freeze(env, field));
                    return field;
                }));
        check(napi_object_freeze(env, info));
        define(env, result, name.c_str(), info);
    }
    check(napi_object_freeze(env, result));
    return result;
}
} // namespace TypeInfo
