"""Boundary controls for reusable authored libraries, without compiler dependencies."""
import json
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

import module_measure
import profile_worker
from lib.manifest import WorkloadSpec


class ModuleTests(unittest.TestCase):
    def test_cli_profiles_preserve_headers_and_nested_sources_without_outputs(self):
        with tempfile.TemporaryDirectory() as temporary:
            root=Path(temporary); source=root/'authored'; source.mkdir()
            files={'main.slang':b'import library;\r\n',
                   'library.slang':b'#include "nested/helper.slangh"\r\n',
                   'nested/helper.slangh':b'public struct Value {}\r\n'}
            for name,data in files.items():
                path=source/name;path.parent.mkdir(exist_ok=True);path.write_bytes(data)
            (source/'target.bin').write_bytes(b'not source')
            spec=WorkloadSpec(name='authored',bucket='test',default_size=1,source_dir=str(source),main_file='main.slang')
            destination=profile_worker.stage_sources(spec,root/'prepared',list(files))
            self.assertEqual({p.relative_to(destination).as_posix():p.read_bytes() for p in destination.rglob('*') if p.is_file()},files)

    def test_manifest_rejects_escape_and_mismatched_names(self):
        with tempfile.TemporaryDirectory() as temporary:
            root=Path(temporary)
            (root/'library.slang').write_text('public struct Library {}')
            for source,artifact in (('../library.slang','library.slang-module'),
                                    ('library.slang','../library.slang-module'),
                                    ('library.slang','another.slang-module')):
                (root/'module.json').write_text(json.dumps(dict(source=source,artifact=artifact)))
                with self.assertRaises(ValueError):
                    module_measure.manifest(root)

    def test_negative_controls_reject_success_and_crashes(self):
        for status,diagnostics in ((0,''),(-1073741819,''),(-1073741819,'error[E00001]: cannot load library')):
            with self.subTest(status=status), tempfile.TemporaryDirectory() as temporary:
                consumer=Path(temporary)/'consumer'
                consumer.mkdir()
                (consumer/'main.slang').write_text('import library;')
                with patch('module_measure.subprocess.run',return_value=subprocess.CompletedProcess([],status,'',diagnostics)):
                    with self.assertRaises(ValueError):
                        module_measure.reject_source_fallback([],consumer,'library.slang-module',{})

    def test_negative_controls_have_no_library_source(self):
        with tempfile.TemporaryDirectory() as temporary:
            root=Path(temporary)
            consumer=root/'consumer'
            consumer.mkdir()
            (consumer/'main.slang').write_text('import library;')
            def execute(command,**kwargs):
                directory=Path(command[-3]).parent
                names={p.name for p in directory.iterdir()}
                self.assertEqual(names,{'main.slang'} if directory.name=='missing' else {'main.slang','library.slang-module'})
                return subprocess.CompletedProcess(command,1,'',"error[E00001]: cannot load library")
            with patch('module_measure.subprocess.run',side_effect=execute):
                controls=module_measure.reject_source_fallback([],consumer,'library.slang-module',{})
            self.assertEqual(set(controls),{'missing','corrupt'})
