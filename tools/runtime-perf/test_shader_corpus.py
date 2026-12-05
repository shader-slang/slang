"""Check that committed sources and instrumented measurements stay authoritative."""
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import perf
import compile_comparison_report as report
import runtime_report
from lib import shader_corpus, sensitive_workloads
from lib.buckets import buckets


class CorpusAndProfileTests(unittest.TestCase):
    def test_manifest_covers_existing_cases_and_variants(self):
        paths = set()
        for case, entry in shader_corpus.MANIFEST['cases'].items():
            for key, files in entry['slang'].items():
                loaded = shader_corpus.slang_sources(case, 4 if key == 'fixed' else int(key))
                self.assertEqual(loaded, {Path(p).name: shader_corpus.read(p) for p in files})
                paths.update(files)
            for variant, languages in entry.get('references', {}).items():
                self.assertEqual(set(languages), {'cuda', 'hlsl', 'glsl'})
                for language, path in languages.items():
                    self.assertEqual(sensitive_workloads.generate(case, language, variant), shader_corpus.read(path))
                    paths.add(path)
        actual = {p.relative_to(shader_corpus.ROOT).as_posix() for p in shader_corpus.ROOT.rglob('*')
                  if p.suffix in ('.slang', '.cu', '.hlsl', '.glsl')}
        self.assertEqual(paths, actual)
        self.assertEqual(len(perf.workloads.CASES), 23)

    def test_edits_to_shader_are_loaded_without_regeneration(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            source = root / 'sensitive_loops_8/main.slang'
            source.parent.mkdir()
            source.write_text('// edited source\n', encoding='utf-8')
            with patch.object(shader_corpus, 'ROOT', root):
                self.assertEqual(sensitive_workloads.generate('sensitive_loops_8'), '// edited source\n')

    def test_missing_complexity_and_escape_are_rejected(self):
        with self.assertRaises(ValueError):
            shader_corpus.slang_sources('arithmetic_basic', 3)
        with self.assertRaises(ValueError):
            shader_corpus.read('../README.md')

    def test_phase_history_preserves_dates_instead_of_sorting_by_cost(self):
        plot = report.profile_plot([('2026-12-01', 1, dict(compileInner=10)),
                                    ('2026-12-02', 1, dict(compileInner=100))], 'history')
        self.assertLess(plot.index('2026-12-01'), plot.index('2026-12-02'))

    def test_profile_is_separate_and_nested_slices_conserve_total(self):
        timers = dict(compileInner=100, frontEndExecute=30, generateOutput=60,
                      emitEntryPointsSourceFromIR=50, linkAndOptimizeIR=40)
        self.assertAlmostEqual(sum(buckets(timers).values()), 100)
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory); study = root / 'compile-profiles/profile'; study.mkdir(parents=True)
            output = root / 'analysis'; output.mkdir()
            data = dict(schema_version=1, measurement_mode='slang_phase_profile', complete=True,
                        compiler='test', environment=dict(host='test'), cases=[dict(case='sensitive_loops_8', backend='cuda',
                        run=dict(ok=True, size=8, timer_schema='detailed', timers={k:dict(median=v) for k,v in timers.items()}))])
            (study / 'results.json').write_text(json.dumps(data), encoding='utf-8')
            sections, link = report.write_profiles(root, output, runtime_report.page)
            self.assertIn(('sensitive_loops_8', 'cuda'), sections)
            self.assertIn('compile-profiles.html', link)
            page = (output / 'compile-profiles.html').read_text(encoding='utf-8')
            self.assertIn('100 ms', page)
            self.assertNotIn('Slang / reference', page)
            data['complete'] = False
            (study / 'results.json').write_text(json.dumps(data), encoding='utf-8')
            self.assertEqual(report.write_profiles(root, output, runtime_report.page), ({}, ''))


if __name__ == '__main__':
    unittest.main()
