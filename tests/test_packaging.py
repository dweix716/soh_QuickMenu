"""Keep the two Windows downloads limited to the executable and build metadata."""
from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[1]


class WindowsPackaging(unittest.TestCase):
    def test_executable_and_metadata_only(self):
        for edition, workflow in (("cn", "build.yml"), ("en", "build-en.yml")):
            with self.subTest(edition=edition):
                script = (ROOT / f"build-{edition}.ps1").read_text(encoding="utf-8")
                config = (ROOT / ".github/workflows" / workflow).read_text(encoding="utf-8")
                self.assertNotIn("soh.o2r", script.lower())
                self.assertNotIn("resourcesha256", script.lower())
                self.assertNotIn("soh.o2r", config.lower())
                self.assertEqual(config.count("actions/upload-artifact@"), 1)
                upload = config.split("actions/upload-artifact@", 1)[1]
                files = re.search(r"(?m)^( +)path: \|\n((?:\1 +[^\n]+\n)+)", upload)
                self.assertIsNotNone(files)
                self.assertEqual([line.strip() for line in files[2].splitlines()], [
                    "${{ steps.artifact.outputs.exe }}", f"output-{edition}/BUILD_INFO.txt"
                ])


if __name__ == "__main__":
    unittest.main()
