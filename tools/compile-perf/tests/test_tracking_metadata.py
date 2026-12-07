"""One-off provenance must not register tracking or borrow another runner's identity."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import track


class MetadataTests(unittest.TestCase):
    def test_register_cli_preserves_observation_timestamp(self):
        with tempfile.TemporaryDirectory() as directory:
            daily = Path(directory)/'daily/fixture'
            daily.mkdir(parents=True)
            (daily/'results.json').write_text('[]')
            argv = ['track.py', 'register', '--results', directory, '--label', 'fixture',
                    '--observed-at', '2026-12-07T12:00:00Z']
            with patch('sys.argv', argv), patch.object(track, 'rebuild'):
                track.main()
            self.assertEqual(json.loads((daily/'meta.json').read_text())['observed_at'],
                             '2026-12-07T12:00:00Z')

    def test_write_meta_cli_leaves_tracking_and_index_unchanged(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            label = '2026-12-06-fixture'
            daily = root/'daily'/label
            daily.mkdir(parents=True)
            (daily/'results.json').write_text('[]')
            (root/'index.json').write_text('[]')
            (root/'tracking').mkdir()
            tracking = root/'tracking/tracking.json'
            tracking.write_text('{"preserved":true}')
            process = subprocess.run([
                sys.executable, str(Path(track.__file__)), 'write-meta', '--results', str(root),
                '--label', label, '--commit', 'a'*40, '--corpus-sha', 'b'*40,
                '--commit-time', '2026-12-05T00:00:00Z', '--observed-at', '2026-12-06T12:00:00Z'],
                capture_output=True, text=True)
            self.assertEqual(process.returncode, 0, process.stderr)
            meta = json.loads((daily/'meta.json').read_text())
            self.assertEqual(meta, dict(date='2026-12-06', commit='a'*40, corpus_sha='b'*40,
                                       runner=track.runner_id(), kind='daily',
                                       commit_time='2026-12-05T00:00:00Z', observed_at='2026-12-06T12:00:00Z'))
            self.assertEqual(tracking.read_text(), '{"preserved":true}')
            self.assertEqual((root/'index.json').read_text(), '[]')
            self.assertEqual((daily/'results.json').read_text(), '[]')

    def test_missing_measurement_cannot_get_metadata(self):
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaises(SystemExit):
                track.write_meta(directory, 'missing', 'a'*40, '')
            self.assertFalse(list(Path(directory).rglob('meta.json')))

    def test_register_still_rebuilds_after_recording_metadata(self):
        with tempfile.TemporaryDirectory() as directory:
            daily = Path(directory)/'daily/fixture'
            daily.mkdir(parents=True)
            (daily/'results.json').write_text('[]')
            with patch.object(track, 'rebuild') as rebuild, patch.object(track, 'runner_id', return_value='fixture-cpu'):
                track.register(directory, 'fixture-index', 'fixture', 'a'*40, '2026-12-06')
            self.assertEqual(json.loads((daily/'meta.json').read_text())['runner'], 'fixture-cpu')
            rebuild.assert_called_once_with(directory, 'fixture-index')
