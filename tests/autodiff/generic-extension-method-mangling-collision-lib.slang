//TEST_IGNORE_FILE:

// Two interfaces declare a same-named method, and a value-generic extension
// method with the same name and signature is defined over each. The two
// extension generics differ only in their constraints, so synthesized
// declarations derived from a substituted reference to them (for example
// autodiff's `fwd_diff`/`bwd_diff` helpers) are only distinct if the
// constraints are part of the mangled name.

module "generic-extension-method-mangling-collision-lib";

public interface IA { [Differentiable] public float load(); }
public interface IB { [Differentiable] public float load(); }

public extension<T : IA> T { [Differentiable] public float get<let N : int>() { return this.load(); } }
public extension<T : IB> T { [Differentiable] public float get<let N : int>() { return this.load(); } }

public struct S : IA { [Differentiable] public float load() { return 1.0; } }
