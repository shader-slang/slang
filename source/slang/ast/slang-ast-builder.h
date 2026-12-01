// slang-ast-dump.h
#ifndef SLANG_AST_BUILDER_H
#define SLANG_AST_BUILDER_H

#include "core/slang-memory-arena.h"
#include "core/slang-type-traits.h"
#include "slang-ast-all.h"
#include "slang-ast-support-types.h"
#include "slang/ir/slang-ir.h"

#include <memory>
#include <mutex>
#include <type_traits>

namespace Slang
{
class RootASTBuilder;

/// Data shared by multiple `ASTBuilder`s that belong to the same hierarchy.
///
class SharedASTBuilder
{
    friend class ASTBuilder;

public:
    void registerBuiltinDecl(Decl* decl, BuiltinTypeModifier* modifier);
    void registerBuiltinRequirementDecl(Decl* decl, BuiltinRequirementModifier* modifier);
    void registerMagicDecl(Decl* decl, MagicTypeModifier* modifier);

    /// Get the string type
    Type* getStringType();

    /// Get the native string type
    Type* getNativeStringType();

    /// Get the enum type type
    Type* getEnumTypeType();
    /// Get the __Dynamic type
    Type* getDynamicType();
    /// Get the NullPtr type
    Type* getNullPtrType();
    /// Get the NullPtr type
    Type* getNoneType();
    /// Get the `IDifferentiable` type
    Type* getDiffInterfaceType();

    // Three `[sealed]` marker interfaces over the builtin scalar types (`__BuiltinIntegerType`,
    // `__BuiltinFloatingPointType`, `__BuiltinLogicalType`; see core.meta.slang), used by
    // `SemanticsExprVisitor::classifyBuiltinArithmeticElementType` to widen the builtin-operator
    // fast path to a generic parameter constrained by one of them -- see
    // `BuiltinArithmeticElementFamily` in slang-check-impl.h for that usage, and the .cpp for why
    // these are found by a core-module scan rather than `__magic_type` or scope lookup. Each
    // accessor returns null before the core module is available to search, and caches its result
    // (a linear scan of the core module) once found, so it runs at most once per session.
    Type* getBuiltinIntegerInterfaceType();
    Type* getBuiltinFloatingPointInterfaceType();
    Type* getBuiltinLogicalInterfaceType();

    Type* getIBufferDataLayoutType();

    Type* getErrorType();
    Type* getBottomType();
    Type* getInitializerListType();
    Type* getOverloadedType();

    SyntaxClass<NodeBase> findSyntaxClass(Name* name);

    SyntaxClass<NodeBase> findSyntaxClass(const UnownedStringSlice& slice);

    // Look up a magic declaration by its name
    Decl* findMagicDecl(String const& name);

    Decl* tryFindMagicDecl(String const& name);

    Decl* findBuiltinRequirementDecl(BuiltinRequirementKind kind)
    {
        return m_builtinRequirementDecls.getValue(kind);
    }

    /// A name pool that can be used for lookup for findClassInfo etc. It is the same pool as the
    /// Session.
    NamePool* getNamePool() { return m_namePool; }

    RootASTBuilder* getInnerASTBuilder() { return m_astBuilder; }

    Name* getThisTypeName()
    {
        if (!m_thisTypeName)
        {
            m_thisTypeName = getNamePool()->getName("This");
        }
        return m_thisTypeName;
    }

    /// Create every builtin type and name that this shared builder would otherwise create
    /// lazily on first use.
    ///
    /// We call this before freezing a global session's builtin modules for sharing (see
    /// `Session::freezeBuiltinModulesForSharing`): once frozen, this shared builder is reachable
    /// from several threads through the frozen root AST builder, so its lazily-filled fields
    /// must already be filled in.
    void createLazyBuiltinState();

private:
    friend class RootASTBuilder;
    friend class DerivedSessionASTBuilder;

    /// Initialize a shared AST builder owned by the given `rootASTBuilder`.
    SharedASTBuilder(Session* globalSession, RootASTBuilder* rootASTBuilder);

    /// Initialize the shared AST builder of a global session that shares the frozen builtin
    /// modules described by `frozenBuiltins`.
    ///
    /// The new shared builder starts with every builtin type and declaration that
    /// `frozenBuiltins` has recorded, and reports the frozen root AST builder that owns the
    /// builtin modules as its inner builder, but it uses the name pool and epoch of `session`.
    SharedASTBuilder(Session* session, SharedASTBuilder const& frozenBuiltins);

protected:
    // State shared between ASTBuilders

    Type* m_errorType = nullptr;
    Type* m_bottomType = nullptr;
    Type* m_initializerListType = nullptr;
    Type* m_overloadedType = nullptr;
    Type* m_IBufferDataLayoutType = nullptr;

    // The following types are created lazily, such that part of their definition
    // can be in the core module.
    //
    // Note(tfoley): These logically belong to `Type`,
    // but order-of-declaration stuff makes that tricky
    //
    // TODO(tfoley): These should really belong to the compilation context!
    //
    Type* m_stringType = nullptr;
    Type* m_nativeStringType = nullptr;
    Type* m_enumTypeType = nullptr;
    Type* m_dynamicType = nullptr;
    Type* m_nullPtrType = nullptr;
    Type* m_noneType = nullptr;
    Type* m_diffInterfaceType = nullptr;
    Type* m_forwardDiffFuncInterfaceType = nullptr;
    Type* m_builtinIntegerType = nullptr;
    Type* m_builtinFloatingPointType = nullptr;
    Type* m_builtinLogicalType = nullptr;
    Type* m_builtinTypes[Index(BaseType::CountOf)];
    Dictionary<String, Type*> m_magicEnumTypes;

    Dictionary<String, Decl*> m_magicDecls;
    Dictionary<BuiltinRequirementKind, Decl*> m_builtinRequirementDecls;

    Dictionary<UnownedStringSlice, SyntaxClass<NodeBase>> m_sliceToTypeMap;
    Dictionary<Name*, SyntaxClass<NodeBase>> m_nameToTypeMap;

