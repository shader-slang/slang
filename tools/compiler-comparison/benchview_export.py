"""Stage compiler comparisons for the existing BenchView host collector; no network I/O."""
import argparse
from collections import Counter
import hashlib
import json
import math
from pathlib import Path
import re
import statistics
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'compile-perf'))
import benchview
from lib.buckets import tree_for
from comparison_report import contract
from runtime_quality import assess_pair
from machine_identity import machine_key


def numbers(values, name, *, positive=True):
    """Reject absent, nonfinite and boolean samples before exporting distributions."""
    if not isinstance(values, list) or not values or any(
        isinstance(v, bool) or not isinstance(v, (int, float)) or not math.isfinite(v)
        or (v <= 0 if positive else v < 0) for v in values
    ):
        raise ValueError(f'{name}: valid raw samples are required')
    return values


def compile_metrics(compiled, config):
    """Export independent cold/warm API and process/service intervals, never their sum."""
    metrics, identities = [], set()
    for mode in ('cold', 'warm'):
        samples = compiled[mode]['samples']
        if (len(samples) != config['rounds'] * config['compile_samples']
                or any(type(s.get('round')) is not int for s in samples)
                or Counter(s['round'] for s in samples) != Counter(
                    {r: config['compile_samples'] for r in range(config['rounds'])})):
            raise ValueError('Missing or unbalanced compile rounds')
        hashes = compiled[mode]['hashes']
        if len(hashes) != len(samples) or any(not re.fullmatch(r'[0-9a-f]{64}', h) for h in hashes):
            raise ValueError('Missing compiler output identities')
        identities.update(hashes)
        api = numbers([s['api_ms'] for s in samples], mode + ' API')
        command = numbers([s['command_ms'] for s in samples], mode + ' command/service')
        if any(c < a for c, a in zip(command, api)):
            raise ValueError('API interval exceeds command/service interval')
        if any(type(s.get('bytes')) is not int or s['bytes'] <= 0 or s.get('mode') for s in samples):
            raise ValueError('Lean samples require a valid output and no profiling mode')
        for key, name, values, boundary in (
            ('api', mode.title() + ' API', api,
             'Fresh process and compiler context' if mode == 'cold' else 'Resident context; fresh compile request'),
            ('command', 'Cold command' if mode == 'cold' else 'Warm service', command,
             'Process wall time, including API interval' if mode == 'cold' else 'Service round trip, including API interval'),
        ):
            item = benchview.metric(f'{key}.{mode}', name, 'ms', {'samples': values})
            item['metadata'] = {'boundary': boundary, 'instrumentation': 'none'}
            metrics.append(item)
    if len(identities) != 1:
        raise ValueError('Compiler outputs differ across cold/warm requests')
    return metrics


def profile_metric(profile):
    """Keep the profiled CLI total and its allocated stack separate from lean API time."""
    if not profile.get('ok'):
        raise ValueError('Slang CLI profiling failed')
    timers = profile['timers']
    for name, stats in timers.items():
        numbers(stats['samples'], name, positive=False)
    root = timers['compileInner']
    item = benchview.metric('cli.profile.compileinner', 'Slang CLI compileInner (profiled)', 'ms', root)
    item['metadata'] = {'boundary': 'Separately instrumented CLI compileInner; excludes global-session and process startup'}
    tree = tree_for({name: statistics.median(stats['samples']) for name, stats in timers.items()})
    try:
        item['breakdown'] = benchview.phase_breakdown(timers, tree)
        item['metadata']['allocation'] = 'compile-perf lib.buckets per sample; overlapping children scaled to parent; missing timers zero'
    except ValueError as error:
        item['metadata']['breakdownOmitted'] = str(error)
    return item


def source_artifact(value):
    """Inline small evidence; identify larger archived records without duplicating them.

    Metric distributions remain lossless. The digest covers canonical JSON of
    this evidence object, not the differently formatted results.json file.
    """
    text = benchview.encode(value).decode()
    if len(text.encode()) > 262144:
        text = benchview.encode(dict(storage='archived-results',
            sha256=hashlib.sha256(text.encode()).hexdigest(), bytes=len(text.encode()),
            encoding='benchview.encode canonical JSON',
            note='Full evidence is retained in the immutable comparison results.json; exceeds inline artifact limit')).decode()
    return {'id': 'source-record', 'name': 'Original comparison evidence', 'fileName': 'record.json',
            'mediaType': 'application/json', 'content': {'kind': 'inline-text', 'text': text}}


