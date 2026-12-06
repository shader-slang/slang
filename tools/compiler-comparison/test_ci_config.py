"""CI configuration must not silently select unsupported or ambiguous hardware."""
from pathlib import Path
import copy
import tempfile
import unittest
from unittest.mock import Mock, patch

import ci_config
import comparison_report
import measure
import suite
import test_suite


class ConfigTests(unittest.TestCase):
    def test_loaded_companions_must_match_selected_files(self):
        selected = str(Path('selected/nvrtc-builtins64_130.dll').resolve())
        matching = dict(compiler_dependencies=[selected])
        measure.validate_dependencies(matching, [selected])
        measure.validate_dependencies({}, None)  # Legacy local configs remain usable.
        for value in (None, [], [None], [selected, selected],
                      [str(Path('another/nvrtc-builtins64_130.dll').resolve())],
                      [selected, str(Path('another/nvrtc-builtins64_131.dll').resolve())]):
            with self.subTest(value=value), self.assertRaisesRegex(ValueError, '[Cc]ompiler|Loaded'):
                measure.validate_dependencies(dict(compiler_dependencies=value), [selected])
        dxc = str(Path('selected/dxil.dll').resolve())
        measure.validate_dependencies(dict(compiler_dependencies=[dxc]), [dxc])
        with self.assertRaisesRegex(ValueError, 'Loaded'):
            measure.validate_dependencies(dict(compiler_dependencies=[selected]), [dxc])
        with self.assertRaisesRegex(ValueError, 'Loaded'):
            measure.validate_dependencies(dict(compiler_dependencies=[selected, dxc]), [dxc])

    def test_internal_dxc_validator_requires_no_companion(self):
        measure.validate_dependencies(dict(compiler_dependencies=[]), [])
        for value in (None, [None], [str(Path('unexpected/dxil.dll').resolve())],
                      [str(Path('unexpected/nvrtc-builtins64_130.dll').resolve())]):
            with self.subTest(value=value), self.assertRaisesRegex(ValueError, '[Cc]ompiler|Loaded'):
                measure.validate_dependencies(dict(compiler_dependencies=value), [])

    def test_nvrtc_query_rejects_another_minor_toolkit(self):
        library = Mock()
        version = [13, 0]
        def get_version(major, minor):
            major._obj.value, minor._obj.value = version
            return 0
        def get_count(count):
            count._obj.value = 2
            return 0
        def get_architectures(values):
            values[0], values[1] = 89, 120
            return 0
        library.nvrtcVersion.side_effect = get_version
        library.nvrtcGetNumSupportedArchs.side_effect = get_count
        library.nvrtcGetSupportedArchs.side_effect = get_architectures
        # Linux also runs these unit tests; its ctypes module has no WinDLL.
        with patch.object(ci_config.ctypes, 'WinDLL', return_value=library, create=True):
            self.assertEqual(ci_config.nvrtc_architectures(Path('fixture.dll')), [89, 120])
            version[:] = [13, 1]
            with self.assertRaisesRegex(ValueError, 'NVRTC 13.0'):
                ci_config.nvrtc_architectures(Path('fixture.dll'))
        library.nvrtcGetSupportedArchs.assert_called_once()

    def test_device_selection_rejects_missing_or_multiple_gpus(self):
        valid = 'NVIDIA GeForce RTX 5090, GPU-abc, 00000000:01:00.0, 610.88, 12.0'
        self.assertEqual(ci_config.gpu_record(valid)['arch'], '120')
        for value in ('', valid + '\n' + valid, valid.replace('12.0', '[N/A]'),
                      valid.replace('610.88', ''), valid.replace('GPU-abc', '')):
            with self.subTest(value=value), self.assertRaises(ValueError):
                ci_config.gpu_record(value)

    def test_package_identity_and_matching_defaults(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            package, build = root/'package', root/'build'
            paths = [package/'bin/slangc.exe', package/'bin/slang-compiler.dll',
                     build/'slang-compiler.dll', build/'compare-compile.exe',
                     build/'compare-runtime.exe', build/'compare-profile.exe',
                     root/'dxc.dll', root/'nvrtc.dll', root/'dxil.dll',
                     root/'nvrtc-builtins64_130.dll']
            for path in paths:
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(b'fixture')
            gpu = dict(name='NVIDIA GeForce RTX 5090', arch='120', driver='610.88', uuid='GPU-fixture')
            args = (package, build, root/'dxc.dll', root/'nvrtc.dll', 'a'*40, gpu)
            settings = ci_config.make_config(*args, [89, 120])
            self.assertEqual(settings['arch'], '120')
            self.assertEqual(settings['rounds'], 3)
            self.assertEqual(settings['reference_dependencies']['dxc'], [])
            self.assertEqual(settings['expected_runtime'],
                             dict(adapter=gpu['name'], rhi=ci_config.RHI_REVISION))
            path = root/'config.json'
            suite.write(path, settings)
            self.assertEqual(suite.config(path)['expected_runtime'], settings['expected_runtime'])
            dependencies = suite.reference_dependencies(settings)
            self.assertEqual(dependencies['nvrtc'], {'nvrtc-builtins64_130.dll': ci_config.digest(root/'nvrtc-builtins64_130.dll')})
            for invalid in (None, {}, {'nvrtc': [], 'dxc': []},
                            {'nvrtc': [None], 'dxc': [str(root/'dxil.dll')]},
                            {'nvrtc': [str(root/'nvrtc-builtins64_130.dll')]*2, 'dxc': [str(root/'dxil.dll')]}):
                suite.write(path, dict(settings, reference_dependencies=invalid))
                with self.subTest(invalid=invalid), self.assertRaisesRegex(ValueError, '[Rr]eference dependenc'):
                    suite.config(path)
            for expected in (None, {}, dict(adapter='', rhi='a'*40),
                             dict(adapter=gpu['name'], rhi='short')):
                suite.write(path, dict(settings, expected_runtime=expected))
                with self.subTest(expected=expected), self.assertRaisesRegex(ValueError, 'preflight'):
                    suite.config(path)
            for name in ('cases', 'backends', 'elements', 'compiler_cache_policy'):
                self.assertEqual(settings[name], suite.DEFAULTS[name])
            self.assertEqual(settings['elements_by_case'], dict(material_8=16777216))
            self.assertEqual(settings['batches'], dict(suite.DEFAULTS['batches'], material_8=512, material_32=1024))
            self.assertEqual(suite.DEFAULTS['batches']['material_8'], 2048)
            for override in (None, [], {'unknown': 65536}, {'material_8': True},
                             {'material_8': 16777217}, {'material_8': 2097152.0}):
                suite.write(path, dict(settings, elements_by_case=override))
                with self.subTest(override=override), self.assertRaisesRegex(ValueError, 'element count'):
                    suite.config(path)
            with self.assertRaisesRegex(ValueError, 'does not support'):
                ci_config.make_config(*args, [89])
            # Missing companion must fail before invoking any benchmark.
            companion = root/'nvrtc-builtins64_130.dll'
            saved = companion.read_bytes()
            companion.rename(root/'saved-builtins.dll')
            with self.assertRaisesRegex(ValueError, 'Missing selected compiler'):
                ci_config.make_config(*args, [120])
            companion.write_bytes(saved)
            (build/'slang-compiler.dll').write_bytes(b'wrong package')
            with self.assertRaisesRegex(ValueError, 'differs'):
                ci_config.make_config(*args, [120])

    def test_reference_companions_split_only_the_affected_history(self):
        data, row = test_suite.SuiteTests().fixture()
        legacy = comparison_report.contract(data, row)
        data['reference_dependencies'] = dict(nvrtc={'nvrtc-builtins64_130.dll': 'a'*64},
                                              dxc={'dxil.dll': 'b'*64})
        inventoried = comparison_report.contract(data, row)
        self.assertNotEqual(legacy, inventoried)
        changed = copy.deepcopy(data)
        changed['reference_dependencies']['nvrtc']['nvrtc-builtins64_130.dll'] = 'c'*64
        self.assertNotEqual(inventoried, comparison_report.contract(changed, row))
        changed = copy.deepcopy(data)
        changed['reference_dependencies']['dxc']['dxil.dll'] = 'c'*64
        self.assertEqual(inventoried, comparison_report.contract(changed, row))
        del data['reference_dependencies']
        self.assertEqual(legacy, comparison_report.contract(data, row))

    def test_collection_rejects_another_adapter_or_rhi(self):
        expected = dict(adapter='NVIDIA GeForce RTX 5090', rhi=ci_config.RHI_REVISION)
        sample = dict(validated=True, compiler='2026.23', runtime_policy=suite.RUNTIME_POLICY,
                      conditioning_gpu_ms=1001, conditioning_batches=10, **expected)
        suite.validate_runtime_sample(sample, '2026.23', expected)
        for field, value in [('adapter', 'Software adapter'), ('rhi', 'b'*40), ('adapter', None)]:
            with self.subTest(field=field, value=value), self.assertRaisesRegex(ValueError, 'preflight'):
                suite.validate_runtime_sample(dict(sample, **{field: value}), '2026.23', expected)
        # Local configs remain valid without a CI preflight requirement.
        suite.validate_runtime_sample(sample, '2026.23')


if __name__ == '__main__':
    unittest.main()