    NamePool* m_namePool = nullptr;

    Name* m_thisTypeName = nullptr;

    /// The root AST builder that owns this shared storage.
    ///
    /// This field exists to support older code that passes around
    /// the `SharedASTBuilder` state directly, rather than just
    /// pass around the root AST builder. Once all the relevant
    /// code is cleaned up, this field should be removed.
    ///
    RootASTBuilder* m_astBuilder = nullptr;

    Session* m_session = nullptr;

    Index m_id = 1;
};

struct ValKey
{
    Val* val;
    HashCode hashCode;
    ValKey() = default;
    ValKey(Val* v)
    {
        val = v;
        Hasher hasher;
        hasher.hashValue(v->astNodeType);
        for (auto& operand : v->m_operands)
            hasher.hashValue(operand.values.intOperand);
        hashCode = hasher.getResult();
    }
    bool operator==(ValKey other) const
    {
        if (val == other.val)
            return true;
        if (hashCode != other.hashCode)
            return false;
        if (val->astNodeType != other.val->astNodeType)
            return false;
        if (val->m_operands.getCount() != other.val->m_operands.getCount())
            return false;
        for (Index i = 0; i < val->m_operands.getCount(); i++)
            if (val->m_operands[i].values.intOperand != other.val->m_operands[i].values.intOperand)
                return false;
        return true;
    }
    bool operator==(const ValNodeDesc& desc) const
    {
        if (hashCode != desc.getHashCode())
            return false;
        if (val->getClass() != desc.type)
            return false;
        if (val->m_operands.getCount() != desc.operands.getCount())
            return false;
        for (Index i = 0; i < val->m_operands.getCount(); i++)
            if (val->m_operands[i].values.intOperand != desc.operands[i].values.intOperand)
                return false;
        return true;
    }
    HashCode getHashCode() const { return hashCode; }
};

// Add a specialization which can hash both ValKey and ValNodeDesc
template<>
struct Hash<ValKey>
{
    using is_transparent = void;
    auto operator()(const ValKey& k) const { return k.getHashCode(); }
    auto operator()(const ValNodeDesc& k) const { return Hash<ValNodeDesc>{}(k); }
};

// A functor which can compare ValKey for equality with ValNodeDesc
struct ValKeyEqual
{
    using is_transparent = void;
    bool operator()(const Slang::ValKey& a, const Slang::ValKey& b) const { return a == b; }
    bool operator()(const Slang::ValNodeDesc& a, const Slang::ValKey& b) const { return b == a; }
};

class ASTBuilder : public RefObject
{
    friend class SharedASTBuilder;
    friend class DerivedSessionASTBuilder;
    friend class CapabilitySetVal;
    friend struct CapabilitySet;

public:
    /// Get a `Val` that has the AST node class and operands described by `desc`.
    ///
    /// If such a `Val` has already been created, it will be re-used.
    /// Otherwise, an appropriate one will be created.
    ///
    Val* _getOrCreateImpl(ValNodeDesc&& desc)
    {
        if (auto found = m_cachedNodes.tryGetValue(desc))
            return *found;

        return _getOrCreateImplSlowPath(_Move(desc));
    }

    /// A cache for AST nodes that are entirely defined by their node type, with
    /// no need for additional state.
    ///
    Dictionary<ValKey, Val*, Hash<ValKey>, ValKeyEqual> m_cachedNodes;

    Dictionary<GenericDecl*, List<Val*>> m_cachedGenericDefaultArgs;

    // For [PrimalSubstitute] and [PrimalSubstituteOf] decorators
    Dictionary<Decl*, ShortList<Decl*, 4>> m_substituteMap;

    /// Create AST types
    template<typename T>
    T* createImpl()
    {
        FrozenBuilderAllocationLock lock(this, IsBaseOf<Val, T>::Value);
        auto alloced = m_arena.allocate(sizeof(T));
        memset(alloced, 0, sizeof(T));
        auto result = _initAndAdd(new (alloced) T);
        return result;
    }

    template<typename T, typename... TArgs>
    T* createImpl(TArgs&&... args)
    {
        FrozenBuilderAllocationLock lock(this, IsBaseOf<Val, T>::Value);
        auto alloced = m_arena.allocate(sizeof(T));
        memset(alloced, 0, sizeof(T));
        auto result = _initAndAdd(new (alloced) T(std::forward<TArgs>(args)...));
        return result;
    }

    template<typename T>
    T* create()
    {
        static_assert(
            !IsBaseOf<Val, T>::Value,
            "ASTBuilder::create cannot be used to create a Val, use getOrCreate instead.");
        return createImpl<T>();
    }

    template<typename T, typename... TArgs>
    T* create(TArgs&&... args)
    {
        static_assert(
            !IsBaseOf<Val, T>::Value,
            "ASTBuilder::create cannot be used to create a Val, use getOrCreate instead.");
        return createImpl<T>(args...);
    }

public:
    // For compile time check to see if thing being constructed is an AST type
    template<typename T>
    struct IsValidType
    {
        enum
        {
            Value = IsBaseOf<NodeBase, T>::Value
        };
    };

    Index getEpoch();

    void incrementEpoch();

    MemoryArena& getArena() { return m_arena; }

    NamePool* getNamePool() { return getSharedASTBuilder()->getNamePool(); }

    template<typename T, typename... TArgs>
    SLANG_FORCE_INLINE T* getOrCreate(TArgs... args)
    {
        SLANG_COMPILE_TIME_ASSERT(IsValidType<T>::Value);
        ValNodeDesc desc;
        desc.type = getSyntaxClass<T>();
        addOrAppendToNodeList(desc.operands, args...);
        desc.init();
        auto result = (T*)_getOrCreateImpl(_Move(desc));
        return result;
    }

