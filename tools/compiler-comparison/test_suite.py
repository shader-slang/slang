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
from runtime_quality import assess, assess_pair


class SuiteTests(unittest.TestCase):
    def test_workload_pages_split_compilers_and_show_tot_before_history_without_selectors(self):
        data, row = self.fixture()
        d3d=copy.deepcopy(row)
        d3d.update(backend='d3d12',reference='dxc')
        for field in ('compile','runtime','runtime_summary'):
            d3d[field]['dxc']=d3d[field].pop('nvrtc')
        data['rows'].append(d3d)
        data['libraries']['dxc']='dxc'
        candidate=copy.deepcopy(data)
        candidate.update(kind='local',label='candidate-fix',created='2026-12-02')
        candidate['rows'][0]['compile']['slang']['warm']=dict(timers=dict(api_ms=dict(median=900)))
        with tempfile.TemporaryDirectory() as directory:
            root=Path(directory)/'compiler-comparison'
            for value in (data,candidate):
                suite.write(root/value['kind']/value['label']/'a/results.json',value)
            report.render(directory)
            for backend,reference,other in (('cuda','CUDA / NVRTC','dxc cold'),('d3d12','HLSL / DXC','nvrtc cold')):
                text=(root/f'loops_8-{backend}.html').read_text(encoding='utf-8')
                self.assertIn(reference,text)
                self.assertNotIn(other,text)
                self.assertNotIn('<select',text)
                self.assertNotIn('<script',text)
                current=text.split('<section id="history">')[0]
                self.assertIn('Latest recorded ToT',current)
                self.assertIn('Cold compile',current)
                self.assertIn('Warm compile',current)
                self.assertIn('GPU runtime',current)
                self.assertIn('1.000 ms',current)
                self.assertNotIn('900.000',current)
                self.assertNotIn('candidate-fix',text)
                self.assertNotIn('history-local',text)
                self.assertNotIn('Runtime samples by round',text)
                self.assertNotIn('Pooled MAD',text)
                self.assertIn('API lifecycle phases',text)
                self.assertIn('Slang CLI compile phases',text)
            landing=(root/'index.html').read_text(encoding='utf-8')
            self.assertNotIn('candidate-fix',landing)
            self.assertIn('loops_8-cuda.html#tot',landing)
            self.assertIn('loops_8-d3d12.html#tot',landing)

    def test_local_tot_fallback_does_not_expose_other_local_runs(self):
        baseline,_=self.fixture()
        baseline.update(kind='local',label='tot-baseline-test')
        candidate=copy.deepcopy(baseline)
        candidate.update(label='candidate-fix',created='2026-12-02')
        with tempfile.TemporaryDirectory() as directory:
            root=Path(directory)/'compiler-comparison'
            for value in (baseline,candidate):
                suite.write(root/value['kind']/value['label']/'a/results.json',value)
            report.render(directory)
            for name in ('index.html','loops_8-cuda.html'):
                text=(root/name).read_text(encoding='utf-8')
                self.assertIn('tot-baseline-test',text)
                self.assertNotIn('candidate-fix',text)
                self.assertNotIn('history-local',text)
            # Experimental records remain archived even though normal reports exclude them.
            self.assertTrue((root/'local/candidate-fix/a/results.json').exists())
            daily=copy.deepcopy(baseline)
            daily.update(kind='daily',label='2026-12-03',created='2026-12-03')
            suite.write(root/'daily/2026-12-03/a/results.json',daily)
            report.render(directory)
            for name in ('index.html','loops_8-cuda.html'):
                text=(root/name).read_text(encoding='utf-8')
                self.assertIn('2026-12-03',text)
                self.assertNotIn('tot-baseline-test',text)
                self.assertNotIn('candidate-fix',text)

    def test_only_fix_candidates_do_not_become_tot_or_history(self):
        candidate,_=self.fixture()
        candidate.update(kind='local',label='candidate-fix')
        with tempfile.TemporaryDirectory() as directory:
            root=Path(directory)/'compiler-comparison'
            suite.write(root/'local/candidate-fix/a/results.json',candidate)
            report.render(directory)
            for name in ('index.html','loops_8-cuda.html'):
                text=(root/name).read_text(encoding='utf-8')
                self.assertNotIn('candidate-fix',text)
                self.assertNotIn('<svg',text)
                self.assertIn('No ToT',text)

    def test_release_history_is_not_used_as_a_tot_measurement(self):
        data,_=self.fixture()
        data.update(kind='release',label='v2026.23')
        with tempfile.TemporaryDirectory() as directory:
            root=Path(directory)/'compiler-comparison'
            suite.write(root/'release/v2026.23/a/results.json',data)
            report.render(directory)
            text=(root/'loops_8-cuda.html').read_text(encoding='utf-8')
            self.assertIn('No ToT measurements recorded',text)
            self.assertIn('Main releases',text)
            self.assertIn('<svg',text.split('<section id="history">')[1])

    def test_overview_defaults_to_latest_tot_even_when_release_is_newer(self):
        daily,_=self.fixture()
        daily.update(label='2026-12-02',created='2026-12-02',href='daily.json',complete=False,error='failed newest ToT')
        release=copy.deepcopy(daily)
        release.update(kind='release',label='v2026.23',created='2026-12-03',href='release.json',complete=True)
        content=report.overview({('daily',daily['label']):daily,('release',release['label']):release})
        first=content.split('class="overview-run"',2)[1]
        self.assertIn('data-label="daily / 2026-12-02"',first)
        self.assertIn('Latest recorded ToT',first)
        self.assertIn('failed newest ToT',first)
        self.assertIn('No valid paired measurements',first)
        self.assertEqual(first.count('data-mode="cold"'),2)
        self.assertEqual(first.count('data-mode="warm"'),2)

    def test_overview_geometric_means_use_the_same_valid_pairs(self):
        data, first = self.fixture()
        second = copy.deepcopy(first)
        for row, slang, reference in ((first,4,1),(second,16,4)):
            for name,value in (('slang',slang),('nvrtc',reference)):
                row['compile'][name]['warm'] = dict(timers=dict(api_ms=dict(median=value)))
        invalid = copy.deepcopy(second)
        invalid['compile']['slang']['warm']['timers']['api_ms']['median'] = 0
        invalid['compile']['nvrtc']['warm']['timers']['api_ms']['median'] = 1000
        result = report.geometric_summary([(data,first),(data,second),(data,invalid)], 'warm')
        self.assertAlmostEqual(result['slang_ms'], 8)
        self.assertAlmostEqual(result['reference_ms'], 2)
        self.assertAlmostEqual(result['ratio'], 4)
        self.assertEqual(result['count'], 2)

    def test_overview_phases_average_workloads_not_sample_counts(self):
        data, first = self.fixture()
        second = copy.deepcopy(first)
        first['reference_lifecycle'] = {'warm':[dict(phases_ms={'code_generation':10})]}
        second['reference_lifecycle'] = {'warm':[dict(phases_ms={'code_generation':30})]}
        second['lifecycle']['warm'] = [dict(phases_ms={'dll_load':180,'other':20})]*3
        graph = report.overview_phases([(data,first),(data,second)], 'warm')
        self.assertIn('150.00', graph)
        self.assertIn('20.00', graph)
        self.assertIn('2/6 workloads', graph)

    def test_report_keeps_changed_contract_histories_separate(self):
        data, row = self.fixture()
        changed = copy.deepcopy(data)
        changed.update(label='2026-12-02',created='2026-12-02')
        changed['cache_policy'] = dict(requested='disabled')
        with tempfile.TemporaryDirectory() as directory:
            for value in (data,changed):
                suite.write(Path(directory)/'compiler-comparison/daily'/value['label']/'a/results.json',value)
            report.render(directory)
            content=(Path(directory)/'compiler-comparison/loops_8-cuda.html').read_text(encoding='utf-8')
            for value in (data,changed):
                self.assertIn('data-contract="'+report.contract(value,value['rows'][0])+'"',content)
            self.assertEqual(content.count('class="comparison-group"'),2)

    def test_per_case_size_splits_only_the_affected_contract_and_is_displayed(self):
        data, row = self.fixture()
        original = report.contract(data, row)
        data['config']['elements_by_case'] = dict(material_8=16777216)
        self.assertEqual(report.contract(data, row), original)
        data['config']['elements_by_case']['loops_8'] = 16777216
        row['elements'] = 16777216
        self.assertNotEqual(report.contract(data, row), original)
        with tempfile.TemporaryDirectory() as directory:
            suite.write(Path(directory)/'compiler-comparison/daily/2026-12-01/new/results.json', data)
            report.render(directory)
            page = (Path(directory)/'compiler-comparison/loops_8-cuda.html').read_text(encoding='utf-8')
            self.assertIn('16,777,216 elements', page)
        row['elements'] = 2097152
        with self.assertRaisesRegex(ValueError, 'element count'):
            report.contract(data, row)

    def test_hardware_identity_survives_guest_rename_but_splits_machine_changes(self):
        from machine_identity import machine_key
        data, row = self.fixture()
        legacy = report.contract(data, row)
        data['environment']['measurement_identity'] = dict(cpu='Windows-test-14cpu', gpu_uuid='GPU-a')
        expected, machine = report.contract(data, row), machine_key(data['environment'])
        self.assertNotEqual(expected, legacy)
        data['environment']['host'] = 'another-guest'
        self.assertEqual(report.contract(data, row), expected)
        self.assertEqual(machine_key(data['environment']), machine)
        for field in ('cpu', 'gpu_uuid'):
            changed = copy.deepcopy(data)
            changed['environment']['measurement_identity'][field] += '-changed'
            self.assertNotEqual(report.contract(changed, row), expected)
            self.assertNotEqual(machine_key(changed['environment']), machine)
        for invalid in (None, {}, dict(cpu='', gpu_uuid='GPU-a'), dict(cpu='cpu', gpu_uuid='GPU-')):
            data['environment']['measurement_identity'] = invalid
            with self.assertRaisesRegex(ValueError, 'hardware identity'):
                report.contract(data, row)

    def test_cuda_architecture_uses_selected_compiler_vocabulary(self):
        for arch, capability, flags in (
            ('89', 'cuda_sm_8_9', ['-capability', 'cuda_sm_8_9']),
            ('120', '', ['-Xnvrtc', '--gpu-architecture=compute_120']),
            ('120', 'cuda_sm_12_0', ['-capability', 'cuda_sm_12_0']),
        ):
            with self.subTest(arch=arch, capability=capability):
                with patch.object(suite.subprocess, 'check_output', return_value=json.dumps(
                        dict(architecture=arch, capability=capability))) as query:
                    self.assertEqual(suite.cuda_architecture_flags('driver', 'slang.dll', arch, {}), flags)
                    self.assertEqual(query.call_args.args[0],
                                     ['driver', 'slang', 'slang.dll', 'cuda', arch, 'architecture'])

    def test_cuda_architecture_rejects_mismatched_discovery(self):
        for result in ({}, dict(architecture='89', capability='cuda_sm_8_9'),
                       dict(architecture='120', capability='cuda_sm_9_0')):
            with patch.object(suite.subprocess, 'check_output', return_value=json.dumps(result)):
                with self.assertRaises(ValueError):
                    suite.cuda_architecture_flags('driver', 'slang.dll', '120', {})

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
                self.assertTrue(suite.profile_cli('slangc', {'source_dir':str(root)}, 3, root, env)['ok'])

    def test_legacy_and_disabled_cache_histories_are_separate(self):
        data, row = self.fixture()
        legacy = report.contract(data, row)
        data.update(schema_version=2, cache_policy=suite.cache_contract(
            {'CUDA_CACHE_DISABLE': '1'}, {}))
        self.assertNotEqual(legacy, report.contract(data, row))
        with tempfile.TemporaryDirectory() as directory:
            suite.write(Path(directory)/'compiler-comparison/daily/2026-12-01/new/results.json', data)
            report.render(directory)
            page = (Path(directory)/'compiler-comparison/loops_8-cuda.html').read_text(encoding='utf-8')
            self.assertIn('data-contract="'+report.contract(data,row)+'"', page)
            self.assertIn('daily/2026-12-01/new/results.json', page)
            self.assertIn('<svg', page)

    def fixture(self):
        timing = {k:summary([1,1,1]) for k in ('api_ms','command_ms')}
        compiled = {impl:{mode:dict(timers=timing) for mode in ('cold','warm')} for impl in ('slang','nvrtc')}
        runtime = {impl:[dict(rhi='pinned',adapter='GPU',timestamp_frequency=1000,gpu_ms=[1,1,1]) for _ in range(3)] for impl in compiled}
        row = dict(case='loops_8',backend='cuda',reference='nvrtc',compile=compiled,runtime=runtime,
                   batch=256,runtime_summary={impl:summary([1,1,1]) for impl in compiled},stable=True,
                   profile=dict(timer_schema='detailed',timers=dict(compileInner=dict(median=100),frontEndExecute=dict(median=20))),
                   lifecycle={mode:[dict(phases_ms=dict(dll_load=80,other=20),api_ms=100)] for mode in ('cold','warm')})
        data = dict(schema_version=1,complete=True,kind='daily',label='2026-12-01',created='2026-12-01',compiler='2026.19',
                    environment=dict(host='host',driver='driver'),harness=dict(source='hash'),
                    sources={'shaders/loops_8/main.slang':'a'},libraries=dict(slang='a',nvrtc='b'),
                    config=copy.deepcopy(suite.DEFAULTS),rows=[row])
        data['config'].update(rounds=3,runtime_samples=3)
        return data,row

    def test_runtime_conditioning_rejects_old_or_incomplete_runners(self):
        sample=dict(validated=True,compiler='2026.23',runtime_policy=suite.RUNTIME_POLICY,
                    conditioning_gpu_ms=1010.5,conditioning_batches=32)
        suite.validate_runtime_sample(sample,'v2026.23')
        for field,value in [('runtime_policy',None),('runtime_policy','different'),
                            ('conditioning_gpu_ms',999),('conditioning_gpu_ms',float('nan')),
                            ('conditioning_gpu_ms',float('inf')),('conditioning_gpu_ms',True),
                            ('conditioning_batches',0),('conditioning_batches',True),
                            ('validated',False),('compiler','2026.22')]:
            with self.subTest(field=field,value=value),self.assertRaises(ValueError):
                suite.validate_runtime_sample(dict(sample,**{field:value}),'2026.23')

    def test_runtime_conditioning_splits_history_and_remains_in_raw_data(self):
        data,row=self.fixture()
        original=report.contract(data,row)
        data['runtime_policy']=suite.RUNTIME_POLICY
        self.assertNotEqual(original,report.contract(data,row))
        with tempfile.TemporaryDirectory() as directory:
            suite.write(Path(directory)/'compiler-comparison/daily/2026-12-01/new/results.json',data)
            report.render(directory)
            page=(Path(directory)/'compiler-comparison/loops_8-cuda.html').read_text(encoding='utf-8')
            self.assertIn('data-contract="'+report.contract(data,row)+'"',page)
            self.assertIn('daily/2026-12-01/new/results.json',page)
            self.assertNotIn(suite.RUNTIME_POLICY,page)
            raw=json.loads((Path(directory)/'compiler-comparison/daily/2026-12-01/new/results.json').read_text())
            self.assertEqual(raw['runtime_policy'],suite.RUNTIME_POLICY)
        del data['runtime_policy']
        self.assertEqual(original,report.contract(data,row))

    def test_round_clusters_fail_even_when_pooled_mad_is_zero(self):
        rounds=[dict(gpu_ms=[value]*10) for value in (0.045,0.045,0.048)]
        quality=assess(rounds,512,round_count=3,samples=10,max_mad=.05,min_batch_ms=20)
        self.assertEqual(quality['pooled_relative_mad'],0)
        self.assertFalse(quality['stable'])
        self.assertEqual(quality['reasons'],['Between-round GPU variation'])
        self.assertAlmostEqual(quality['relative_round_spread'],1/15)

    def test_one_noisy_round_is_not_hidden_by_two_quiet_rounds(self):
        rounds=[dict(gpu_ms=[1,1,1]),dict(gpu_ms=[1,1,1]),dict(gpu_ms=[.8,1,1.2])]
        quality=assess(rounds,32,round_count=3,samples=3,max_mad=.05,min_batch_ms=20)
        self.assertEqual(quality['pooled_relative_mad'],0)
        self.assertEqual(quality['relative_round_spread'],0)
        self.assertEqual(quality['reasons'],['Within-round GPU variation'])

    def test_every_round_requires_a_long_enough_batch(self):
        rounds=[dict(gpu_ms=[value]*3) for value in (.999,1.001,1.001)]
        quality=assess(rounds,20,round_count=3,samples=3,max_mad=.05,min_batch_ms=20)
        self.assertEqual(quality['reasons'],['Runtime batch too short'])

    def test_missing_and_invalid_rounds_cannot_establish_stability(self):
        for rounds in ([],[dict(gpu_ms=[1]*3)],
                       [dict(gpu_ms=[1,1,float('nan')])]*3,
                       [dict(gpu_ms=[1,1,-1])]*3):
            with self.subTest(rounds=rounds):
                self.assertFalse(assess(rounds,32,round_count=3,samples=3,max_mad=.05,min_batch_ms=20)['stable'])

    def test_report_reassesses_legacy_rounds_and_retains_compile_data(self):
        data,row=self.fixture()
        del data['config']['max_round_spread']
        row['runtime']['slang']=[dict(rhi='pinned',adapter='GPU',timestamp_frequency=1000,gpu_ms=[v]*3) for v in (1,1,1.07)]
        row['runtime_summary']['slang']=summary([v for r in row['runtime']['slang'] for v in r['gpu_ms']])
        self.assertTrue(row['stable'])  # Original pooled-only collection flag.
        panels=[]
        original=report.panel
        def capture(labels,series,title,unit,configurations=False):
            panels.append((title,series))
            return original(labels,series,title,unit,configurations=configurations)
        with tempfile.TemporaryDirectory() as directory:
            path=Path(directory)/'compiler-comparison/daily/2026-12-01/attempt/results.json'
            suite.write(path,data)
            before=path.read_bytes()
            with patch.object(report,'panel',side_effect=capture):report.render(directory)
            self.assertEqual(before,path.read_bytes())
            page=(Path(directory)/'compiler-comparison/loops_8-cuda.html').read_text(encoding='utf-8')
            self.assertNotIn('Between-round GPU variation',page)
            self.assertIn('Unavailable',page)
            self.assertNotIn('Runtime samples by round',page)
            self.assertIn('GPU runtime unavailable',page)
            self.assertIn('daily/2026-12-01/attempt/results.json',page)
        runtime=next(series for title,series in panels if title=='GPU runtime per iteration')
        self.assertTrue(all(values==[None] for _,_,values in runtime))
        compile=next(series for title,series in panels if title=='Lean compilation — API only')
        self.assertTrue(all(values==[1] for _,_,values in compile))

    def test_runtime_quality_policy_changes_split_history(self):
        data,row=self.fixture()
        before=report.contract(data,row)
        data['config']['max_round_spread']=.1
        self.assertNotEqual(before,report.contract(data,row))
        self.assertTrue(all(q['stable'] for q in assess_pair(row['runtime'],data['config'],row['batch']).values()))

    def test_round_spread_configuration_rejects_nonpositive_or_nonfinite(self):
        for value in (0,-1,float('nan'),float('inf')):
            with self.subTest(value=value),tempfile.TemporaryDirectory() as directory:
                path=Path(directory)/'config.json'
                data=json.loads((suite.HERE/'config.example.json').read_text(encoding='utf-8'))
                data['max_round_spread']=value
                path.write_text(json.dumps(data),encoding='utf-8')
                with self.assertRaisesRegex(ValueError,'Invalid max_round_spread'):suite.config(path)

    def test_long_branch_names_have_readable_numbered_axis_and_full_key(self):
        labels=['builtin-link-classification-919ec25bb','combined-ir-autodiff-8558c2d6c']
        graph=report.panel(labels,[('slang','#1769aa',[1,2])],'Runtime','µs')
        self.assertIn('<ol><li>'+labels[0]+'</li><li>'+labels[1]+'</li></ol>',graph)
        svg=graph.split('</svg>')[0]
        self.assertNotIn(labels[0],svg)
        self.assertNotIn(labels[1],svg)

    def test_shader_edit_and_reference_change_split_history_but_slang_version_does_not(self):
        data,row = self.fixture(); before=report.contract(data,row)
        data['compiler']='2026.20';data['libraries']['slang']='different'
        self.assertEqual(before,report.contract(data,row))
        data['sources']['shaders/loops_8/main.slang']='changed'
        self.assertNotEqual(before,report.contract(data,row))
        data['sources']={'shaders\\loops_8\\main.slang':'changed'}
        self.assertNotEqual(before,report.contract(data,row))
        windows_before = report.contract(data,row)
        data['sources']['shaders\\loops_8\\main.slang']='another edit'
        self.assertNotEqual(windows_before,report.contract(data,row))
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
            self.assertIn('<svg',(root/'compiler-comparison/loops_8-cuda.html').read_text(encoding='utf-8'))
            data.update(complete=False,created='2026-12-02',error='failure')
            suite.write(root/'compiler-comparison/daily/2026-12-01/second/results.json',data)
            report.render(root)
            self.assertNotIn('<svg',(root/'compiler-comparison/loops_8-cuda.html').read_text(encoding='utf-8'))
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
            row['batch']=1024
            for rounds in row['runtime'].values():
                for r in rounds:r['gpu_ms']=[.025]*3
            suite.write(Path(directory)/'compiler-comparison/daily/2026-12-01/attempt/results.json',data)
            report.render(directory)
            graph=(Path(directory)/'compiler-comparison/loops_8-cuda.html').read_text(encoding='utf-8')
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

    def test_authored_shader_entries_and_multifile_library(self):
        import module_measure
        root=suite.HERE/'shaders'
        for case in suite.CASES:
            self.assertTrue({'main.slang','reference.hlsl','reference.cu'} <= {p.name for p in (root/case).iterdir()})
        spec=module_measure.manifest(root/'material_32')
        self.assertEqual(spec['source'],'material_library.slang')
        self.assertFalse(list(root.rglob('*.slang-module')))
        self.assertIn('import material_library;', (root/'material_32/main.slang').read_text())
        for extension,entry in (('cuh','reference.cu'),('hlsli','reference.hlsl')):
            self.assertIn('#include "material_library.'+extension+'"',(root/'material_32'/entry).read_text())

    def test_module_report_has_separate_operations_without_vendor_reuse_ratios(self):
        data,row=self.fixture()
        row['modules']=dict(valid=True, build=row['compile']['slang'], consumer=row['compile']['slang'])
        graph=report.module_graph([(data,row)], configurations=True)
        self.assertIn('slang build cold',graph)
        self.assertIn('slang consumer warm',graph)
        self.assertIn('library creation is excluded',graph)
        self.assertNotIn('nvrtc',graph)
        self.assertNotIn('Slang / reference',graph)
        row['modules']['valid']=False
        row['errors']={'modules':'invalid artifact'}
        self.assertIn('No qualified measurements',report.module_graph([(data,row)]))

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
            page=target/'analysis/compiler-comparison/loops_8-cuda.html'
            self.assertIn('daily/2026-12-01/attempt/results.json',page.read_text(encoding='utf-8'))
            data.update(complete=False,created='2026-12-02',error='failed latest')
            suite.write(source/relative.parent.parent/'failed/results.json',data)
            archive.export(source,target,target/'analysis')
            self.assertIn('FAILED', (target/'analysis/compiler-comparison/index.html').read_text(encoding='utf-8'))
            self.assertNotIn('<svg',page.read_text(encoding='utf-8'))


if __name__ == '__main__': unittest.main()
