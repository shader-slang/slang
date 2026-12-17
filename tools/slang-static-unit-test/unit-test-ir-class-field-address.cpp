// Tests for addressing a field of a class through the class reference with the `IRBuilder`
// overloads that derive the address type from the base.
//
// A field of a class is storage inside the object that the reference refers to, so its address is
// `get_field_addr(reference, key)` rather than an address derived from a pointer. Lower-to-IR
// builds that address with the `emitFieldAddress` overload that takes the result type, so no
// Slang source reaches the overloads that compute the result type from the base with a class
// reference as the base. We build the IR by hand to check that they accept one.

#include "compiler-core/slang-diagnostic-sink.h"
#include "slang/ir/slang-ir-validate.h"
#include "static-unit-test-env.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

/// Check that `addr` is `get_field_addr(base, key)` with the type of a read-write pointer to
/// `fieldType` in the generic address space, which is the type that lower-to-IR gives the address
/// of a class field.
static void checkClassFieldAddress(IRInst* addr, IRInst* base, IRInst* key, IRType* fieldType)
{
    SLANG_CHECK_ABORT(addr && addr->getOp() == kIROp_FieldAddress);
    SLANG_CHECK(addr->getOperand(0) == base);
    SLANG_CHECK(addr->getOperand(1) == key);
    auto ptrType = as<IRPtrType>(addr->getDataType());
    SLANG_CHECK_ABORT(ptrType);
    SLANG_CHECK(ptrType->getValueType() == fieldType);
    SLANG_CHECK(ptrType->getAccessQualifier() == AccessQualifier::ReadWrite);
    SLANG_CHECK(ptrType->getAddressSpace() == AddressSpace::Generic);
}

// Consider this example:
//
//     class Counter { int value; float scale; }
//     void reset(Counter counter) { counter.value = 1; counter.scale = 2.0; }
//
// We address `value` with `emitFieldAddress(counter, key)` and `scale` with the access-chain
// overload of `emitElementAddress`, which calls the former for every field key in the chain.
SLANG_UNIT_TEST(irFieldAddressThroughClassReference, NoRenderApi)
{
    StaticUnitTestEnv env(unitTestContext);
    RefPtr<IRModule> module = IRModule::create(env.getSessionImpl());
    IRBuilder builder(module.get());
    builder.setInsertInto(module.get());

    auto intType = builder.getIntType();
    auto floatType = builder.getFloatType();
    auto classDataType = builder.createClassDataType();
    auto valueKey = builder.createStructKey();
    auto scaleKey = builder.createStructKey();
    builder.createStructField(classDataType, valueKey, intType);
    builder.createStructField(classDataType, scaleKey, floatType);
    auto classRefType = builder.getClassRefType(classDataType);

    builder.setInsertInto(module.get());
    auto func = builder.createFunc();
    IRType* parameterTypes[] = {classRefType};
    func->setFullType(builder.getFuncType(1, parameterTypes, builder.getVoidType()));
    builder.setInsertInto(func);
    builder.emitBlock();
    auto counter = builder.emitParam(classRefType);

    auto valueAddr = builder.emitFieldAddress(counter, valueKey);
    checkClassFieldAddress(valueAddr, counter, valueKey, intType);
    builder.emitStore(valueAddr, builder.getIntValue(intType, 1));

    IRInst* accessChain[] = {scaleKey};
    auto scaleAddr = builder.emitElementAddress(counter, makeArrayView(accessChain));
    checkClassFieldAddress(scaleAddr, counter, scaleKey, floatType);
    builder.emitStore(scaleAddr, builder.getFloatValue(floatType, 2.0));

    builder.emitReturn();

    DiagnosticSink sink;
    validateIRModule(module.get(), &sink);
    SLANG_CHECK(sink.getErrorCount() == 0);
}