    template<typename T>
    SLANG_FORCE_INLINE T* getOrCreate()
    {
        SLANG_COMPILE_TIME_ASSERT(IsValidType<T>::Value);

        ValNodeDesc desc;
        desc.type = getSyntaxClass<T>();
        desc.init();
        auto result = (T*)_getOrCreateImpl(_Move(desc));
        return result;
    }

    InterfaceDecl* createInterfaceDecl(SourceLoc loc)
    {
        auto interfaceDecl = create<InterfaceDecl>();
        // Always include a `This` member and a `This:IThisInterface` member.
        auto thisDecl = create<ThisTypeDecl>();
        thisDecl->nameAndLoc.name = getSharedASTBuilder()->getThisTypeName();
        thisDecl->nameAndLoc.loc = loc;
        interfaceDecl->addMember(thisDecl);
        auto thisConstraint = create<ThisTypeConstraintDecl>();
        thisConstraint->loc = loc;
        thisDecl->addMember(thisConstraint);
        return interfaceDecl;
    }

    template<typename T>
    DeclRef<T> getDirectDeclRef(
        T* decl,
        typename std::enable_if_t<std::is_base_of_v<Decl, T>>* = nullptr)
    {
        return DeclRef<T>(decl);
    }

    template<typename T>
    DeclRef<T> getMemberDeclRef(DeclRef<Decl> parent, T* memberDecl)
    {
        if (!parent)
            return getDirectDeclRef(memberDecl);
        // A Generic value/type ParamDecl is always referred to directly.
        if (isGenericParam(memberDecl))
            return getDirectDeclRef(memberDecl);
        if (as<ThisTypeDecl>(memberDecl) && !as<InterfaceDecl>(memberDecl->parentDecl))
            return as<T>(parent);

        if (auto parentMemberDeclRef = as<MemberDeclRef>(parent.declRefBase))
        {
            return DeclRef<T>(getMemberDeclRef(parentMemberDeclRef->getParent(), memberDecl));
        }
        else if (auto parentGenericAppDeclRef = as<GenericAppDeclRef>(parent.declRefBase))
        {
            auto parentGenericDecl = parentGenericAppDeclRef->getGenericDecl();

            // Generic signature constraints are direct members of the `GenericDecl`, not of the
            // generic inner declaration. Consider this example:
            //
            //     void f<T>(T value) where T : IBar;
            //
            // The `where T : IBar` proof is stored under the `GenericDecl` for `f<T>`, while the
            // callable declaration is `GenericDecl.inner`. If substitution starts from
            // `MemberDeclRef(GenericAppDeclRef(G, G.inner, args), constraintUnderG)`, keep the
            // constraint under the same specialized generic environment instead of manufacturing a
            // member reference through `G.inner`, because the constraint is not a member of the
            // callable body.
            if (isConstraintDecl(memberDecl) && memberDecl->parentDecl == parentGenericDecl)
            {
                return getGenericAppDeclRef(
                           DeclRef<GenericDecl>(parentGenericAppDeclRef->getGenericDeclRef()),
                           parentGenericAppDeclRef->getArgs(),
                           memberDecl)
                    .template as<T>();
            }
        }
        else if (auto lookupDeclRef = as<LookupDeclRef>(parent.declRefBase))
        {
            // Handle some specicial case rules due to the way some of our builtin decls are
            // represented.
            // - Member(Lookup(w, This), x) ==> Lookup(w, X)
            //   Lookup of x from This is a lookup from w directly.
            // - Member(Lookup(w, someExtension), x) ==> Lookup(w, X)
            //   Lookup of a decl defined in an extension is to lookup directly.
            // - Member(Lookup(w, AssociatedType), TypeConstraintDecl) ==> Lookup(w,
            // TypeConstraintDecl)
            // - Member(Lookup(w, SubscriptDecl), GetterDecl/SetterDecl) ==> Lookup(w,
            // GetterDecl/SetterDecl)
            //   Type constraint of an associated type is defined directly in w.

            auto parentDeclKind = lookupDeclRef->getDecl()->astNodeType;
            switch (parentDeclKind)
            {
            case ASTNodeType::ThisTypeDecl:
            case ASTNodeType::ExtensionDecl:
            case ASTNodeType::AssocTypeDecl:
                return getLookupDeclRef(
                           lookupDeclRef->getLookupSource(),
                           lookupDeclRef->getWitness(),
                           memberDecl)
                    .template as<T>();
            case ASTNodeType::SubscriptDecl:
                if (memberDecl->astNodeType == ASTNodeType::GetterDecl ||
                    memberDecl->astNodeType == ASTNodeType::SetterDecl)
                {
                    return getLookupDeclRef(
                               lookupDeclRef->getLookupSource(),
                               lookupDeclRef->getWitness(),
                               memberDecl)
                        .template as<T>();
                }
                break;
            default:
                break;
            }
        }
        else if (auto directDeclRef = as<DirectDeclRef>(parent.declRefBase); directDeclRef)
        {
            return makeDeclRef(memberDecl);
        }

#if _DEBUG
        // Verify that member is indeed a member of parent.
        auto parentDecl = parent.getDecl();
        while (as<ThisTypeDecl>(parentDecl))
            parentDecl = parentDecl->parentDecl;
        bool foundParent = false;
        for (Decl* dd = memberDecl; dd; dd = dd->parentDecl)
        {
            if (dd == parentDecl)
            {
                foundParent = true;
                break;
            }
        }
        SLANG_ASSERT(foundParent);
#endif

        return DeclRef<T>(getOrCreate<MemberDeclRef>(memberDecl, parent.declRefBase));
    }

    /// Return the interned constant of type `type` with the stored value `value`. The type must
    /// not be null, and the value must already be narrowed to the type (see
    /// `isValueInRangeOfConstantType`), because the constant stores `value` as given.
    ConstantIntVal* getIntVal(Type* type, IntegerLiteralValue value)
    {
        // A constant without a type cannot be lowered to IR, and integer folding cannot know
        // its width, so every producer must know the type of the value it creates.
        SLANG_RELEASE_ASSERT(type);
#if _DEBUG
        // We check the range only in debug builds. In release builds, `SLANG_ASSERT` may turn
        // the condition into an optimizer assumption, which would still evaluate this check and
        // would make an out-of-range value undefined behavior instead of a stored value.
        SLANG_ASSERT(isValueInRangeOfConstantType(type, value));
#endif
        return getOrCreate<ConstantIntVal>(type, value);
    }

