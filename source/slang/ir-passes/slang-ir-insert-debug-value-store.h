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

/// Keeps, for each debug variable that has a `DebugDeclare`, either its declarations, when
/// `isDeclarationExpressible` accepts all of them, or its `DebugValue`s. The comment on the
/// definition explains why both descriptions exist and why the declarations are preferred.
void resolveDebugDeclares(
    IRModule* module,
    const Func<bool, IRDebugDeclare*>& isDeclarationExpressible);

} // namespace Slang

#endif // SLANG_IR_INSERT_DEBUG_VALUE_STORE_H
