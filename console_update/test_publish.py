import io
import pathlib
import tempfile
import unittest
from unittest.mock import patch
import zipfile
import publish

class Feed(unittest.TestCase):
    def test_refuse_wrong_packages(self):
        for platform in publish.PLATFORMS:
            with self.assertRaises(ValueError):
                publish.validate(b"x"*256, "FFTrainman", platform)
        with self.assertRaises(ValueError):
            publish.validate(b"\x7fPKG"+b"FFSE00001"+bytes(256), "FFTrainman", "ps3")
        with self.assertRaises(ValueError):
            publish.validate(b"\x7fCNT"+b"FFTR00001"+bytes(256), "FFSeraph", "ps4")

    def test_channels(self):
        with tempfile.TemporaryDirectory() as d:
            root = pathlib.Path(d)
            folder = root / "player-3ds"
            folder.mkdir()
            with zipfile.ZipFile(folder / "package.zip", "w") as archive:
                archive.writestr("3ds/FFTrainman/FFTrainman.3dsx", b"3DSX"+bytes(256))
                archive.writestr("saves/test", b"user content")
            with patch.object(publish, "PLATFORMS", ("3ds",)):
                publish.publish("FFTrainman", "preview", "0.0.44", "23", root, root/"first", True)
                def get(url, limit):
                    return (root/"first"/url.split("/fftrainman/")[1]).read_bytes()
                with patch.object(publish, "fetch", get):
                    publish.publish("FFTrainman", "stable", "0.0.44", "25", root, root/"second")
                    self.assertIn("preview 0.0.44 23", (root/"second/preview/3ds.txt").read_text())
                    self.assertIn("stable 0.0.44 25", (root/"second/stable/3ds.txt").read_text())
                    self.assertEqual(len(list((root/"second/files").iterdir())),1)
                    next((root/"first/files").iterdir()).write_bytes(b"3DSX"+bytes(255))
                    with self.assertRaises(ValueError):
                        publish.publish("FFTrainman", "stable", "0.0.45", "26", root, root/"third")

if __name__ == "__main__":
    unittest.main()