    /// Return `value` converted to the canonical form of a constant of type `type`, which
    /// `getIntVal` requires. The conversion wraps `value` modulo 2^width of the type in which
    /// integer folding represents `type` (see `getIntegerFoldingMathIntType`), keeping the low
    /// bits and sign- or zero-extending them as its signedness requires. For example, the
    /// `uint` canonical form of `0x200000001` is 1, the `int8_t` canonical form of 255 is -1,
    /// and an enum is narrowed to its tag type. A `bool` is 1 bit wide, so its canonical form is
    /// the low bit of `value`. Wrapping gives the result of `+`, `-` and `*` in `type` for
    /// operands that were combined in 64 bits. A type that integer folding does not represent
    /// keeps `value` unchanged.
    IntegerLiteralValue narrowValueToConstantType(Type* type, IntegerLiteralValue value);

    /// Return true when `value` is already in the canonical form for a constant of type `type`
    /// (see `narrowValueToConstantType`). For example, the `uint` value `0xffffffff00000000` is
    /// not canonical. The integer folder reads a constant's stored value directly, so a value
    /// that is out of range would make two constants that are equal in the target type compare
    /// unequal.
    bool isValueInRangeOfConstantType(Type* type, IntegerLiteralValue value)
    {
        return narrowValueToConstantType(type, value) == value;
    }

    IntVal* getTypeCastIntVal(Type* type, Val* base)
    {
        // Unwrap any existing type casts.
        while (auto baseTypeCast = as<TypeCastIntVal>(base))
            base = baseTypeCast->getBase();

        if (auto foldedCast = as<IntVal>(TypeCastIntVal::tryFoldImpl(this, type, base, nullptr)))
            return foldedCast;

        if (auto baseIntVal = as<IntVal>(base))
        {
            if (baseIntVal->getType() == type)
                return baseIntVal;
        }

        return getOrCreate<TypeCastIntVal>(type, base);
    }

    // Convert a declaration reference to the `Val` form used in generic substitution arguments:
    // type declarations are represented as `DeclRefType`, while generic value declarations are
    // represented as `DeclRefIntVal`.
    Val* getDeclRefVal(DeclRef<Decl> declRef)
    {
        if (isGenericValueParam(declRef) || declRef.as<GlobalGenericValueParamDecl>())
        {
            auto varDeclRef = declRef.as<VarDeclBase>();
            return getOrCreate<DeclRefIntVal>(varDeclRef.getDecl()->getType(), varDeclRef);
        }

        auto decl = declRef.getDecl();
        if (as<SimpleTypeDecl>(decl) || as<AggTypeDeclBase>(decl))
            return DeclRefType::create(this, declRef);

        return nullptr;
    }

    DeclRef<Decl> getGenericAppDeclRef(
        DeclRef<GenericDecl> genericDeclRef,
        ConstArrayView<Val*> args,
        Decl* innerDecl = nullptr)
    {
        if (!innerDecl)
            innerDecl = genericDeclRef.getDecl()->inner;

        return getOrCreate<GenericAppDeclRef>(innerDecl, genericDeclRef, args);
    }

    DeclRef<Decl> getGenericAppDeclRef(
        DeclRef<GenericDecl> genericDeclRef,
        Val::OperandView<Val> args,
        Decl* innerDecl = nullptr)
    {
        if (!innerDecl)
            innerDecl = genericDeclRef.getDecl()->inner;

        return getOrCreate<GenericAppDeclRef>(innerDecl, genericDeclRef, args);
    }

    DeclRef<Decl> getLookupDeclRef(Type* base, SubtypeWitness* subtypeWitness, Decl* declToLookup)
    {
        // A `LookupDeclRef`'s lookup `base` and its `subtypeWitness` must stay consistent:
        // `base` should be the type that `subtypeWitness` proves conforms to the interface
        // declaring `declToLookup` (i.e. `subtypeWitness->getSub()`). Conformance queries
        // (`SemanticsVisitor::checkAndConstructSubtypeWitness`) now guarantee the witness is
        // rooted at the queried type, so a caller threading both through here gets a
        // well-formed lookup. See #11469 for the interface-as-existential-box subtlety.
        auto result = getOrCreate<LookupDeclRef>(declToLookup, base, subtypeWitness);
        return result;
    }

    DeclRef<Decl> getLookupDeclRef(SubtypeWitness* subtypeWitness, Decl* declToLookup)
    {
        return getLookupDeclRef(subtypeWitness->getSub(), subtypeWitness, declToLookup);
    }

    NodeBase* createByNodeType(ASTNodeType nodeType);

