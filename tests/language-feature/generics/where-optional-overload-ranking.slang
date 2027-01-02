//TEST:INTERPRET(filecheck=CHECK):

// An optional constraint does not take part in overload ranking. A candidate is ranked as if its
// optional constraints were not written, whether or not they are satisfied.

// `IThing` is the interface that the optional constraints below name.
interface IThing
{
    int get();
}

// `IDerivedThing` inherits from `IThing`, so a type that conforms to it conforms to `IThing`
// through one inheritance step.
interface IDerivedThing : IThing
{
}

// `IOther` is the interface that the required constraint of `requiredOrOptional` names.
interface IOther
{
    int other();
}

// `Both` satisfies the optional constraint `T : IThing` and the required constraint `T : IOther`.
struct Both : IThing, IOther
{
    int get() { return 1; }
    int other() { return 2; }
}

// `OnlyOther` satisfies the required constraint `T : IOther` and leaves the optional constraint
// `T : IThing` unsatisfied.
struct OnlyOther : IOther
{
    int other() { return 2; }
}

// `Derived` conforms to `IThing` through `IDerivedThing`.
struct Derived : IDerivedThing
{
    int get() { return 3; }
}

// `withOptional` and `withoutConstraint` are the same overload set apart from the optional
// constraint, so a call selects the same overload in both. Converting `bool` to `int` costs more
// than binding an unconstrained generic parameter, so that overload is the generic one.
int withOptional<T>(T x) where optional T : IThing { return 1; }
int withOptional(int x) { return 2; }

int withoutConstraint<T>(T x) { return 1; }
int withoutConstraint(int x) { return 2; }

// A candidate with a required constraint is more specific than a candidate that has only an
// optional constraint, whether or not the optional constraint is satisfied.
int requiredOrOptional<T>(T x) where optional T : IThing { return 1; }
int requiredOrOptional<T>(T x) where T : IOther { return 2; }

// The candidate with the required constraint is also selected when the optional constraint
// names a more derived interface.
int baseOrOptionalDerived<T>(T x) where T : IThing { return 1; }
int baseOrOptionalDerived<T>(T x) where optional T : IDerivedThing { return 2; }

// `main` prints, for each call, the number that the selected overload returns.
void main()
{
    Both both;
    OnlyOther onlyOther;
    Derived derived;

    // CHECK: withOptional(true) = 1
    printf("withOptional(true) = %d\n", withOptional(true));
    // CHECK: withoutConstraint(true) = 1
    printf("withoutConstraint(true) = %d\n", withoutConstraint(true));

    // CHECK: requiredOrOptional(both) = 2
    printf("requiredOrOptional(both) = %d\n", requiredOrOptional(both));
    // CHECK: requiredOrOptional(onlyOther) = 2
    printf("requiredOrOptional(onlyOther) = %d\n", requiredOrOptional(onlyOther));

    // CHECK: baseOrOptionalDerived(derived) = 1
    printf("baseOrOptionalDerived(derived) = %d\n", baseOrOptionalDerived(derived));
}