def observations(data, os_name):
    """Retain compile results when both GPU series must be withheld for poor repeatability."""
    config = data.get('config', {})
    expected = {(backend, case) for backend in config.get('backends', []) for case in config.get('cases', [])}
    seen, output = set(), []
    identity = ({'machine': machine_key(data['environment']), 'os': {'name': os_name}}
                if data.get('environment', {}).get('host') else None)
    for row in data['rows']:
        key = row['backend'], row['case']
        if key not in expected or key in seen:
            raise ValueError('Unexpected or duplicate comparison case')
        seen.add(key)
        reference = {'cuda': 'nvrtc', 'd3d12': 'dxc'}[row['backend']]
        if row['reference'] != reference:
            raise ValueError('Mismatched reference implementation')
        if not row.get('compile_valid', bool(row.get('compile'))):
            # Preserve the failed row as collection evidence, not comparable metrics.
            if data['complete']:
                raise ValueError('Complete attempt contains invalid compilation')
            continue
        if set(row['compile']) != {'slang', reference}:
            raise ValueError('Mismatched reference implementation')
        if set(row['runtime']) != {'slang', reference}:
            raise ValueError('Both runtime implementations are required')
        identities = {(s.get('rhi'), s.get('adapter'), s.get('timestamp_frequency'))
                      for rounds in row['runtime'].values() for s in rounds if isinstance(s, dict)}
        comparison = contract(data, row)
        quality = assess_pair(row['runtime'], config, row.get('batch', config.get('batch')))
        qualified = row.get('stable') is True and len(identities) == 1 and all(v['stable'] for v in quality.values())
        try:
            if len(identities) > 1:
                raise ValueError('Runtime implementations used different devices or harnesses')
            for rounds in row['runtime'].values():
                for sample in rounds:
                    numbers(sample['gpu_ms'], 'GPU runtime')
                    if sample.get('validated') is not True:
                        raise ValueError('GPU output validation missing')
                    if sample.get('compiler', '').lstrip('v') != data['compiler'].lstrip('v'):
                        raise ValueError('Runtime compiler identity mismatch')
            runtime_error = None
        except (ValueError, KeyError, TypeError, AttributeError) as error:
            qualified, runtime_error = False, str(error)
        evidence = source_artifact({'row': row, 'provenance': {k: v for k, v in data.items() if k != 'rows'}})
        for implementation in ('slang', reference):
            for family in ('compile', 'runtime'):
                metrics, metadata = [], {'comparisonContract': comparison,
                                         'observedAtBasis': 'Recorded collection start time'}
                status = 'passed'
                if family == 'compile':
                    metrics = compile_metrics(row['compile'][implementation], config)
                    if implementation == 'slang':
                        modules=row.get('modules',{})
                        if modules.get('valid'):
                            if (modules.get('target_sha256') != row['compile']['slang']['cold']['hashes'][0] or
                                    modules.get('target_sha256') != modules['consumer']['cold']['hashes'][0] or
                                    modules.get('artifact_sha256') != modules['build']['cold']['hashes'][0] or
                                    modules.get('compiler_sha256') != data['libraries']['slang'] or
                                    set(modules.get('controls',{})) != {'missing','corrupt'} or
                                    any(type(c.get('exit_code')) is not int or c['exit_code']!=1 or
                                        'error[' not in c.get('diagnostics','') for c in modules['controls'].values())):
                                raise ValueError('Module reuse lacks target identity or fallback controls')
                            for operation in ('build','consumer'):
                                for metric in compile_metrics(modules[operation],config):
                                    metric['id']='compile.module.'+operation+'.'+metric['id'].removeprefix('compile.')
                                    metric['name']='Module '+operation+' '+metric['name']
                                    metric['metadata']['operation']=('Library creation and serialization' if operation=='build' else 'Entry-point compile with precompiled library; library build excluded')
                                    metrics.append(metric)
                        try:
                            metrics.append(profile_metric(row['profile']))
                        except (ValueError, KeyError) as error:
                            metadata['profileOmitted'] = str(error)
                else:
                    metadata['runtimeQuality'] = quality
                    metadata['recordedStable'] = row.get('stable')
                    if qualified:
                        values = [v for sample in row['runtime'][implementation] for v in sample['gpu_ms']]
                        metrics = [{'id': 'runtime.gpu', 'name': 'GPU runtime per iteration', 'unit': 'ms',
                                    'direction': 'lower', 'distribution': {'samples': values}}]
                    else:
                        status = 'failed'
                        metadata['metricsOmitted'] = 'Both GPU series withheld; compile results remain available'
                # Both families belong to the same test. A test-level primary metric
                # would alternate between compile and runtime when observations merge.
                item = {'test': {'id': 'compiler-comparison/' + row['case'], 'name': row['case']},
                        'case': {'dimensions': {'backend': row['backend'], 'implementation': implementation,
                                                'contract': comparison, 'measurement': family}},
                        'observedAt': data['created'], 'status': status, 'environment': {'identity': identity},
                        'metrics': metrics, 'metadata': metadata, 'artifacts': [evidence]}
                if status == 'failed':
                    item['error'] = {'message': runtime_error or 'Runtime pair did not satisfy recorded and reassessed quality gates'}
                output.append(item)
    if data['complete'] and seen != expected:
        raise ValueError('A complete attempt is missing configured cases')
    if not data['complete']:
        # A collection failure can occur before hardware/contract identity exists for a case.
        # Report it separately instead of inventing a comparable runtime or compile series.
        output.append({'test': {'id': 'compiler-comparison/collection', 'name': 'Comparison collection'},
            'case': {'dimensions': {'measurement': 'collection'}}, 'observedAt': data['created'],
            'status': 'failed', **({'environment': {'identity': identity}} if identity else {}), 'metrics': [],
            'error': {'message': str(data.get('error') or 'Incomplete comparison attempt')[:4096]},
            'metadata': {'missingCases': [list(k) for k in sorted(expected - seen)],
                         'failedStages': [{k:r[k] for k in ('case','backend','errors') if k in r}
                                          for r in data['rows'] if r.get('errors')]},
            'artifacts': [source_artifact(data)]})
    return output


