#ifndef SLANG_IR_LOWER_BUFFER_ELEMENT_TYPE_H
#define SLANG_IR_LOWER_BUFFER_ELEMENT_TYPE_H

#include "slang/ir/slang-ir.h"

namespace Slang
{
struct IRModule;
struct IRBuilder;
class TargetProgram;
struct IRTypeLayoutRules;
struct IRType;
struct IRPtrType;
enum class IRTypeLayoutRuleName;
class DiagnosticSink;

enum class BufferElementTypeLoweringPolicyKind
{
    Default,
    KhronosTarget,
    MetalParameterBlock,
    MetalPointerLowering,
    WGSL,
    LLVM,
    Metal
};

struct BufferElementTypeLoweringOptions
{
    BufferElementTypeLoweringPolicyKind loweringPolicyKind =
        BufferElementTypeLoweringPolicyKind::Default;
};

// For each struct type S used as element type of a ConstantBuffer, ParameterBlock or
// [RW]StructuredBuffer, we create a lowered type L, where matrix types are lowered to arrays of
// vectors based on major-ness, and loads from the buffer are converted to L_to_S(load(buffer)), and
// stores to the buffer are converted to store(buffer, S_to_L(val)). This pass needs to take place
// after type legalization, and before array return type lowering because it may create functions
// that returns array typed values.
//
// `sink` receives an address-of-buffer-element-requiring-layout-conversion error when the pass
// encounters buffer-element addressing it cannot lower (a pointer into a buffer element whose
// storage layout differs from its natural layout). The sink must not be null, and a caller whose
// sink holds such an error must stop codegen: the pass only neutralizes the offending address with
// a poison placeholder, which is valid solely until compilation ends with that error.
//
void lowerBufferElementTypeToStorageType(
    IRModule* module,
    TargetProgram* target,
    DiagnosticSink* sink,
    BufferElementTypeLoweringOptions options = BufferElementTypeLoweringOptions());

// Returns the type layout rules should be used for a buffer resource type.
IRTypeLayoutRules* getTypeLayoutRuleForBuffer(TargetProgram* target, IRType* bufferType);
IRTypeLayoutRuleName getTypeLayoutRuleNameForBuffer(TargetProgram* target, IRType* bufferType);
IRType* getTypeLayoutTypeForBuffer(TargetProgram* target, IRBuilder& builder, IRType* bufferType);
IRPtrType* copyBufferLayoutToPointer(
    TargetProgram* target,
    IRBuilder& builder,
    IRType* bufferType,
    IRPtrTypeBase* pointerType);

} // namespace Slang

#endif
