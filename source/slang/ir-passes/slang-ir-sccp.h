// slang-ir-sccp.h
#pragma once
#include "core/slang-string.h"
#include "slang/ir/slang-ir-insts-enum.h"

namespace Slang
{
struct IRModule;
struct IRInst;
struct TranslationContext;
class DiagnosticSink;
class TargetProgram;

/// Apply Sparse Conditional Constant Propagation (SCCP) to a module.
///
/// This optimization replaces instructions that can only ever evaluate
/// to a single (well-defined) value with that constant value, and
/// also eliminates conditional branches where the condition will
/// always evaluate to a constant (which can lead to entire blocks
/// becoming dead code)
/// Returns true if IR is changed.
bool applySparseConditionalConstantPropagation(
    IRModule* module,
    TargetProgram* targetProgram,
    DiagnosticSink* sink);
bool applySparseConditionalConstantPropagationForGlobalScope(
    IRModule* module,
    TargetProgram* targetProgram,
    DiagnosticSink* sink);

bool applySparseConditionalConstantPropagation(
    IRInst* func,
    TargetProgram* targetProgram,
    DiagnosticSink* sink,
    TranslationContext* translationContext = nullptr);

IRInst* tryConstantFoldInst(IRModule* module, TargetProgram* targetProgram, IRInst* inst);

bool isEvaluableOpCode(IROp op);

/// The operands and the operator of an integer operation whose result is target-defined, formatted
/// for a diagnostic. For example, `INT_MIN / -1` is described by `arg0Val = "-2147483648"`,
/// `op = "/"` and `arg1Val = "-1"`.
struct TargetDefinedConstantIntOp
{
    String arg0Val;
    const char* op = nullptr;
    String arg1Val;
};

/// Return true if `inst` is an integer `div`, `irem`, `lsh` or `rsh` whose operands are integer
/// constants and whose result is target-defined, such as `INT_MIN / -1`, `INT_MIN % -1`, `1 << 32`
/// or `1 >> -1`, and describe the operation in `outOp`. SCCP evaluates the operation with the same
/// `MathIntOps` function, reports a target-defined result, and leaves the instruction unfolded, so
/// the instruction can reach target code generation.
bool isTargetDefinedConstantIntOp(IRInst* inst, TargetDefinedConstantIntOp& outOp);

} // namespace Slang
