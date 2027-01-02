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
struct IRParam;
struct IRDebugDeclare;
struct IRDebugVar;

struct DebugValueStoreContext
{
    Dictionary<IRType*, bool> m_mapTypeToDebugability;
    bool isDebuggableType(IRType* type);
    bool isDebugVarTypeSupported(IRType* type);
    void insertDebugValueStore(IRFunc* func);
    bool isTypeKind(IRInst* inst);
};
void insertDebugValueStore(DebugValueStoreContext& context, IRModule* module);

/// Renumbers the parameter debug variables of `func` after a pass changed its parameter list;
/// `newArgIndices[i]` is the new position of old parameter `i`, or -1 if it is no longer one.
void remapDebugVarArgIndices(IRFunc* func, ArrayView<Index> newArgIndices);

/// Renumbers the parameter debug variables of `func` after a pass changed its parameter list;
/// `originalParams` is the list before the pass, and a parameter no longer in `func` loses its
/// argument index.
void remapDebugVarArgIndices(IRFunc* func, ArrayView<IRParam*> originalParams);

/// Renumbers the parameter debug variables of `func`; old parameter `i` stays an argument only if
/// `oldParamReplacements[i]`, the value that now stands for it, is still a parameter of `func`.
void remapDebugVarArgIndices(IRFunc* func, ArrayView<IRInst*> oldParamReplacements);

/// Keeps, for each debug variable that has a `DebugDeclare`, either its declarations, when
/// `isDeclarationExpressible` accepts all of them, or its `DebugValue`s. The comment on the
/// definition explains why both descriptions exist and why the declarations are preferred.
void resolveDebugDeclares(
    IRModule* module,
    const Func<bool, IRDebugDeclare*>& isDeclarationExpressible);

/// Removes `debugVar` together with its `DebugValue`s and `DebugDeclare`s, for a pass that finds
/// that the target cannot describe the variable. The debugger does not show the variable then.
void removeDebugVar(IRDebugVar* debugVar);

} // namespace Slang

#endif // SLANG_IR_INSERT_DEBUG_VALUE_STORE_H
