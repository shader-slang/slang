// unit-test-fossil.cpp
//
// Test that Fossil preserves shared object identity during recursive reads.
// Reading a ring grows the object table while the first callback is still
// active. The last link must find the node that callback published.

#include "slang/serialization/slang-serialize-fossil.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

namespace
{
// Each node holds a non-owning link to the next node in the ring.
struct Node
{
    Node* next = nullptr;
};

// Use the same variant encoding as an AST node and follow next immediately.
// On read, the caller supplies a ChunkedList<Node> as the serializer context.
// Store the new node in the shared pointer slot before following next so the
// last link can refer back to the first node.
//
template<typename S>
void serializeObject(S const& serializer, Node*& node, Node*)
{
    SLANG_SCOPED_SERIALIZER_VARIANT(serializer);
    if (isReading(serializer))
        node = serializer.getContext()->add(Node());
    serialize(serializer, node->next);
}
} // namespace

SLANG_UNIT_TEST(fossilSharedPointerCycle, NoRenderApi)
{
    constexpr Index count = 64;
    Node ring[count];
    for (Index i = 0; i < count; ++i)
        ring[i].next = &ring[(i + 1) % count];

    BlobBuilder builder;
    {
        Fossil::SerialWriter writer(builder);
        Serializer<Fossil::SerialWriter, ChunkedList<Node>> serializer(&writer);
        auto first = &ring[0];
        serialize(serializer, first);
    }
    ComPtr<ISlangBlob> blob;
    builder.writeToBlob(blob.writeRef());
    SLANG_CHECK_ABORT(blob);

    ChunkedList<Node> nodes;
    Fossil::ReadContext context;
    Fossil::SerialReader reader(context, Fossil::getRootValue(blob));
    Serializer<Fossil::SerialReader, ChunkedList<Node>> serializer(&reader, &nodes);
    Node* first = nullptr;
    serialize(serializer, first);
    SLANG_CHECK_ABORT(nodes.getCount() == count);
    auto current = first;
    for (Index i = 0; i < count; ++i)
    {
        SLANG_CHECK_ABORT(current);
        current = current->next;
        if (i + 1 < count)
            SLANG_CHECK_ABORT(current != first);
    }
    SLANG_CHECK(current == first);
}
