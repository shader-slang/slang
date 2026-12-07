"""Keep hardware identity stable across ephemeral CI guest names."""
import hashlib
import json


def validate(value):
    """Return {cpu: nonempty str, gpu_uuid: 'GPU-...'} or raise ValueError."""
    if (not isinstance(value, dict) or set(value) != {'cpu', 'gpu_uuid'} or
            any(not isinstance(v, str) or not v.strip() for v in value.values()) or
            not value['gpu_uuid'].startswith('GPU-') or len(value['gpu_uuid']) <= 4):
        raise ValueError('Invalid measurement hardware identity')
    return value


def environment_contract(environment):
    """Return grouping provenance, omitting host only with measurement_identity.

    Validate that identity (ValueError on malformed input). Legacy environments
    are returned unchanged, including host; the input is never modified.
    """
    if 'measurement_identity' not in environment:
        return environment
    validate(environment['measurement_identity'])
    # Keep the observed guest name in raw provenance, but not in history grouping.
    return {key: value for key, value in environment.items() if key != 'host'}


def machine_key(environment):
    """Hash validated CPU/GPU identity, or return the legacy required host.

    Guest-name independence requires measurement_identity; invalid identities
    raise ValueError rather than falling back to a potentially different host.
    """
    if 'measurement_identity' not in environment:
        return environment['host']
    identity = validate(environment['measurement_identity'])
    return 'compiler-comparison-' + hashlib.sha256(
        json.dumps(identity, sort_keys=True).encode()).hexdigest()[:20]
