// A Fossil array can still be read when its count is unsuitable for reserving
// list storage. We vary the bounds on the same array to exercise both cases.

#include "slang/serialization/slang-serialize-fossil.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

// Each query starts at the beginning of the same serialized array.
static Index getSizeHint(Fossil::ReadContext& context, Fossil::AnyValPtr array, Size elementSize)
{
    Fossil::SerialReader reader(context, array);
    Fossil::SerialReader::Scope scope;
    reader.beginArray(scope);
    const Index hint = reader.getArraySizeHint(elementSize);
    reader.endArray(scope);
    return hint;
}

SLANG_UNIT_TEST(fossilArraySizeHint, NoRenderApi)
{
    List<Int32> input;
    input.add(17);
    input.add(42);

    BlobBuilder builder;
    {
        Fossil::SerialWriter writer(builder);
        Serializer<Fossil::SerialWriter, void> serializer(&writer);
        serialize(serializer, input);
    }
    ComPtr<ISlangBlob> blob;
    builder.writeToBlob(blob.writeRef());

    // The root value is a pointer to the array. Starting at the first element
    // lets us set an exact bound without counting the blob header or layout.
    auto root = Fossil::as<FossilizedPtr<void>>(Fossil::getRootValue(blob.get()));
    SLANG_CHECK_ABORT(root);
    auto array = root->getTargetValPtr();
    const Size encodedSize = input.getCount() * sizeof(Int32);
    Fossil::ReadContext exact(array.getDataPtr(), encodedSize);
    SLANG_CHECK(getSizeHint(exact, array, sizeof(Int32)) == input.getCount());

    // The encoded elements fit, but a list of wider elements would not.
    SLANG_CHECK(getSizeHint(exact, array, sizeof(Int64)) == 0);

    // A smaller destination cannot make up for a missing byte in the encoding.
    Fossil::ReadContext truncated(array.getDataPtr(), encodedSize - 1);
    SLANG_CHECK(getSizeHint(truncated, array, sizeof(uint16_t)) == 0);

    // Without payload bounds, the reader gives no hint. The list still reads
    // every element because the hint only controls the initial reservation.
    Fossil::ReadContext unbounded;
    SLANG_CHECK(getSizeHint(unbounded, array, sizeof(Int32)) == 0);
    Fossil::SerialReader reader(unbounded, array);
    Serializer<Fossil::SerialReader, void> serializer(&reader);
    List<Int32> output;
    serialize(serializer, output);
    SLANG_CHECK(output == input);
}