    /// Get the built in types
    SLANG_FORCE_INLINE Type* getBoolType()
    {
        return m_sharedASTBuilder->m_builtinTypes[Index(BaseType::Bool)];
    }
    SLANG_FORCE_INLINE Type* getHalfType()
    {
        return m_sharedASTBuilder->m_builtinTypes[Index(BaseType::Half)];
    }
    SLANG_FORCE_INLINE Type* getFloatType()
    {
        return m_sharedASTBuilder->m_builtinTypes[Index(BaseType::Float)];
    }
    SLANG_FORCE_INLINE Type* getDoubleType()
    {
        return m_sharedASTBuilder->m_builtinTypes[Index(BaseType::Double)];
    }
    SLANG_FORCE_INLINE Type* getInt8Type()
    {
        return m_sharedASTBuilder->m_builtinTypes[Index(BaseType::Int8)];
    }
    SLANG_FORCE_INLINE Type* getInt16Type()
    {
        return m_sharedASTBuilder->m_builtinTypes[Index(BaseType::Int16)];
    }
    SLANG_FORCE_INLINE Type* getIntType()
    {
        return m_sharedASTBuilder->m_builtinTypes[Index(BaseType::Int)];
    }
    SLANG_FORCE_INLINE Type* getInt64Type()
    {
        return m_sharedASTBuilder->m_builtinTypes[Index(BaseType::Int64)];
    }
    SLANG_FORCE_INLINE Type* getIntPtrType()
    {
        return m_sharedASTBuilder->m_builtinTypes[Index(BaseType::IntPtr)];
    }
    SLANG_FORCE_INLINE Type* getUInt8Type()
    {
        return m_sharedASTBuilder->m_builtinTypes[Index(BaseType::UInt8)];
    }
    SLANG_FORCE_INLINE Type* getUInt16Type()
    {
        return m_sharedASTBuilder->m_builtinTypes[Index(BaseType::UInt16)];
    }
    SLANG_FORCE_INLINE Type* getUIntType()
    {
        return m_sharedASTBuilder->m_builtinTypes[Index(BaseType::UInt)];
    }
    SLANG_FORCE_INLINE Type* getUInt64Type()
    {
        return m_sharedASTBuilder->m_builtinTypes[Index(BaseType::UInt64)];
    }
    SLANG_FORCE_INLINE Type* getUIntPtrType()
    {
        return m_sharedASTBuilder->m_builtinTypes[Index(BaseType::UIntPtr)];
    }
    SLANG_FORCE_INLINE Type* getCharType()
    {
        return m_sharedASTBuilder->m_builtinTypes[Index(BaseType::Char)];
    }
    SLANG_FORCE_INLINE Type* getVoidType()
    {
        return m_sharedASTBuilder->m_builtinTypes[Index(BaseType::Void)];
    }

    /// Get a builtin type by the BaseType
    SLANG_FORCE_INLINE Type* getBuiltinType(BaseType flavor)
    {
        return m_sharedASTBuilder->m_builtinTypes[Index(flavor)];
    }

    Type* getSpecializedBuiltinType(Type* typeParam, const char* magicTypeName);
    Type* getSpecializedBuiltinType(ArrayView<Val*> genericArgs, const char* magicTypeName);

    Type* getMagicEnumType(const char* magicEnumName);

    Type* getDefaultLayoutType();
    Type* getDefaultPushConstantLayoutType();
    Type* getStd140LayoutType();
    Type* getStd430LayoutType();
    Type* getScalarLayoutType();
    Type* getCLayoutType();

    Type* getInitializerListType() { return m_sharedASTBuilder->getInitializerListType(); }
    Type* getOverloadedType() { return m_sharedASTBuilder->getOverloadedType(); }
    Type* getErrorType() { return m_sharedASTBuilder->getErrorType(); }
    Type* getBottomType() { return m_sharedASTBuilder->getBottomType(); }
    Type* getStringType() { return m_sharedASTBuilder->getStringType(); }
    Type* getNullPtrType() { return m_sharedASTBuilder->getNullPtrType(); }
    Type* getNoneType() { return m_sharedASTBuilder->getNoneType(); }
    Type* getEnumTypeType() { return m_sharedASTBuilder->getEnumTypeType(); }
    Type* getDiffInterfaceType() { return m_sharedASTBuilder->getDiffInterfaceType(); }

    Type* getForwardDiffFuncInterfaceType(Type* baseType, Witness* typeInfoWitness);
    Type* getBackwardDiffFuncInterfaceType(Type* baseType, Witness* typeInfoWitness);
    Type* getBwdCallableBaseType(Type* baseType, Witness* typeInfoWitness);

    // Construct the type `Ptr<valueType>`, where `Ptr`
    // is looked up as a builtin type.
    PtrType* getPtrType(
        Type* valueType,
        AccessQualifier accessQualifier,
        AddressSpace addrSpace,
        Type* dataLayout);
    PtrType* getPtrType(Type* valueType, Val* accessQualifier, Val* addrSpace, Type* dataLayout);

    // Construct the type `OutParam<valueType>`
    OutParamType* getOutParamType(Type* valueType);

    // Construct the type `InOutParam<valueType>`
    BorrowInOutParamType* getBorrowInOutParamType(Type* valueType);

    // Construct the type `RefParam<valueType>`
    RefParamType* getRefParamType(Type* valueType);

    // Construct the type `RefReadOnlyParam<valueType>`
    RefReadOnlyParamType* getRefReadOnlyParamType(Type* valueType);

    // Construct the type `RefWriteOnlyParam<valueType>`
    RefWriteOnlyParamType* getRefWriteOnlyParamType(Type* valueType);

    // Construct the type `ImmutableBorrowParam<valueType>`
    BorrowInParamType* getConstRefParamType(Type* valueType);

    // Construct the type `Ref<valueType>`
    ExplicitRefType* getExplicitRefType(Type* valueType);

    // Construct the type `Ref<valueType, .Read>`
    ExplicitRefType* getExplicitConstRefType(Type* valueType);

    // Construct the type `Optional<valueType>`
    OptionalType* getOptionalType(Type* valueType);

    // Construct a pointer type like `Ptr<valueType>`, but where
    // the actual type name for the pointer type is given by `ptrTypeName`
    PtrTypeBase* getPtrType(Type* valueType, char const* ptrTypeName);
    PtrTypeBase* getPtrType(
        Type* valueType,
        Val* accessQualifier,
        Val* addrSpace,
        Type* dataLayoutType,
        char const* ptrTypeName);
    PtrTypeBase* getPtrType(
        Type* valueType,
        AccessQualifier accessQualifier,
        AddressSpace addrSpace,
        Type* dataLayoutType,
        char const* ptrTypeName);

    ArrayExpressionType* getArrayType(Type* elementType, IntVal* elementCount);

    VectorExpressionType* getVectorType(Type* elementType, IntVal* elementCount);

    MatrixExpressionType* getMatrixType(
        Type* elementType,
        IntVal* rowCount,
        IntVal* colCount,
        IntVal* layout);