def submissions(data, os_name, execution, branch=None):
    """Build deterministic submission payloads from recorded measurement provenance."""
    benchview.timestamp(data['created'])
    if type(data.get('complete')) is not bool:
        raise ValueError('Recorded collection status is required')
    collection_only = not data['complete'] and not data['rows']
    revision = data.get('config', {}).get('slang_revision', '')
    valid_revision = isinstance(revision, str) and re.fullmatch(r'[0-9a-f]{40}', revision)
    if not valid_revision and not collection_only:
        raise ValueError('Recorded full Slang revision is required, including release backfills')
    if not isinstance(execution, str) or not execution:
        raise ValueError('Execution ID is required')
    if data['kind'] not in ('local', 'daily', 'release'):
        raise ValueError('Unknown comparison run kind')
    os_prefixes = ('Darwin-', 'macOS-') if os_name == 'Darwin' else (os_name + '-',)
    environment = data.get('environment', {})
    if (environment and (not environment.get('host') or not environment.get('os', '').startswith(os_prefixes))) or (not environment and not collection_only):
        raise ValueError('Measured host/OS provenance is missing or disagrees with --os')
    dimensions = {'kind': data['kind']}
    provenance_key = ('git:' + revision if valid_revision else
                      'collection-failure:' + hashlib.sha256(benchview.encode([data['created'], data['kind'], data['label'], execution])).hexdigest())
    run = {'key': provenance_key + '/suite:compiler-comparison/config:' + hashlib.sha256(benchview.encode(dimensions)).hexdigest(),
           'suite': {'id': 'compiler-comparison', 'name': 'Slang versus CUDA/HLSL'},
           'dimensions': dimensions, 'metadata': {'label': data['label']}}
    if valid_revision:
        run['vcs'] = {'repository': 'https://github.com/shader-slang/slang', 'revision': revision}
    else:
        run['metadata']['provenanceUnavailable'] = 'Compiler discovery failed; no measured revision recorded'
    if branch and valid_revision:
        run['vcs']['branch'] = branch
    if data['kind'] == 'release':
        if not re.fullmatch(r'v\d{4}\.\d+', data['label']) or (not collection_only and data['compiler'].lstrip('v') != data['label'][1:]):
            raise ValueError('Release label must match the measured main-release compiler')
        run['metadata']['release'] = {'label': data['label']}
    envelope = {'schemaVersion': 1, 'project': {'id': 'slang', 'name': 'Slang',
                'metadata': {'defaultBranch': 'master', 'breakdownTooltipMaxItems': 1}},
                'producer': {'name': 'slang-compiler-comparison', 'version': '1'}, 'run': run,
                'execution': {'id': execution, 'metadata': {k: v for k, v in data.items() if k != 'rows'}}}
    payloads, batch = [], []
    for item in observations(data, os_name):
        if batch and (len(batch) == 500 or len(benchview.encode(dict(envelope, observations=batch + [item]))) > 7 * 1024 * 1024):
            payloads.append(dict(envelope, observations=batch))
            batch = []
        batch.append(item)
    if batch:
        payloads.append(dict(envelope, observations=batch))
    for payload in payloads:
        payload['idempotencyKey'] = 'compiler-comparison:' + hashlib.sha256(benchview.encode(payload)).hexdigest()
    benchview.export_content(payloads)
    return payloads


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--results', required=True, type=Path)
    parser.add_argument('--os', required=True, help='Measured OS, not the exporting host')
    parser.add_argument('--execution-id', required=True)
    parser.add_argument('--branch', help='Measured checkout branch; omit for detached commits/tags')
    parser.add_argument('--output', required=True, type=Path, help='New staging JSON file; no ready marker is written')
    args = parser.parse_args()
    if args.output.exists():
        raise ValueError('Use a new staging path for each run/attempt to avoid publishing stale results')
    data = json.loads(args.results.read_text(encoding='utf-8-sig'))
    content = benchview.export_content(submissions(data, args.os, args.execution_id, args.branch))
    args.output.parent.mkdir(parents=True, exist_ok=True)
    benchview.write_atomic(args.output, content)
    print(args.output)


if __name__ == '__main__':
    try:
        main()
    except (ValueError, KeyError, TypeError, AttributeError, OSError) as error:
        print(f'Comparison BenchView export failed: {error}', file=sys.stderr)
        sys.exit(1)
