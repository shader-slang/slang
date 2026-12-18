#ifndef SLANG_IR_INSERT_DEBUG_VALUE_STORE_H
#define SLANG_IR_INSERT_DEBUG_VALUE_STORE_H

#include "core/slang-array-view.h"
#include "core/slang-func-ptr.h"

namespace Slang
{
struct IRModule;
struct IRInst;
struct IRFunc;
struct IRParam;
struct IRDebugDeclare;

/// Emits declarations and value bindings for the source variables in the module whose types the
/// debug information can describe.
void insertDebugValueStore(IRModule* module);

/// Splits a pack's debug binding into existing element fragments when its parameters expand.
void expandDebugValuePackBindings(IRInst* packValue, ArrayView<IRInst*> elements);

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

} // namespace Slang

#endif // SLANG_IR_INSERT_DEBUG_VALUE_STORE_H