    ConstantBufferType* getConstantBufferType(
        Type* elementType,
        Type* layoutType,
        Val* layoutIsILayout);

    ParameterBlockType* getParameterBlockType(Type* elementType);

    HLSLSizedStructuredBufferType* getStructuredBufferType(Type* elementType);

    HLSLSizedRWStructuredBufferType* getRWStructuredBufferType(Type* elementType);

    SamplerStateType* getSamplerStateType();

    DifferentialPairType* getDifferentialPairType(Type* valueType, Witness* diffTypeWitness);

    DifferentialPtrPairType* getDifferentialPtrPairType(
        Type* valueType,
        Witness* diffRefTypeWitness);

    DeclRef<InterfaceDecl> getDifferentiableInterfaceDecl();
    DeclRef<InterfaceDecl> getDifferentiableRefInterfaceDecl();

    DeclRef<InterfaceDecl> getFunctionBaseInterfaceDecl();

    Type* getDifferentiableInterfaceType();
    Type* getDifferentiableRefInterfaceType();

    Type* getFunctionBaseType();

    bool isDifferentiableInterfaceAvailable();

    DeclRef<InterfaceDecl> getDefaultInitializableTypeInterfaceDecl();
    Type* getDefaultInitializableType();

    // See the identically named methods on `SharedASTBuilder` for what these are; these three
    // forward to them so callers can reach them the same way they reach
    // `getDifferentiableInterfaceType()` above.
    Type* getBuiltinIntegerInterfaceType()
    {
        return m_sharedASTBuilder->getBuiltinIntegerInterfaceType();
    }
    Type* getBuiltinFloatingPointInterfaceType()
    {
        return m_sharedASTBuilder->getBuiltinFloatingPointInterfaceType();
    }
    Type* getBuiltinLogicalInterfaceType()
    {
        return m_sharedASTBuilder->getBuiltinLogicalInterfaceType();
    }

    MeshOutputType* getMeshOutputTypeFromModifier(
        HLSLMeshShaderOutputModifier* modifier,
        Type* elementType,
        IntVal* maxElementCount);

    DeclRef<Decl> getBuiltinDeclRef(const char* builtinMagicTypeName, Val* genericArg);
    DeclRef<Decl> getBuiltinDeclRef(const char* builtinMagicTypeName, ArrayView<Val*> genericArgs);

    Type* getAndType(Type* left, Type* right);

    Type* getModifiedType(Type* base, Count modifierCount, Val* const* modifiers);
    Type* getModifiedType(Type* base, List<Val*> const& modifiers)
    {
        return getModifiedType(base, modifiers.getCount(), modifiers.getBuffer());
    }
    Val* getUNormModifierVal();
    Val* getSNormModifierVal();
    Val* getNoDiffModifierVal();

    /// Create a UIntSetVal from a UIntSet
    UIntSetVal* getUIntSetVal(const UIntSet& uintSet);

    /// Create a singleton CapabilitySetVal from a single CapabilityName
    CapabilitySetVal* getCapabilitySetVal(CapabilityName capability);

    TupleType* getTupleType(ArrayView<Type*> types);

    FuncType* getFuncType(ArrayView<Type*> parameters, Type* result, Type* errorType = nullptr);

    TypeType* getTypeType(Type* type);

    Type* getEachType(Type* baseType);

    Type* getExpandType(Type* pattern, ArrayView<Val*> capturedPacks);

    Type* getPackBranchType(Val* packOperand, Type* emptyType, Type* nonEmptyType);

    Type* getFirstElement(Type* basePack);

    Type* getLastElement(Type* basePack);

    Type* getTrimFirstPack(Type* basePack);

    Type* getTrimLastPack(Type* basePack);

    ConcreteTypePack* getTypePack(ArrayView<Type*> types);

    ConcreteIntValPack* getIntValPack(ArrayView<IntVal*> vals);

    IntVal* getEachIntVal(Type* elementType, Val* basePack);

    Val* getExpandIntValPack(Val* patternVal, ArrayView<Val*> capturedPacks);

    Val* getFirstElement(Val* basePack);

    Val* getLastElement(Val* basePack);

    Val* getTrimFirstPack(Val* basePack);

    Val* getTrimLastPack(Val* basePack);

    Val* getShapeConcatIntValPack(Val* leftPack, Val* rightPack, IntVal* axis);

    Val* getShapePermuteIntValPack(Val* valuePack, Val* orderPack);

    Val* getShapeSwapIntValPack(Val* valuePack, IntVal* dim0, IntVal* dim1);

    Val* getShapeReduceIntValPack(Val* valuePack, IntVal* axis);

    NonEmptyPackWitness* getNonEmptyPackWitness(Val* pack);
    DeclaredVariadicPackCountWitness* getDeclaredVariadicPackCountWitness(
        DeclRef<GenericVariadicPackCountConstraintDecl> declRef);
    ConcreteVariadicPackCountWitness* getConcreteVariadicPackCountWitness(
        IntVal* actualCount,
        IntVal* expectedCount);
    HasDiffTypeInfoWitness* getHasDiffTypeInfoWitness(
        DeclRef<HasDiffTypeInfoConstraintDecl> declRef);

    /// Produce a witness that `T : T` for any type `T`
    TypeEqualityWitness* getTypeEqualityWitness(Type* type);

    DeclaredSubtypeWitness* getDeclaredSubtypeWitness(
        Type* subType,
        Type* superType,
        DeclRef<Decl> const& declRef);

    TypePackSubtypeWitness* getSubtypeWitnessPack(
        Type* subType,
        Type* superType,
        ArrayView<SubtypeWitness*> witnesses);

    SubtypeWitness* getExpandSubtypeWitness(
        Type* subType,
        Type* superType,
        SubtypeWitness* patternWitness);

    SubtypeWitness* getEachSubtypeWitness(
        Type* subType,
        Type* superType,
        SubtypeWitness* patternWitness);

