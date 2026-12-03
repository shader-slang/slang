#ifndef SLANG_IR_INSERT_DEBUG_VALUE_STORE_H
#define SLANG_IR_INSERT_DEBUG_VALUE_STORE_H

#include "core/slang-array-view.h"
#include "core/slang-func-ptr.h"

namespace Slang
{
struct IRModule;
struct IRInst;
struct IRDebugDeclare;

/// Emits declarations and value bindings for source variables of every type in the module.
void insertDebugValueStore(IRModule* module);

/// Splits a pack's debug binding into existing element fragments when its parameters expand.
void expandDebugValuePackBindings(IRInst* packValue, ArrayView<IRInst*> elements);

/// Keeps, for each debug variable that has a `DebugDeclare`, either its declarations, when
/// `isDeclarationExpressible` accepts all of them, or its `DebugValue`s. The comment on the
/// definition explains why both descriptions exist and why the declarations are preferred.
void resolveDebugDeclares(
    IRModule* module,
    const Func<bool, IRDebugDeclare*>& isDeclarationExpressible);

} // namespace Slang

#endif // SLANG_IR_INSERT_DEBUG_VALUE_STORE_H
