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
    def test_asset_change_versions_both_pages(self):
        with tempfile.TemporaryDirectory() as name:
            root = Path(name)
            source = root / "site"
            destination = root / "published"
            (source / "history").mkdir(parents=True)
            (source / "assets/fonts").mkdir(parents=True)
            asset = source / "assets/tracker.js"
            asset.write_text("first", encoding="utf-8")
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
                asset.write_text("updated", encoding="utf-8")
                publish_data.publish_site(destination)
                updated = versions()
                self.assertEqual(updated[0], updated[1])
                self.assertNotEqual(first, updated)
                self.assertEqual((destination / "assets/fonts/OFL-1.1.txt").read_bytes(),
                                 license_text.read_bytes())


if __name__ == "__main__":
    unittest.main()
