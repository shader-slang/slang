"""Archive, comparison-contract, failure and profiling boundary regression tests."""
import copy
import json
import os
from pathlib import Path
import tempfile
import sys
import unittest
from unittest.mock import patch

import suite
import comparison_report as report
from measure import summary, validate_record


class SuiteTests(unittest.TestCase):
    def test_compiler_policy_does_not_mutate_runtime_or_parent(self):
        runtime = dict(PATH='test', CUDA_CACHE_DISABLE='0')
        compiler = suite.compiler_environment(runtime)
        self.assertEqual(compiler['CUDA_CACHE_DISABLE'], '1')
        self.assertEqual(runtime['CUDA_CACHE_DISABLE'], '0')
        with tempfile.TemporaryDirectory() as directory:
            result = suite.subprocess.check_output(
                [sys.executable, '-c', 'import os; print(os.environ["CUDA_CACHE_DISABLE"])'],
                env=dict(os.environ, **compiler), text=True)
        self.assertEqual(result.strip(), '1')

    def test_cli_profile_receives_compiler_environment(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            env = suite.compiler_environment(dict(os.environ))
            def child(command, **kwargs):
                self.assertEqual(kwargs['env']['CUDA_CACHE_DISABLE'], '1')
                self.assertEqual(Path(command[1]).name, 'profile_worker.py')
                Path(command[3]).write_text('{"ok": true}')
                return suite.subprocess.CompletedProcess(command, 0, '', '')
            with patch.object(suite.subprocess, 'run', side_effect=child):
                self.assertTrue(suite.profile_cli('slangc', {}, 3, root, env)['ok'])

    def test_legacy_and_disabled_cache_histories_are_separate(self):
        data, row = self.fixture()
        legacy = report.contract(data, row)
        data.update(schema_version=2, cache_policy=suite.cache_contract(
            {'CUDA_CACHE_DISABLE': '1'}, {}))
        self.assertNotEqual(legacy, report.contract(data, row))
        with tempfile.TemporaryDirectory() as directory:
            suite.write(Path(directory)/'compiler-comparison/daily/2026-12-01/new/results.json', data)
            report.render(directory)
            page = (Path(directory)/'compiler-comparison/loops_8.html').read_text(encoding='utf-8')
            self.assertIn('Compiler cache policy: disabled', page)
            self.assertIn('<svg', page)

    def fixture(self):
        timing = {k:summary([1,1,1]) for k in ('api_ms','command_ms')}
        compiled = {impl:{mode:dict(timers=timing) for mode in ('cold','warm')} for impl in ('slang','nvrtc')}
        runtime = {impl:[dict(rhi='pinned',adapter='GPU',timestamp_frequency=1000)] for impl in compiled}
        row = dict(case='loops_8',backend='cuda',reference='nvrtc',compile=compiled,runtime=runtime,
                   batch=256,runtime_summary={impl:summary([1,1,1]) for impl in compiled},stable=True,
                   profile=dict(timer_schema='detailed',timers=dict(compileInner=dict(median=100),frontEndExecute=dict(median=20))),
                   lifecycle={mode:[dict(phases_ms=dict(dll_load=80,other=20),api_ms=100)] for mode in ('cold','warm')})
        data = dict(schema_version=1,complete=True,kind='daily',label='2026-12-01',created='2026-12-01',compiler='2026.19',
                    environment=dict(host='host',driver='driver'),harness=dict(source='hash'),
                    sources={'shaders/loops_8/main.slang':'a'},libraries=dict(slang='a',nvrtc='b'),
                    config=copy.deepcopy(suite.DEFAULTS),rows=[row])
        return data,row

    def test_shader_edit_and_reference_change_split_history_but_slang_version_does_not(self):
        data,row = self.fixture(); before=report.contract(data,row)
        data['compiler']='2026.20';data['libraries']['slang']='different'
        self.assertEqual(before,report.contract(data,row))
        data['sources']['shaders/loops_8/main.slang']='changed'
        self.assertNotEqual(before,report.contract(data,row))
        data['sources']={'shaders\\loops_8\\main.slang':'changed'}
        self.assertNotEqual(before,report.contract(data,row))
        data,row=self.fixture();data['libraries']['nvrtc']='new reference'
        self.assertNotEqual(before,report.contract(data,row))

    def test_lean_driver_rejects_profile_protocol(self):
        record=dict(api_ms=1,bytes=1,mode='compiler_lifecycle')
        with self.assertRaises(ValueError): validate_record(record)
        self.assertEqual(validate_record(record,profiling=True),record)

    def test_labels_reject_path_escape_and_patch_release(self):
        for kind,label in [('local','../escape'),('release','v2026.18.1'),('daily','2026-13-01')]:
            with self.assertRaises(ValueError): suite.label_check(kind,label)

    def test_missing_compiler_is_archived_as_failure(self):
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaises(FileNotFoundError):
                suite.collect(dict(slang_root=directory,dxc='missing',nvrtc='missing'), directory,'release','v2026.19')
            path=next(Path(directory).glob('compiler-comparison/release/*/*/results.json'))
            data=json.loads(path.read_text());self.assertFalse(data['complete']);self.assertIn('error',data)

    def test_report_does_not_hide_failed_latest_attempt(self):
        with tempfile.TemporaryDirectory() as directory:
            root=Path(directory);data,_=self.fixture()
            suite.write(root/'compiler-comparison/daily/2026-12-01/first/results.json',data)
            report.render(root)
            self.assertIn('<svg',(root/'compiler-comparison/loops_8.html').read_text(encoding='utf-8'))
            data.update(complete=False,created='2026-12-02',error='failure')
            suite.write(root/'compiler-comparison/daily/2026-12-01/second/results.json',data)
            report.render(root)
            self.assertNotIn('<svg',(root/'compiler-comparison/loops_8.html').read_text(encoding='utf-8'))
            self.assertIn('FAILED',(root/'compiler-comparison/index.html').read_text(encoding='utf-8'))

    def test_release_matrix_continues_after_failure(self):
        with tempfile.TemporaryDirectory() as directory:
            matrix=Path(directory)/'matrix.json'
            matrix.write_text(json.dumps([dict(release='v2026.18',config='a.json'),dict(release='v2026.19',config='b.json')]))
            with patch.object(suite,'config',return_value={}),patch.object(suite,'collect',side_effect=[RuntimeError('unsupported'),None]) as run:
                with self.assertRaises(RuntimeError): suite.backfill(matrix,directory)
                self.assertEqual(run.call_count,2)

    def test_lifecycle_means_preserve_total(self):
        data,row=self.fixture()
        row['lifecycle']['cold'].append(dict(api_ms=200,phases_ms=dict(dll_load=180,other=20)))
        graph=report.lifecycle_graph(data,row)
        self.assertIn('150.00',graph)
        self.assertIn('dll_load',graph)

    def test_microsecond_runtime_axis_is_readable(self):
        with tempfile.TemporaryDirectory() as directory:
            data,row=self.fixture()
            row['runtime_summary']={impl:summary([0.025]*3) for impl in ('slang','nvrtc')}
            suite.write(Path(directory)/'compiler-comparison/daily/2026-12-01/attempt/results.json',data)
            report.render(directory)
            graph=(Path(directory)/'compiler-comparison/loops_8.html').read_text(encoding='utf-8')
            self.assertIn('27µs',graph)
            self.assertIn('GPU runtime per iteration',graph)
            self.assertIn('viewBox="0 0 1040 310"',graph)

    def test_export_is_immutable_and_does_not_copy_binaries(self):
        import archive
        with tempfile.TemporaryDirectory() as directory:
            source=Path(directory)/'source';target=Path(directory)/'checkout'
            data,_=self.fixture()
            path=source/'compiler-comparison/daily/2026-12-01/attempt/results.json'
            suite.write(path,data)
            (path.parent/'shader.bin').write_bytes(b'local artifact')
            archive.export(source,target);archive.export(source,target)
            self.assertTrue((target/'compiler-comparison/index.html').exists())
            self.assertFalse(list(target.rglob('*.bin')))
            data['error']='mutated';suite.write(path,data)
            with self.assertRaises(ValueError): archive.export(source,target)

    def test_only_authored_shader_triples(self):
        root=suite.HERE/'shaders'
        for case in suite.CASES:
            self.assertEqual({p.name for p in (root/case).iterdir()},{'main.slang','reference.hlsl','reference.cu'})

    def test_separate_publication_contains_raw_links_but_archive_has_only_json(self):
        import archive
        with tempfile.TemporaryDirectory() as directory:
            source=Path(directory)/'source'; target=Path(directory)/'checkout'
            data,_=self.fixture()
            relative=Path('compiler-comparison/daily/2026-12-01/attempt/results.json')
            suite.write(source/relative,data)
            archive.export(source,target,target/'analysis')
            archive.export(source,target,target/'analysis')
            self.assertEqual((source/relative).read_bytes(),(target/relative).read_bytes())
            self.assertEqual((target/relative).read_bytes(),(target/'analysis'/relative).read_bytes())
            self.assertFalse(list((target/'compiler-comparison').rglob('*.html')))
            page=target/'analysis/compiler-comparison/loops_8.html'
            self.assertIn('daily/2026-12-01/attempt/results.json',page.read_text(encoding='utf-8'))
            data.update(complete=False,created='2026-12-02',error='failed latest')
            suite.write(source/relative.parent.parent/'failed/results.json',data)
            archive.export(source,target,target/'analysis')
            self.assertIn('FAILED', (target/'analysis/compiler-comparison/index.html').read_text(encoding='utf-8'))
            self.assertNotIn('<svg',page.read_text(encoding='utf-8'))


if __name__ == '__main__': unittest.main()
