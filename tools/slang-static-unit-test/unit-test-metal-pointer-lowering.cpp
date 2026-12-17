#include "slang/ir-passes/slang-ir-lower-buffer-element-type.h"
#include "slang/slang-module.h"
#include "slang/slang-session.h"
#include "static-unit-test-env.h"
#include "unit-test/slang-unit-test.h"

#include "compiler-core/slang-diagnostic-sink.h"

using namespace Slang;

// The late pointer pass sees physical structs from earlier Metal lowering. Compare IR types
// directly because inlining can hide redundant conversions in the generated Metal source.
SLANG_UNIT_TEST(metalPointerLoweringUsesEnclosingBuffer, NoRenderApi)
{
    StaticUnitTestEnv env(unitTestContext);
    auto targetModule = env.checkModuleFromSource("metalPointerTarget", "");
    SLANG_CHECK_ABORT(targetModule);
    auto linkage = targetModule->getLinkage();
    auto metal = linkage->addTarget(CodeGenTarget::Metal);
    auto target = targetModule->getTargetProgram(linkage->targets[metal]);

    IRFixtureBuilder fixture(env.getSessionImpl());
    auto module = fixture.getModule();
    IRBuilder builder(module);
    builder.setInsertInto(module);

    // struct Record { uint** indirect; }
    // struct Params { Record* data; }
    auto record = builder.createStructType();
    auto indirect = builder.createStructKey();
    auto ptr = builder.getPtrType(builder.getUIntType(), AddressSpace::Global);
    builder.createStructField(record, indirect, builder.getPtrType(ptr, AddressSpace::Global));
    builder.addPhysicalTypeDecoration(record);

    auto params = builder.createStructType();
    auto data = builder.createStructKey();
    builder.createStructField(params, data, builder.getPtrType(record, AddressSpace::Global));
    builder.addPhysicalTypeDecoration(params);

    auto block = builder.createGlobalParam(builder.getType(kIROp_ParameterBlockType, params));
    auto rows =
        builder.createGlobalParam(builder.getType(kIROp_HLSLRWStructuredBufferType, params));
    auto records = builder.createGlobalParam(builder.getType(kIROp_ParameterBlockType, record));

    // The pass takes a sink to report unsupported addressing on; this test's IR is all
    // supported, so the sink stays empty.
    DiagnosticSink sink;

    lowerBufferElementTypeToStorageType(
        module,
        target,
        &sink,
        {BufferElementTypeLoweringPolicyKind::MetalPointerLowering});

    // The indirect pointer lives in separate storage. It cannot force a new Params type.
    SLANG_CHECK(
        cast<IRUniformParameterGroupType>(block->getDataType())->getElementType() == params);

    // The same data field in storage and the multi-level pointer in a block must still lower.
    auto row = cast<IRHLSLStructuredBufferTypeBase>(rows->getDataType())->getElementType();
    auto storedRecord = cast<IRUniformParameterGroupType>(records->getDataType())->getElementType();
    auto rowData = findStructField(row, data);
    auto recordIndirect = findStructField(storedRecord, indirect);
    SLANG_CHECK(rowData && rowData->getFieldType()->getOp() == kIROp_UIntPtrType);
    SLANG_CHECK(recordIndirect && recordIndirect->getFieldType()->getOp() == kIROp_UIntPtrType);
}