    SubtypeWitness* getFirstSubtypeWitness(
        Type* subType,
        Type* superType,
        SubtypeWitness* patternWitness);

    SubtypeWitness* getLastSubtypeWitness(
        Type* subType,
        Type* superType,
        SubtypeWitness* patternWitness);

    SubtypeWitness* getTrimFirstSubtypeWitness(
        Type* subType,
        Type* superType,
        SubtypeWitness* patternWitness);

    SubtypeWitness* getTrimLastSubtypeWitness(
        Type* subType,
        Type* superType,
        SubtypeWitness* patternWitness);

    SubtypeWitness* getPackBranchSubtypeWitness(
        Type* subType,
        Type* superType,
        Val* packOperand,
        SubtypeWitness* emptyWitness,
        SubtypeWitness* nonEmptyWitness);

    /// Produce a witness that `A <: C` given witnesses that `A <: B` and `B <: C`
    SubtypeWitness* getTransitiveSubtypeWitness(
        SubtypeWitness* aIsSubtypeOfBWitness,
        SubtypeWitness* bIsSubtypeOfCWitness);

    BuiltinTypeCoercionWitness* getBuiltinTypeCoercionWitness(Type* subType, Type* superType);

    DeclRefTypeCoercionWitness* getDeclRefTypeCoercionWitness(
        Type* subType,
        Type* superType,
        DeclRef<Decl> declRef);

    /// Helpers to get type info from the SharedASTBuilder
    SyntaxClass<NodeBase> findSyntaxClass(const UnownedStringSlice& slice)
    {
        return m_sharedASTBuilder->findSyntaxClass(slice);
    }

    SyntaxClass<NodeBase> findSyntaxClass(Name* name)
    {
        return m_sharedASTBuilder->findSyntaxClass(name);
    }

    MemoryArena& getMemoryArena() { return m_arena; }

    /// Get the shared AST builder
    SharedASTBuilder* getSharedASTBuilder() { return m_sharedASTBuilder; }

    /// Get the global session
    Session* getGlobalSession() { return m_sharedASTBuilder->m_session; }

    Index getId() { return m_id; }

    BreakableStmt::UniqueID generateUniqueIDForStmt() { return create<UniqueStmtIDNode>(); }

    /// Construct an `ASTBuilder` as a child of the given `parent` builder
    ///
    /// The `debugName` is helpful to distinguish between different AST
    /// builders when there are multiple active builders.
    ///
    ASTBuilder(ASTBuilder* parent, String const& debugName);

    /// Destructor.
    ~ASTBuilder();

    /// Is this AST builder a direct or indirect descendent of `ancestor`?
    ///
    /// Note that this returns `true` if `this == ancestor`.
    ///
    bool isDescendentOf(ASTBuilder* ancestor);

    /// Is this builder frozen?
    ///
    /// A frozen builder owns the AST of builtin modules that several global sessions share
    /// (see `Session::freezeBuiltinModulesForSharing`). The nodes it allocated before freezing
    /// are immutable from then on, and threads working on behalf of different global sessions
    /// read them concurrently without synchronization.
    ///
    /// A frozen builder can still be asked to create a new `Val` whose operands it owns. For
    /// example, the first time any session refers to `vector<float, 5>`, the type is created
    /// here, because the builtin `vector` declaration and `float` type both belong to this
    /// builder. Such creations happen under a lock and go into a separate cache (see
    /// `_getOrCreateValInFrozenBuilder`), so each value still has exactly one canonical node.
    ///
    bool isFrozen() const { return m_frozenState != nullptr; }

    /// Freeze this builder; see `isFrozen()`.
    ///
    /// The caller must have finished every lazy computation that would otherwise write to the
    /// nodes of this builder (see `Session::freezeBuiltinModulesForSharing`).
    void freeze();

    /// Call `visit` on every `ContainerDecl` that this builder has allocated, including those
    /// allocated while `visit` runs.
    template<typename TVisit>
    void forEachContainerDecl(TVisit const& visit)
    {
        // A container owns the list of its members, so `_initAndAdd` records every container in
        // `m_dtorNodes`.
        static_assert(!std::is_trivially_destructible<ContainerDecl>::value);
        for (Index i = 0; i < m_dtorNodes.getCount(); ++i)
        {
            if (auto containerDecl = as<ContainerDecl>(m_dtorNodes[i]))
                visit(containerDecl);
        }
    }

private:
    Val* _getOrCreateImplSlowPath(ValNodeDesc&& desc);
    ASTBuilder* _findAppropriateASTBuilderForVal(ValNodeDesc const& desc);
    Val* _getOrCreateValDirectly(ValNodeDesc&& desc);

    /// Find or create the `Val` described by `desc` in this frozen builder.
    ///
    /// The frozen `m_cachedNodes` dictionary has already been searched; this function looks for
    /// (and otherwise creates) the value among those created since the builder was frozen.
    Val* _getOrCreateValInFrozenBuilder(ValNodeDesc&& desc);

    /// State that exists only once a builder has been frozen.
    struct FrozenState
    {
        /// Serializes all allocation and caching in the frozen builder. The mutex is recursive
        /// because initializing a new node can create the nodes it depends on (for example, a
        /// new `Decl` gets a `DirectDeclRef`).
        std::recursive_mutex mutex;

        /// `Val`s created after freezing; see `isFrozen()`.
        Dictionary<ValKey, Val*, Hash<ValKey>, ValKeyEqual> valsCreatedAfterFreeze;
    };

    /// Holds the lock of a frozen builder for the duration of a node allocation, and does
    /// nothing for a builder that is not frozen.
    struct FrozenBuilderAllocationLock
    {
        FrozenBuilderAllocationLock(ASTBuilder* builder, bool isCreatingVal)
            : m_mutex(builder->m_frozenState ? &builder->m_frozenState->mutex : nullptr)
        {
            if (!m_mutex)
                return;

            // The nodes of a frozen builder represent builtin modules that are already fully
            // checked, so the only new nodes they need are `Val`s that canonicalize values
            // built from them (see `isFrozen()`).
            SLANG_ASSERT(isCreatingVal);
            SLANG_UNUSED(isCreatingVal);
            m_mutex->lock();
        }
        ~FrozenBuilderAllocationLock()
        {
            if (m_mutex)
                m_mutex->unlock();
        }

