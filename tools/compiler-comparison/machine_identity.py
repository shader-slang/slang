"""Keep hardware identity stable across ephemeral CI guest names."""
import hashlib
import json


def validate(value):
    if (not isinstance(value, dict) or set(value) != {'cpu', 'gpu_uuid'} or
            any(not isinstance(v, str) or not v.strip() for v in value.values()) or
            not value['gpu_uuid'].startswith('GPU-') or len(value['gpu_uuid']) <= 4):
        raise ValueError('Invalid measurement hardware identity')
    return value


def environment_contract(environment):
    if 'measurement_identity' not in environment:
        return environment
    validate(environment['measurement_identity'])
    # Keep the observed guest name in raw provenance, but not in history grouping.
    return {key: value for key, value in environment.items() if key != 'host'}


def machine_key(environment):
    if 'measurement_identity' not in environment:
        return environment['host']
    identity = validate(environment['measurement_identity'])
    return 'compiler-comparison-' + hashlib.sha256(
        json.dumps(identity, sort_keys=True).encode()).hexdigest()[:20]
