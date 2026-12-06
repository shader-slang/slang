// Helper module for cross-module-interface-default-initializer-2026.slang. It uses Slang 2026 and
// never constructs `Holder`, so the error for `helper`'s initializer comes from semantic checking.

//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK): -target hlsl

#language 2026

public interface IHelper
{
    int getVal();
}

public struct Holder
{
    public IHelper helper = {};
//CHECK:                    ^ cannot initialize an interface variable with defaults
//CHECK:                    ^ initializing an interface variable with defaults is not supported. Please provide a compatible initializer or leave the variable uninitialized
    public int value = 0;
}
