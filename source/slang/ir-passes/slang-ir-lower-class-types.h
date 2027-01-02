// slang-ir-lower-class-types.h
#pragma once

namespace Slang
{
struct IRModule;
class TargetProgram;

/// Lower the classes of `module` to structs, the references to their instances to pointers,
/// and the instructions that create, count and free an instance to ordinary code.
///
/// A back end that runs this pass needs no notion of a class: it sees a struct that begins
/// with the object header (the reference count and a pointer that is reserved for type
/// information, as `SlangObjectHeader` in `slang-host-object-runtime.h` defines it), pointers
/// to that struct, functions of the module that count references with atomic instructions,
/// and calls of the object runtime of `slang-rt` (`slang-rt-object.h`) for what is not worth
/// inlining: allocating and freeing an instance, destroying one whose last reference was
/// dropped, and checking a deinitializer.
///
/// The pass runs after the ownership passes (`insertExplicitOwnership`, `foldRetainRelease` and
/// `expandAggregateOps`), which tell a counted reference from a pointer by its type.
void lowerClassTypes(IRModule* module, TargetProgram* targetProgram);

} // namespace Slang
