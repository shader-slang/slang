"""Preserve useful evidence when later comparison stages fail."""
from contextlib import ExitStack
import copy
import hashlib
import io
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

import benchview
import benchview_export as exporter
import comparison_report as report
import measure
from runtime_quality import assess_pair
import suite
import test_benchview_export


def fixture():
    data = test_benchview_export.ComparisonBenchViewTests().fixture()
    for mode in data['rows'][0]['compile'].values():
        for item in mode.values():
            item['timers'] = {key:measure.summary([s[key] for s in item['samples']])
                              for key in ('api_ms', 'command_ms')}
    for value in data['rows'][0]['profile']['timers'].values():
        value['median'] = measure.summary(value['samples'])['median']
    return data


class FailureTests(unittest.TestCase):
    def test_checkpoint_retries_windows_sharing_but_preserves_permanent_failure(self):
        with tempfile.TemporaryDirectory() as directory:
            target = Path(directory)/'results.json'
            suite.write(target, {'old': True})
            replace = Path.replace
            attempts = []
            locked = PermissionError('Reader denies replacement')
            locked.winerror = 32

            def transient(source, destination):
                attempts.append(source)
                if len(attempts) == 1:
                    raise locked
                return replace(source, destination)

            with patch.object(Path, 'replace', transient), patch.object(suite.time, 'sleep'):
                suite.write(target, {'new': True})
            self.assertEqual(len(attempts), 2)
            self.assertEqual(json.loads(target.read_text()), {'new': True})
            with patch.object(Path, 'replace', side_effect=locked) as mocked, patch.object(suite.time, 'sleep'):
                with self.assertRaises(PermissionError):
                    suite.write(target, {'failed': True})
            self.assertEqual(mocked.call_count, 21)
            self.assertEqual(json.loads(target.read_text()), {'new': True})
            self.assertEqual(json.loads(target.with_suffix('.tmp').read_text()), {'failed': True})

    def test_bad_runtime_arrays_are_withheld_in_report_and_export(self):
        for bad in (None, True, 2, '123', {}, [True] * 3, [], [1, 2]):
            with self.subTest(value=bad), tempfile.TemporaryDirectory() as directory:
                data = fixture()
                row = data['rows'][0]
                row['runtime']['slang'][0]['gpu_ms'] = bad
                self.assertFalse(assess_pair(row['runtime'], data['config'], 32)['slang']['stable'])
                observations = exporter.submissions(data, 'Windows', 'fixture')[0]['observations']
                self.assertEqual([o['status'] for o in observations], ['passed','failed','passed','failed'])
                suite.write(Path(directory)/'compiler-comparison/daily/2026-12-01/a/results.json', data)
                report.render(directory)
                page = (Path(directory)/'compiler-comparison/loops_8-cuda.html').read_text(encoding='utf-8')
                self.assertIn('Lean compilation', page)
                self.assertIn('No qualified measurements', page)
        data = fixture()
        self.assertTrue(all(v['stable'] for v in assess_pair(data['rows'][0]['runtime'], data['config'], 32).values()))

    def test_runtime_identity_mismatch_retains_compile(self):
        data = fixture()
        data['rows'][0]['runtime']['nvrtc'][0]['adapter'] = 'another device'
        observations = exporter.submissions(data, 'Windows', 'fixture')[0]['observations']
        self.assertEqual([o['status'] for o in observations], ['passed','failed','passed','failed'])

    def test_large_accepted_sample_counts_preserve_every_metric_sample(self):
        for count, rounds in ((1000, 2), (1000, 20)):
            data = fixture()
            data['config'].update(compile_samples=count, rounds=rounds)
            for implementation in data['rows'][0]['compile'].values():
                for mode in implementation.values():
                    prototype = mode['samples'][0]
                    mode['samples'] = [dict(prototype, round=r) for r in range(rounds) for _ in range(count)]
                    mode['hashes'] = ['d' * 64] * (count * rounds)
            observations = exporter.submissions(data, 'Windows', 'fixture')[0]['observations']
            metrics = observations[0]['metrics']
            self.assertEqual(len(metrics[0]['distribution']['samples']), count * rounds)
            artifact = json.loads(observations[0]['artifacts'][0]['content']['text'])
            evidence = {'row':data['rows'][0], 'provenance':{k:v for k,v in data.items() if k != 'rows'}}
            self.assertEqual(artifact['sha256'], hashlib.sha256(benchview.encode(evidence)).hexdigest())
            self.assertEqual(artifact['bytes'], len(benchview.encode(evidence)))

    def test_preflight_failure_exports_without_inventing_provenance(self):
        data = dict(complete=False, kind='release', label='v2026.23', compiler='unavailable',
                    rows=[], created='2026-12-07T12:00:00Z', error='Missing compiler')
        payload = exporter.submissions(data, 'Windows', 'fixture')[0]
        self.assertNotIn('vcs', payload['run'])
        self.assertNotIn('environment', payload['observations'][0])
        self.assertEqual(payload['observations'][0]['error']['message'], 'Missing compiler')
        self.assertEqual(payload['observations'][0]['metrics'], [])
        data['complete'] = True
        with self.assertRaisesRegex(ValueError, 'revision'):
            exporter.submissions(data, 'Windows', 'fixture')

    def test_real_missing_compiler_retains_available_configuration(self):
        with tempfile.TemporaryDirectory() as directory:
            settings = dict(suite.DEFAULTS, slang_root=directory, dxc='missing', nvrtc='missing',
                            driver_id='driver', slang_revision='a'*40)
            with self.assertRaises(FileNotFoundError):
                suite.collect(settings, directory, 'release', 'v2026.23')
            data = json.loads(next(Path(directory).rglob('results.json')).read_text())
            self.assertEqual(data['config'], settings)
            self.assertTrue(data['environment']['host'])
            payload = exporter.submissions(data, data['environment']['os'].split('-')[0], 'fixture')[0]
            self.assertEqual(payload['observations'][0]['status'], 'failed')

    def test_cleanup_reaps_both_workers_and_preserves_sampling_error(self):
        workers = []
        with tempfile.TemporaryDirectory() as directory:
            # One invalid worker and one healthy resident worker; real pipes/processes.
            cleanup_log = io.StringIO()
            with patch('sys.stderr', cleanup_log), self.assertRaises(json.JSONDecodeError):
                with ExitStack() as stack:
                    for i, response in enumerate(('not-json', '{"api_ms":1,"bytes":1}')):
                        code = 'import sys\nfor line in sys.stdin:\n print('+repr(response)+',flush=True)'
                        service = stack.enter_context(measure.Service(
                            [sys.executable, '-u', '-c', code], os.environ, Path(directory)/f'{i}.log'))
                        workers.append(service)
                    workers[1].sample()
                    workers[0].sample()
            self.assertIn('Service cleanup also failed', cleanup_log.getvalue())
            for worker in workers:
                self.assertIsNotNone(worker.process.poll())
                self.assertTrue(worker.log.closed)
                self.assertTrue(worker.process.stdout.closed)
                self.assertTrue(worker.process.stdin.closed)

    def test_cleanup_error_without_sampling_error_still_fails(self):
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(RuntimeError, 'service failed'):
                with measure.Service([sys.executable, '-c', 'raise SystemExit(3)'],
                                     os.environ, Path(directory)/'exit.log'):
                    pass

    def test_later_stage_failures_checkpoint_compile_and_continue_cases(self):
        for failed in ('runtime', 'profile', 'lifecycle', 'reference_lifecycle', 'modules', 'module_profiles'):
            with self.subTest(stage=failed), tempfile.TemporaryDirectory() as directory:
                root = Path(directory)
                first_case = 'material_32' if failed in ('modules','module_profiles') else 'loops_8'
                data = fixture()
                compiled = data['rows'][0]['compile']
                compiled['dxc'] = compiled.pop('nvrtc')
                settings = dict(suite.DEFAULTS, slang_root=str(root), dxc='dxc', nvrtc='nvrtc',
                    compile_driver='compile', runtime_driver='runtime', profile_driver='profile',
                    cases=[first_case, 'loops_32'], backends=['d3d12'], driver_id='driver',
                    slang_revision='a'*40, compile_samples=3, runtime_samples=3, rounds=2)
                normal = dict(gpu_ms=[1,1,1], rhi='pinned', adapter='GPU', timestamp_frequency=1000,
                    compiler='2026.23', validated=True, runtime_policy=suite.RUNTIME_POLICY,
                    conditioning_gpu_ms=1001, conditioning_batches=10)

                def runtime(command, **kwargs):
                    # Check compile samples are on disk before the first GPU stage.
                    saved = json.loads(next(root.rglob('results.json')).read_text())
                    self.assertTrue(saved['rows'][-1]['compile_valid'])
                    sample = dict(normal)
                    if failed == 'runtime' and command[2] == first_case:
                        sample.update(conditioning_gpu_ms=500, conditioning_batches=10000, gpu_ms=[])
                    return subprocess.CompletedProcess(command, 0, json.dumps(sample), '')

                def profile(*args):
                    if failed == 'profile' and args[3].name == first_case:
                        return dict(ok=False, error='profile failed')
                    return copy.deepcopy(data['rows'][0]['profile'])

                def lifecycle(*args, **kwargs):
                    key = 'lifecycle' if kwargs['kind']=='slang' else 'reference_lifecycle'
                    if key == failed and args[4].name == first_case:
                        raise RuntimeError(key+' failed')
                    return {mode:[dict(api_ms=1, phases_ms={'code_generation':1})] for mode in ('cold','warm')}

                def modules(*args):
                    if failed == 'modules': raise RuntimeError('Invalid binary module')
                    return dict(valid=True,target_sha256='d'*64,artifact_sha256='d'*64,compiler_sha256='a'*64,
                        controls={n:dict(exit_code=1,diagnostics='error[E00001]: cannot load library') for n in ('missing','corrupt')},
                        build=copy.deepcopy(compiled['slang']),consumer=copy.deepcopy(compiled['slang']))

                with patch.object(suite.subprocess, 'check_output', return_value='2026.23'), \
                     patch.object(suite, 'digest', return_value='a'*64), \
                     patch.object(suite, 'compile_pair', return_value=compiled), \
                     patch.object(suite.subprocess, 'run', side_effect=runtime), \
                     patch.object(suite, 'profile_cli', side_effect=profile), \
                     patch.object(suite, 'lifecycle', side_effect=lifecycle), \
                     patch.object(suite.module_measure, 'collect', side_effect=modules), \
                     patch.object(suite.module_measure, 'profile', side_effect=RuntimeError('Module profile failed')):
                    with self.assertRaises(RuntimeError):
                        suite.collect(settings, root, 'daily', '2026-12-01')
                saved = json.loads(next(root.rglob('results.json')).read_text())
                self.assertEqual(len(saved['rows']), 2)
                first, second = saved['rows']
                self.assertEqual(first['compile'], compiled)
                self.assertIn(failed, first['errors'])
                self.assertFalse(second['errors'])
                self.assertTrue(second['stable'])
                if failed == 'runtime':
                    self.assertEqual(first['runtime']['slang'][0]['conditioning_gpu_ms'], 500)
                    self.assertFalse(first['stable'])
                if failed == 'module_profiles':
                    self.assertTrue(first['modules']['valid'])
                    self.assertEqual(first['modules']['build'],compiled['slang'])
                observations = exporter.submissions(saved, saved['environment']['os'].split('-')[0], 'fixture')[0]['observations']
                self.assertEqual(len([o for o in observations if o['status']=='passed' and o['case']['dimensions']['measurement']=='compile']), 4)
                report.render(root)
                page = (root/f'compiler-comparison/{first_case}-d3d12.html').read_text(encoding='utf-8')
                self.assertIn('Lean compilation', page)
                self.assertIn('failed stages', page)


if __name__ == '__main__':
    unittest.main()
