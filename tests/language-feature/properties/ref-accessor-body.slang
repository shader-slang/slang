//TEST:INTERPRET(filecheck=CHECK): -experimental-feature

// Checks a `ref` accessor whose body is written in Slang: `return <location>;` returns the
// location and not a copy of the value that is stored there, so code that writes through the
// subscript or the property modifies the storage that the accessor names.

struct Point
{
    int x;
    int y;
}

struct Grid
{
    Point cells[4];
    int writes = 0;

    __subscript(int index) -> Point
    {
        get { return cells[index]; }

        // The accessor counts how often code asks for a location.
        [mutating]
        ref
        {
            writes++;
            return cells[index];
        }
    }

    property Point first
    {
        get { return cells[0]; }

        [mutating]
        ref { return cells[0]; }
    }
}

void moveRight(inout Point point)
{
    point.x += 10;
}

void main()
{
    Grid grid;
    for (int i = 0; i < 4; i++)
        grid.cells[i] = Point(i, 0);
    grid.writes = 0;

    grid[1] = Point(5, 6);  // an assignment to the whole element
    grid[2].y = 7;          // an assignment to a part of the element
    grid[3].x += 2;         // a compound assignment
    moveRight(grid[3]);     // an `inout` argument
    grid.first.y = 9;       // a property with a `ref` accessor
    moveRight(grid.first);

    // CHECK: 10 9
    printf("%d %d\n", grid.cells[0].x, grid.cells[0].y);
    // CHECK: 5 6
    printf("%d %d\n", grid.cells[1].x, grid.cells[1].y);
    // CHECK: 2 7
    printf("%d %d\n", grid.cells[2].x, grid.cells[2].y);
    // CHECK: 15 0
    printf("%d %d\n", grid.cells[3].x, grid.cells[3].y);

    // Reading goes through `get`, so only the four writes above asked for a location.
    // CHECK: 4
    printf("%d\n", grid.writes);
}
