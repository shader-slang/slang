# SPDX-FileCopyrightText: 2026 The Khronos Group, Inc.
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

"""Check that the publisher updates asset URLs when the site changes."""

import re
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import publish_data


class TestPublishing(unittest.TestCase):
    def test_asset_boundaries_and_names_version_both_pages(self):
        with tempfile.TemporaryDirectory() as name:
            root = Path(name)
            source = root / "site"
            destination = root / "published"
            (source / "history").mkdir(parents=True)
            (source / "assets/fonts").mkdir(parents=True)
            asset = source / "assets/tracker.js"
            other_asset = source / "assets/view.js"
            asset.write_bytes(b"first\n")
            other_asset.write_bytes(b"second\n")
            for page in ("index.html", "history/index.html"):
                (source / page).write_text('src="tracker.js?v=__ASSET_VERSION__"', encoding="utf-8")
            license_text = root / "font-license.txt"
            license_text.write_text("OFL license", encoding="utf-8")

            def versions():
                return [
                    re.search(r"v=([0-9a-f]{12})", (destination / page).read_text(encoding="utf-8"))[1]
                    for page in ("index.html", "history/index.html")
                ]

            with patch.object(publish_data, "SITE", source), patch.object(publish_data, "FONT_LICENSE", license_text):
                publish_data.publish_site(destination)
                first = versions()
                self.assertEqual(first[0], first[1])
                # The concatenated contents stay the same as the first publish.
                asset.write_bytes(asset.read_bytes() + other_asset.read_bytes())
                other_asset.write_bytes(b"")
                publish_data.publish_site(destination)
                updated = versions()
                self.assertEqual(updated[0], updated[1])
                self.assertNotEqual(first, updated)
                renamed = asset.rename(asset.with_name("tracker-renamed.js"))
                publish_data.publish_site(destination)
                renamed_version = versions()
                self.assertEqual(renamed_version[0], renamed_version[1])
                self.assertNotEqual(updated, renamed_version)
                renamed.write_bytes(renamed.read_bytes().replace(b"\n", b"\r\n"))
                publish_data.publish_site(destination)
                self.assertEqual(renamed_version, versions())
                self.assertEqual((destination / "assets/fonts/OFL-1.1.txt").read_bytes(),
                                 license_text.read_bytes())


if __name__ == "__main__":
    unittest.main()
