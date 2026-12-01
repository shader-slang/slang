//TEST:INTERPRET(hgvm,filecheck=CHECK): -api default

// Dropping the head of a long linked list destroys every node: destroying one node releases the
// next. The VM bounds how deeply these destructions nest on the native stack and finishes the
// rest from a worklist, so a list much longer than the native stack could hold still releases
// completely. The test runner closes the VM after `main` and fails if any object is still
// alive, so this test also checks that every node was freed.

class Node
{
    // The tail node never assigns `next`, so its field keeps the null handle of a new object.
    Node next;
    uint value;

    __init(uint nodeValue) { value = nodeValue; }

    __init(Node rest, uint nodeValue)
    {
        next = rest;
        value = nodeValue;
    }
}

[host]
void main()
{
    Node head = new Node(0);
    for (uint i = 1; i < 200000; i++)
        head = new Node(head, i);

    // CHECK: 199999
    print(head.value);
    head = new Node(0);
    // CHECK: released
    print("released");
}
