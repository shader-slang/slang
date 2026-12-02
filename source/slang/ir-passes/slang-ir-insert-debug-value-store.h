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