        std::recursive_mutex* m_mutex;
    };

protected:
    /// Default constructor.
    ///
    /// Should not be used outside of the implementation of
    /// `ASTBuilder` and `RootASTBuilder`.
    ///
    ASTBuilder();

    template<typename T>
    SLANG_FORCE_INLINE T* _initAndAdd(T* node)
    {
        SLANG_COMPILE_TIME_ASSERT(IsValidType<T>::Value);

        node->init(T::kType, this);
        // Only add it if it has a dtor that does some work
        if (!std::is_trivially_destructible<T>::value)
        {
            // Keep such that dtor can be run on ASTBuilder being dtored
            m_dtorNodes.add(node);
        }
        if (node->getClass().isSubClassOf(getSyntaxClass<Val>()))
        {
            auto val = (Val*)(node);
            val->m_resolvedValEpoch = getEpoch();
        }
        else if (node->getClass().isSubClassOf(getSyntaxClass<Decl>()))
        {
            ((Decl*)node)->m_defaultDeclRef = getOrCreate<DirectDeclRef>((Decl*)node);
        }
        return node;
    }

    /// The parent of this AST builder.
    ///
    /// AST nodes allocated using the parent builder are
    /// guaranteed to outlive nodes allocated using this builder.
    /// Because of the lifetime guarantees, it is safe for
    /// nodes created on a child/descendent builder to contain
    /// pointers to nodes created on a parent/ancestor builder,
    /// but not vice versa.
    ///
    RefPtr<ASTBuilder> m_parent;

    /// Nesting depth of this AST builder.
    ///
    /// If this builder has no parent, then the depth is zero.
    /// Otherwise, the depth is one more than the depth of
    /// the parent.
    ///
    Int m_depth = 0;

    /// Shared state for all AST builders in the same hierarchy.
    ///
    /// All `ASTBuilder`s that share the same root via their
    /// `m_parent` fields should be associated with the same
    /// `SharedASTBuilder`. The shared builder caches information
    /// that logically belongs at the root of the hierarchy,
    /// such as builtin types.
    ///
    SharedASTBuilder* m_sharedASTBuilder = nullptr;

    String m_name;
    Index m_id = -1;

    /// List of all nodes that require being dtored when ASTBuilder is dtored
    List<NodeBase*> m_dtorNodes;

    /// Cache for CapabilitySet::freeze() to avoid recreating identical CapabilitySetVal objects
    Dictionary<CapabilitySet, CapabilitySetVal*> m_capabilitySetCache;

    /// Cache for `CapabilitySetVal::thaw()` of values that belong to a frozen builder, which
    /// cannot cache the result on the value itself (see `ASTBuilder::isFrozen()`).
    Dictionary<CapabilitySetVal const*, CapabilitySet> m_thawedCapabilitySetCache;

    MemoryArena m_arena;

    /// Non-null once this builder has been frozen; see `isFrozen()`.
    std::unique_ptr<FrozenState> m_frozenState;
};

/// An `ASTBuilder` that is at the root of its own hierarchy.
///
/// Every AST builder that is not a `RootASTBuilder` must have
/// a parent AST builder.
///
/// This class owns the storage for the `SharedASTBuilder` that
/// is used for caching information about things like builtin
/// declarations/types, which would be redundant to cache at
/// every level of the hierarchy.
///
class RootASTBuilder : public ASTBuilder
{
public:
    /// Construct a root AST builder for the given `globalSession`.
    ///
    RootASTBuilder(Session* globalSession);

private:
    SharedASTBuilder m_sharedASTBuilderStorage;
};

/// The root of the AST builder hierarchy of a global session that shares its builtin modules
/// with other global sessions.
///
/// Consider a process with two global sessions that share builtin modules. The AST of those
/// modules belongs to one frozen `RootASTBuilder` (see `ASTBuilder::isFrozen()`), and each
/// session has its own `DerivedSessionASTBuilder`, which is a child of the frozen builder. The
/// AST builder of every linkage that a session creates is in turn a child of the session's
/// `DerivedSessionASTBuilder`.
///
/// A `DerivedSessionASTBuilder` owns the `SharedASTBuilder` of its session, which ties AST
/// building to the session's name pool and epoch. That shared builder reports the frozen
/// builder as its inner builder, so a `Val` whose operands all come from the builtin modules is
/// still created and cached by the frozen builder, giving it a single canonical node across all
/// of the sessions.
///
class DerivedSessionASTBuilder : public ASTBuilder
{
public:
    /// Construct the root AST builder of `globalSession`, which shares the builtin modules owned
    /// by the frozen `builtinASTBuilder`.
    DerivedSessionASTBuilder(Session* globalSession, RootASTBuilder* builtinASTBuilder);

private:
    SharedASTBuilder m_sharedASTBuilderStorage;
};

// Retrieves the ASTBuilder for the current compilation session.
// Session destruction must occur in LIFO order relative to creation.
ASTBuilder* getCurrentASTBuilder();

// Sets the ASTBuilder for the current compilation session.
void setCurrentASTBuilder(ASTBuilder* astBuilder);

struct SetASTBuilderContextRAII
{
    ASTBuilder* previousASTBuilder = nullptr;
    SetASTBuilderContextRAII(ASTBuilder* astBuilder)
    {
        previousASTBuilder = getCurrentASTBuilder();
        setCurrentASTBuilder(astBuilder);
    }
    ~SetASTBuilderContextRAII() { setCurrentASTBuilder(previousASTBuilder); }
};

#define SLANG_AST_BUILDER_RAII(astBuilder) \
    SetASTBuilderContextRAII _setASTBuilderContextRAII(astBuilder)

} // namespace Slang

#endif
