//TEST:INTERPRET(hgvm,filecheck=CHECK,exit-code=1): -api default

// Reference counting never frees objects that refer to each other. The test runner closes the
// VM after `main` and reports objects that are still alive, which is how every other HGVM test
// checks that its program released all of its objects. Here the two nodes form a cycle, so both
// outlive the program and the close reports them.

class Node
{
    Optional<Node> other;
    __init() {}
}

[host]
void main()
{
    let first = new Node();
    let second = new Node();
    first.other = second;
    second.other = first;
    print("cycle created");
}

// The runner reports the failing result code and the error before the program's output.
// CHECK: result code =
// CHECK: HGVM closed with 2 objects still alive
// CHECK: cycle created
