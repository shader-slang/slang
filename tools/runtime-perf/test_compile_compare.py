"""Check matched compile timing semantics and report inclusion without a compiler."""
import json
from pathlib import Path
import tempfile
import unittest

import compile_compare
import compile_comparison_report as report
import runtime_report
import runtime_charts


class CompileComparisonTests(unittest.TestCase):
    def fixture(self):
        def mode(value):
            return dict(validated=True,timers={k:compile_compare.summary([value,value,value]) for k in ['api_ms','command_ms']})
        return dict(schema_version=1,complete=True,created_unix=1796428800,compiler='2026.19',
                    environment=dict(host='test'),policy=dict(samples=3,rounds=2),
                    cases=[dict(case='sensitive_loops_8',backend='cuda',reference='nvrtc',implementations={
                        'slang':dict(cold=mode(100),warm=mode(10)),
                        'nvrtc':dict(cold=mode(20),warm=mode(2))})])

    def test_summary_retains_samples_and_dispersion(self):
        data=compile_compare.summary([1,2,3])
        self.assertEqual(data,dict(samples=[1,2,3],median=2,relative_mad=.5))

    def test_invalid_compile_result_is_rejected(self):
        for record in [dict(api_ms=1,bytes=0),dict(api_ms=-1,bytes=10),dict(api_ms=float('nan'),bytes=10),dict(api_ms=float('inf'),bytes=10)]:
            with self.assertRaises(ValueError): compile_compare.validate_record(record)

    def test_report_shows_matched_modes_and_ratios(self):
        plot=report.comparison(self.fixture()['cases'][0])
        for text in ['Cold API','Warm API','Cold command','Warm service','5.00×','NVRTC']:
            self.assertIn(text,plot)

    def test_incomplete_or_unvalidated_studies_do_not_become_comparisons(self):
        with tempfile.TemporaryDirectory() as directory:
            root=Path(directory);study=root/'compile-comparisons/study';study.mkdir(parents=True)
            output=root/'analysis';output.mkdir()
            data=self.fixture()
            for incomplete in [True,False]:
                data['complete']=not incomplete
                if not incomplete: data['cases'][0]['implementations']['slang']['warm']['validated']=False
                (study/'results.json').write_text(json.dumps(data),encoding='utf-8')
                sections,link=report.write_reports(root,output,runtime_report.page)
                self.assertEqual(sections,{})
                self.assertEqual(link,'')

    def test_lean_identity_does_not_accept_profile_mode(self):
        with tempfile.TemporaryDirectory() as directory:
            root=Path(directory);study=root/'compile-comparisons/study';study.mkdir(parents=True)
            output=root/'analysis';output.mkdir()
            data=self.fixture();data.update(schema_version=2,measurement_mode='lean_comparison')
            (study/'results.json').write_text(json.dumps(data),encoding='utf-8')
            sections,_=report.write_reports(root,output,runtime_report.page)
            text=''.join(sections[('sensitive_loops_8','cuda')])
            self.assertIn('Lean compiler comparison',text)
            self.assertNotIn('Legacy comparison',text)
            data['measurement_mode']='slang_phase_profile'
            (study/'results.json').write_text(json.dumps(data),encoding='utf-8')
            self.assertEqual(report.write_reports(root,output,runtime_report.page),({},''))

    def test_complete_study_links_raw_data_and_subtest(self):
        with tempfile.TemporaryDirectory() as directory:
            root=Path(directory);study=root/'compile-comparisons/study';study.mkdir(parents=True)
            output=root/'analysis';output.mkdir()
            (study/'results.json').write_text(json.dumps(self.fixture()),encoding='utf-8')
            sections,link=report.write_reports(root,output,runtime_report.page)
            self.assertIn(('sensitive_loops_8','cuda'),sections)
            self.assertIn('compile-comparisons.html',link)
            self.assertTrue((output/'compile-study-study.json').exists())
            text=(output/'compile-comparisons.html').read_text(encoding='utf-8')
            self.assertIn('OS file caches are not flushed',text)
            self.assertIn('not stock slangc/nvcc/dxc',text)
            runtime_charts.write_subtests(output, [], runtime_report.page, sections)
            subtest=(output/'test-sensitive_loops_8.html').read_text(encoding='utf-8')
            self.assertIn('Matched cold/warm compilation',subtest)
            self.assertIn('5.00×',subtest)


if __name__=='__main__': unittest.main()
