// slang-ir-lower-class-types.h
#pragma once

namespace Slang
{
class DiagnosticSink;
struct IRModule;
class TargetProgram;

/// Lower the classes and the array objects of `module` to structs, the references to them to
/// pointers, and the instructions that create, count, access and free an object to ordinary
/// code. A COM interface is lowered the same way: a reference to an object behind one becomes
/// a pointer to a pointer to a virtual table, and a class holds one such pointer for each COM
/// interface that it implements.
///
/// A back end that runs this pass needs no notion of a class or of an array object
/// (`RuntimeArrayObject`, which a `String` is as well once `lowerStringType` has run): it sees
/// a struct that begins with the object header (the reference count and a pointer that is
/// reserved for type information, as `SlangObjectHeader` in `slang-host-object-runtime.h`
/// defines it), pointers to that struct, functions of the module that count references with
/// atomic instructions, and calls of the object runtime of `slang-rt` (`slang-rt-object.h`)
/// for what is not worth inlining: allocating and freeing an object, destroying one whose last
/// reference was dropped, and checking a deinitializer. The struct of an array object begins
/// with a `SlangRuntimeArrayObjectHeader`, and its elements follow as an array without a size.
///
/// A function of a virtual table has the type of a method of the interface with the attribute
/// `NativeMemberFunc`, and `lowerNativeCallingConvention` gives it the calling convention of a
/// C++ member function, so that the object can come from, and go to, code of a C++ compiler.
/// `sink` receives the error for a COM interface whose base interfaces a virtual table cannot
/// represent; the pass then leaves the module partly lowered, and the caller stops generating
/// code.
///
/// The pass runs after `lowerComInterfaces`, which makes each reference to a COM interface a
/// `ComPtr` or a `NativePtr` and gives each method the types that native code passes; after the
/// ownership passes (`insertExplicitOwnership`, `foldRetainRelease` and `expandAggregateOps`),
/// which tell a counted reference from a pointer by its type; and after
/// `legalizeArrayReturnType`, which makes a method that returns an array return it through an
/// `out` parameter, the form in which a function of a virtual table calls the method.
void lowerClassTypes(IRModule* module, TargetProgram* targetProgram, DiagnosticSink* sink);

} // namespace Slang
