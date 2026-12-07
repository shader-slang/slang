"""Assess GPU repeatability within batches and across fresh-process rounds."""
import math
import statistics


DEFAULT_MAX_ROUND_SPREAD = 0.05


def assess(rounds, batch, *, round_count, samples, max_mad, min_batch_ms,
           max_round_spread=DEFAULT_MAX_ROUND_SPREAD):
    """Reject timing clusters that a pooled median absolute deviation can hide.

    Each round is a fresh process. For example, round medians of 45, 45 and
    48 microseconds have zero pooled MAD but differ by 6.7%. Report that spread
    separately; a stable majority must not hide a different process-level result.
    """
    result = dict(stable=False, reasons=[], round_medians_ms=[], round_relative_mads=[],
                  pooled_relative_mad=None, relative_round_spread=None,
                  shortest_batch_ms=None)
    if len(rounds) != round_count or round_count < 2:
        result['reasons'].append('Missing runtime rounds')
    values = [r.get('gpu_ms', []) if isinstance(r, dict) else None for r in rounds]
    if not values or any(not isinstance(v, list) or len(v) != samples or not v or any(
            type(x) not in (int, float) or not math.isfinite(x) or x <= 0 for x in v)
            for v in values):
        result['reasons'].append('Missing or invalid GPU samples')
        return result
    medians = [statistics.median(v) for v in values]
    mads = [statistics.median(abs(x-m) for x in v)/m for v,m in zip(values,medians)]
    pooled = [x for v in values for x in v]
    center = statistics.median(pooled)
    pooled_mad = statistics.median(abs(x-center) for x in pooled)/center
    spread = (max(medians)-min(medians))/statistics.median(medians)
    shortest = min(medians)*batch
    result.update(round_medians_ms=medians, round_relative_mads=mads,
                  pooled_relative_mad=pooled_mad, relative_round_spread=spread,
                  shortest_batch_ms=shortest)
    if pooled_mad > max_mad:
        result['reasons'].append('Pooled GPU variation')
    if max(mads) > max_mad:
        result['reasons'].append('Within-round GPU variation')
    if spread > max_round_spread:
        result['reasons'].append('Between-round GPU variation')
    if shortest < min_batch_ms:
        result['reasons'].append('Runtime batch too short')
    result['stable'] = not result['reasons']
    return result


def assess_pair(runtime, config, batch):
    """Use the same quality policy for collection and historical report rendering."""
    return {impl:assess(rounds, batch, round_count=config['rounds'],
                       samples=config['runtime_samples'], max_mad=config['max_mad'],
                       min_batch_ms=config['min_batch_ms'],
                       max_round_spread=config.get('max_round_spread',DEFAULT_MAX_ROUND_SPREAD))
            for impl,rounds in runtime.items()}
