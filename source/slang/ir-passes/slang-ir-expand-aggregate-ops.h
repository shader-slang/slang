// slang-ir-expand-aggregate-ops.h
#pragma once

#include "slang/ir/slang-ir-insts-enum.h"

namespace Slang
{
struct IRModule;
struct IRType;

/// Describes a family of element-wise instructions for `expandAggregateOps`: which opcodes
/// belong to it, and which element types each of them acts on.
///
/// An element-wise instruction takes one operand, returns nothing, and its effect on an
/// aggregate is, by definition, its effect on every element. A pass that inserts such
/// instructions defines a policy for them, so `expandAggregateOps` itself names no particular
/// opcode. For example, `retain` and `release` share the policy `CountedReferenceOpPolicy`.
struct ElementwiseOpPolicy
{
    /// Return whether `op` is an element-wise instruction of this family.
    virtual bool isElementwiseOp(IROp op) const = 0;

    /// Return whether the element-wise instruction `op` does anything to a value of `type`.
    /// `expandAggregateOps` emits nothing for an element that the instruction does not affect,
    /// such as the `int` field of a struct that is released.
    virtual bool doesOpAffectType(IROp op, IRType* type) const = 0;

    /// Return whether the element-wise instruction `op` visits the elements of an aggregate from
    /// the last to the first. `release` does, so that a value drops its references in the
    /// reverse of the order in which its elements are declared.
    virtual bool visitsElementsInReverse(IROp op) const = 0;
};

/// Replace every instruction in `module` that `policy` describes as element-wise, and whose
/// operand is an aggregate, with the same instruction on each element of the aggregate that
/// it affects.
///
/// Consider `release(%holder)`, where `%holder` is a `struct Holder { Node node; int count; }`
/// and `Node` is a class. With `CountedReferenceOpPolicy`, the pass rewrites it to:
///
///     %node = get_field(%holder, node)
///     release(%node)
///
/// A pass that inserts such an instruction can therefore apply it to a value of any type without
/// knowing the layout of the type, and a back end implements the instruction only for the
/// element types that it acts on, which is a class reference for `retain` and `release`.
void expandAggregateOps(IRModule* module, const ElementwiseOpPolicy& policy);

} // namespace Slang
