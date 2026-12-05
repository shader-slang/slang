// slang-ir-expand-aggregate-ops.h
#pragma once

namespace Slang
{
struct IRModule;

/// Replace every element-wise instruction in `module` whose operand is an aggregate with the same
/// instruction on each element of the aggregate that it affects.
///
/// An element-wise instruction is one whose effect on an aggregate is, by definition, its effect
/// on every element. `retain` and `release` are the element-wise instructions today. Consider
/// `release(%holder)`, where `%holder` is a `struct Holder { Node node; int count; }` and `Node`
/// is a class. The pass rewrites it to:
///
///     %node = get_field(%holder, node)
///     release(%node)
///
/// A pass that inserts such an instruction can therefore apply it to a value of any type without
/// knowing the layout of the type, and a back end implements the instruction only for the
/// element types that it acts on, which is a class reference for `retain` and `release`.
///
/// The implementation file lists, in one place, the instructions that the pass expands and the
/// types that each of them affects. Adding an element-wise instruction means adding its opcode
/// there.
void expandAggregateOps(IRModule* module);

} // namespace Slang
