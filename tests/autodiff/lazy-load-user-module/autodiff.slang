// A regular user module named autodiff must remain importable independently
// of the compiler's private derivative supplement.
public float userIdentity(float value)
{
    return value + 1.0;
}
