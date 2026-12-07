"""Verify comparison boundaries, quality withholding and host-collector staging."""
import copy
import io
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

import benchview_export as exporter
import benchview


class ComparisonBenchViewTests(unittest.TestCase):
    def fixture(self):
        compiled = {}
        for impl in ('slang', 'nvrtc'):
            compiled[impl] = {}
            for mode in ('cold', 'warm'):
                samples = [dict(round=r, api_ms=2 if mode == 'cold' else 1,
                                command_ms=3 if mode == 'cold' else 1.1, bytes=16)
                           for r in range(2) for _ in range(3)]
                compiled[impl][mode] = dict(samples=samples, hashes=['d' * 64] * 6)
        runtime = {impl: [dict(gpu_ms=[1, 1, 1], rhi='pinned', adapter='GPU',
                              timestamp_frequency=1000, validated=True, compiler='2026.23')
                          for _ in range(2)] for impl in compiled}
        row = dict(case='loops_8', backend='cuda', reference='nvrtc', compile=compiled,
                   runtime=runtime, stable=True, batch=32,
                   profile=dict(ok=True, timer_schema='detailed', timers={
                       'compileInner': {'samples': [10, 12]},
                       'frontEndExecute': {'samples': [6, 8]},
                       'generateOutput': {'samples': [7, 9]}}))
        return dict(schema_version=2, complete=True, kind='daily', label='2026-12-01',
                    created='2026-12-01T05:00:00+00:00', compiler='2026.23',
                    environment=dict(host='host', os='Windows-11-build', driver='pinned'),
                    harness={'source': 'h'}, sources={'shaders/loops_8/main.slang': 's'},
                    libraries=dict(slang='a', nvrtc='b'), cache_policy={'requested': 'disabled'},
                    config=dict(slang_revision='a' * 40, cases=['loops_8'], backends=['cuda'],
                                arch='89', elements=32, compile_samples=3, runtime_samples=3,
                                profile_samples=2, rounds=2, max_mad=.05, min_batch_ms=20,
                                max_round_spread=.05), rows=[row])

    def convert(self, data=None):
        return exporter.submissions(data or self.fixture(), 'Windows', 'job-1')

    def test_module_operations_do_not_replace_full_source_metrics(self):
        data=self.fixture(); row=data['rows'][0]
        row['modules']=dict(valid=True,target_sha256='d'*64,artifact_sha256='d'*64,compiler_sha256='a',
                            controls={n:dict(exit_code=1,diagnostics='error[E00001]: cannot load library') for n in ('missing','corrupt')},
                            build=copy.deepcopy(row['compile']['slang']),consumer=copy.deepcopy(row['compile']['slang']))
        observations=self.convert(data)[0]['observations']
        metrics={m['id']:m for m in observations[0]['metrics']}
        self.assertIn('compile.api.cold',metrics)
        self.assertIn('compile.module.build.api.cold',metrics)
        self.assertIn('compile.module.consumer.api.warm',metrics)
        self.assertFalse(any('module.' in m['id'] for m in observations[2]['metrics']))
        row['modules']['target_sha256']='e'*64
        with self.assertRaises(ValueError): self.convert(data)

    def test_guest_names_do_not_change_hardware_series(self):
        data = self.fixture()
        data['environment']['measurement_identity'] = dict(cpu='Windows-test-14cpu', gpu_uuid='GPU-a')
        original = self.convert(data)[0]['observations'][0]
        data['environment']['host'] = 'another-guest'
        renamed = self.convert(data)[0]['observations'][0]
        self.assertEqual(original['environment'], renamed['environment'])
        self.assertEqual(original['case']['dimensions']['contract'], renamed['case']['dimensions']['contract'])
        data['environment']['measurement_identity']['gpu_uuid'] = 'GPU-b'
        changed = self.convert(data)[0]['observations'][0]
        self.assertNotEqual(original['environment'], changed['environment'])
        self.assertNotEqual(original['case']['dimensions']['contract'], changed['case']['dimensions']['contract'])

    def test_determinism_boundaries_and_separate_phase_stack(self):
        data = self.fixture()
        original = copy.deepcopy(data)
        payload = self.convert(data)[0]
        self.assertEqual(self.convert(data)[0], payload)
        self.assertEqual(data, original)
        self.assertEqual(payload['run']['suite']['id'], 'compiler-comparison')
        self.assertEqual(len(payload['observations']), 4)
        self.assertTrue(all(o['test'] == payload['observations'][0]['test']
                            for o in payload['observations']))
        self.assertNotIn('primaryMetric', payload['observations'][0]['test'].get('metadata', {}))
        compile_row = payload['observations'][0]
        metrics = {m['id']: m for m in compile_row['metrics']}
        self.assertEqual(metrics['compile.api.cold']['distribution']['samples'], [2] * 6)
        self.assertEqual(metrics['compile.command.cold']['distribution']['samples'], [3] * 6)
        self.assertEqual(metrics['compile.command.warm']['name'], 'Warm service')
        self.assertNotIn('breakdown', metrics['compile.api.warm'])
        profile = metrics['compile.cli.profile.compileinner']
        for i, total in enumerate(profile['distribution']['samples']):
            self.assertAlmostEqual(sum(c['distribution']['samples'][i]
                                       for c in profile['breakdown']['components']), total)
        self.assertEqual(json.loads(compile_row['artifacts'][0]['content']['text'])['row'], data['rows'][0])

    def test_measured_branch_is_preserved_and_detached_branch_is_not_invented(self):
        data = self.fixture()
        original = copy.deepcopy(data)
        self.assertNotIn('branch', self.convert(data)[0]['run']['vcs'])
        payload = exporter.submissions(data, 'Windows', 'job-1', 'master')[0]
        self.assertEqual(payload['run']['vcs']['branch'], 'master')
        self.assertEqual(payload['run']['vcs']['revision'], data['config']['slang_revision'])
        self.assertEqual(data, original)

    def test_unstable_pair_withholds_both_gpu_series_only(self):
        data = self.fixture()
        data['rows'][0]['runtime']['slang'][1]['gpu_ms'] = [1.2] * 3
        observations = self.convert(data)[0]['observations']
        for item in observations:
            if item['case']['dimensions']['measurement'] == 'runtime':
                self.assertEqual(item['status'], 'failed')
                self.assertEqual(item['metrics'], [])
            else:
                self.assertEqual(item['status'], 'passed')
                self.assertTrue(item['metrics'])
        data = self.fixture()
        data['rows'][0]['stable'] = False
        self.assertEqual(self.convert(data)[0]['observations'][1]['status'], 'failed')

    def test_boolean_runtime_is_withheld_but_compile_is_retained(self):
        data = self.fixture()
        data['rows'][0]['runtime']['slang'][0]['gpu_ms'] = [True] * 3
        observations = self.convert(data)[0]['observations']
        self.assertEqual([o['status'] for o in observations], ['passed', 'failed', 'passed', 'failed'])

    def test_unaligned_profile_omits_breakdown_not_lean_results(self):
        data = self.fixture()
        data['rows'][0]['profile']['timers']['frontEndExecute']['samples'] = [6]
        metrics = self.convert(data)[0]['observations'][0]['metrics']
        self.assertEqual(len(metrics), 5)
        self.assertNotIn('breakdown', metrics[-1])
        self.assertIn('breakdownOmitted', metrics[-1]['metadata'])

    def test_contract_and_run_kinds_remain_separate(self):
        daily = self.convert()[0]
        data = self.fixture()
        data['kind'], data['label'] = 'release', 'v2026.23'
        release = self.convert(data)[0]
        self.assertNotEqual(daily['run']['key'], release['run']['key'])
        self.assertEqual(release['run']['metadata']['release'], {'label': 'v2026.23'})
        data['cache_policy'] = {'requested': 'legacy/default-or-unrecorded'}
        changed = self.convert(data)[0]
        self.assertNotEqual(release['observations'][0]['case'], changed['observations'][0]['case'])
        data['config'].pop('slang_revision')
        with self.assertRaisesRegex(ValueError, 'revision'):
            self.convert(data)

    def test_provenance_sample_and_duplicate_errors_are_rejected(self):
        mutations = [lambda d: d.update(created='yesterday'),
                     lambda d: d['environment'].update(os='Linux-kernel'),
                     lambda d: d['rows'].append(copy.deepcopy(d['rows'][0])),
                     lambda d: d['rows'][0]['compile']['slang']['cold']['samples'][0].update(api_ms=True),
                     lambda d: d['rows'][0]['compile']['slang']['cold']['samples'][0].update(command_ms=1),
                     lambda d: d['rows'][0]['compile']['slang']['cold']['samples'][0].update(round=1)]
        for mutate in mutations:
            with self.subTest(mutation=mutate):
                data = self.fixture()
                mutate(data)
                with self.assertRaises(ValueError):
                    self.convert(data)

    def test_partial_attempt_keeps_completed_rows_and_reports_missing_cases(self):
        data = self.fixture()
        data['config']['cases'].append('material_8')
        with self.assertRaisesRegex(ValueError, 'missing'):
            self.convert(data)
        data.update(complete=False, error='Compiler process failed')
        observations = self.convert(data)[0]['observations']
        self.assertEqual(len(observations), 5)
        self.assertEqual(observations[-1]['status'], 'failed')
        self.assertEqual(observations[-1]['metadata']['missingCases'], [['cuda', 'material_8']])
        self.assertEqual(observations[-1]['metrics'], [])

    def test_staging_has_no_ready_marker_and_cannot_reuse_stale_path(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            source, staged = root / 'results.json', root / 'staging' / 'comparison.json'
            source.write_text(json.dumps(self.fixture()), encoding='utf-8')
            argv = ['benchview_export.py', '--results', str(source), '--os', 'Windows',
                    '--execution-id', 'job-1', '--output', str(staged)]
            with patch('sys.argv', argv), patch('sys.stdout', new=io.StringIO()):
                exporter.main()
            self.assertTrue(staged.exists())
            self.assertFalse((staged.parent / 'submissions.ready').exists())
            with patch('sys.argv', argv), self.assertRaisesRegex(ValueError, 'new staging'):
                exporter.main()

    def test_merge_precedes_ready_and_invalid_or_large_extras_keep_compile_results(self):
        base = benchview.submissions([dict(workload='example', mode='cli', size=1, ok=True,
            timers={'compileInner': {'samples': [10]}})], {'commit': 'a' * 40, 'runner': 'host'},
            'Windows', '2026-12-01T05:00:00Z', 'compile-job')
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            staged = root / 'comparison.json'
            staged.write_bytes(benchview.export_content(self.convert()))
            extra = benchview.comparison_exports([staged], base)
            self.assertEqual(len(extra), 1)
            output = root / 'final'
            benchview.export(base + extra, output)
            combined = json.loads((output / 'submissions.json').read_text())
            self.assertEqual(len(combined['submissions']), 2)
            self.assertTrue((output / 'submissions.ready').exists())
            with patch('sys.stderr', new=io.StringIO()):
                self.assertEqual(benchview.comparison_exports([staged], base * 64), [])
                self.assertEqual(len(benchview.comparison_exports([staged, staged], base)), 1)
                staged.write_text('{}')
                self.assertEqual(benchview.comparison_exports([staged], base), [])
            self.assertTrue(staged.exists())

    def test_large_evidence_has_a_descriptor_without_losing_metrics(self):
        data = self.fixture()
        data['extra'] = 'x' * 262144
        observations = self.convert(data)[0]['observations']
        evidence = json.loads(observations[0]['artifacts'][0]['content']['text'])
        self.assertEqual(evidence['storage'], 'archived-results')
        self.assertGreater(evidence['bytes'], 262144)
        self.assertEqual(len(evidence['sha256']), 64)
        self.assertEqual(observations[0]['metrics'][0]['distribution']['samples'], [2] * 6)

    def test_existing_exporter_cli_merges_comparisons_before_readiness(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            staged, results, meta = (root / name for name in ('comparison.json', 'results.json', 'meta.json'))
            staged.write_bytes(benchview.export_content(self.convert()))
            results.write_text(json.dumps([dict(workload='example', mode='cli', size=1, ok=True,
                timers={'compileInner': {'samples': [10]}})]), encoding='utf-8')
            meta.write_text(json.dumps(dict(commit='a' * 40, runner='host')), encoding='utf-8')
            output = root / 'final'
            command = [sys.executable, benchview.__file__, '--results', str(results),
                '--meta', str(meta), '--os', 'Windows', '--observed-at', '2026-12-01T05:00:00Z',
                '--execution-id', 'compile-job', '--comparison-export', str(staged), '--output', str(output)]
            process = subprocess.run(command, capture_output=True, text=True, timeout=30)
            self.assertEqual(process.returncode, 0, process.stdout + process.stderr)
            merged = json.loads((output / 'submissions.json').read_text())
            self.assertEqual(len(merged['submissions']), 2)
            self.assertEqual(merged['submissions'][1], self.convert()[0])
            self.assertTrue((output / 'submissions.ready').exists())


if __name__ == '__main__':
    unittest.main()
