"""Use a disposable local repository. No installer or game data is needed."""
import io
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

import build_rebuilder as builder


class ProvenanceTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.oracle = self.root / "oracle"
        self.oracle.mkdir()
        self.git("init", "--quiet")
        self.file = self.oracle / "source.py"
        self.file.write_text("pass\n")
        self.git("add", "source.py")
        self.git("-c", "user.name=Test", "-c", "user.email=test@example.invalid",
                 "commit", "--no-gpg-sign", "-m", "fixture")
        self.sha = self.git("rev-parse", "HEAD")

    def git(self, *args):
        return subprocess.check_output(["git", "-C", str(self.oracle), *args], text=True).strip()

    def test_clean_pin_and_local_edits(self):
        builder.check_source(self.oracle, self.sha)
        self.file.write_text("changed\n")
        with self.assertRaisesRegex(ValueError, "changes"):
            builder.check_source(self.oracle, self.sha)
        self.git("add", "source.py")
        with self.assertRaisesRegex(ValueError, "changes"):
            builder.check_source(self.oracle, self.sha)

    def test_wrong_revision_leaves_previous_output_intact(self):
        pin = self.root / "packaging/rebuilder/fforacle.json"
        pin.parent.mkdir(parents=True)
        pin.write_text(json.dumps({"commit": "0" * 40}))
        out = self.root / "build"
        old = out / "rebuilder/SOURCE.txt"
        old.parent.mkdir(parents=True)
        old.write_text("previous")
        with patch.object(builder, "ROOT", self.root), patch.object(sys, "argv",
                ["builder", "--oracle", str(self.oracle), "--out", str(out)]), patch.object(builder.shutil, "rmtree") as remove:
            with patch.object(sys, "stderr", new_callable=io.StringIO) as errors, self.assertRaises(SystemExit):
                builder.main()
            self.assertIn("expected FFOracle commit", errors.getvalue())
            remove.assert_not_called()
        self.assertEqual(old.read_text(), "previous")


if __name__ == "__main__":
    unittest.main()
