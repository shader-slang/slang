#ifndef SLANG_IR_INSERT_DEBUG_VALUE_STORE_H
#define SLANG_IR_INSERT_DEBUG_VALUE_STORE_H

#include "core/slang-basic.h"
#include "core/slang-func-ptr.h"

namespace Slang
{
struct IRModule;
struct IRType;
struct IRFunc;
struct IRInst;
struct IRDebugDeclare;

struct DebugValueStoreContext
{
    Dictionary<IRType*, bool> m_mapTypeToDebugability;
    bool isDebuggableType(IRType* type);
    bool isDebugVarTypeSupported(IRType* type);
    void insertDebugValueStore(IRFunc* func);
    bool isTypeKind(IRInst* inst);
};
void insertDebugValueStore(DebugValueStoreContext& context, IRModule* module);

/// Keeps, for each debug variable that has a `DebugDeclare`, either its declarations or its
/// recorded values. insertDebugValueStore describes a reference parameter in both ways, because
/// the storage that it declares does not always survive to emission. If
/// `isDeclarationExpressible` accepts every declaration of a variable, the declarations describe
/// it and we remove its `DebugValue`s; otherwise we remove the declarations and keep the values.
void resolveDebugDeclares(
    IRModule* module,
    const Func<bool, IRDebugDeclare*>& isDeclarationExpressible);

} // namespace Slang

#endif // SLANG_IR_INSERT_DEBUG_VALUE_STORE_H
