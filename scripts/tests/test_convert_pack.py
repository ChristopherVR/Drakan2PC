"""Texture import must verify each replacement against both discs."""

import json
import struct
import sys
import tempfile
import unittest
import zipfile
from pathlib import Path
from unittest.mock import Mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "buildtool"))
import convert_pack as textures


def disc(payload):
    blob = struct.pack("<4sHIIH", b"SRSC", 0x101, 16 + len(payload), 1, 0) + payload
    blob += struct.pack("<HHHII", 0x40, 9, 0, 16, len(payload))
    return Mock(
        lookup=Mock(return_value=("ENGLISH", 1, 0, True)),
        children=Mock(return_value=[("SYSTEM.TXD", 0, len(blob), False)]),
        read=lambda start, length: blob[start : start + length],
    )


class TextureImportTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.source = Path(temp.name) / "pal.zip"
        self.output = self.source.with_name("usa.zip")
        self.name = "overrides/SYSTEM.TXD/0040_9_0.bin"
        with zipfile.ZipFile(self.source, "w") as pack:
            pack.writestr("mod.toml", 'id = "test"\n[target]\nprofile = "pal"')
            pack.writestr(self.name, b"replacement")

    def test_identical_originals(self):
        textures.convert(self.source, self.output, [disc(b"original"), disc(b"original")])
        with zipfile.ZipFile(self.output) as pack:
            self.assertEqual(
                json.loads(pack.read("mod.json"))["target"], {"profile": "usa", "hash": "7a6c75d71dd5fa30"}
            )
            self.assertEqual(pack.read(self.name), b"replacement")
        with self.assertRaises(FileExistsError):
            textures.convert(self.source, self.output, [disc(b"a"), disc(b"a")])

    def test_reverse_pinned_wildcard(self):
        with zipfile.ZipFile(self.source, "w") as pack:
            pack.writestr(
                "mod.json", json.dumps({"id": "example", "target": {"profile": "usa", "hash": "7a6c75d71dd5fa30"}})
            )
            pack.writestr("overrides/SYSTEM.TXD/0040_9_x.bin", b"replacement")
        textures.convert(self.source, self.output, [disc(b"a"), disc(b"a")])
        with zipfile.ZipFile(self.output) as pack:
            self.assertEqual(
                json.loads(pack.read("mod.json"))["target"], {"profile": "pal", "hash": "b9f60ba118125a54"}
            )

    def test_changed_original_or_mixed_pack(self):
        with self.assertRaisesRegex(ValueError, "differ"):
            textures.convert(self.source, self.output, [disc(b"a"), disc(b"b")])
        with zipfile.ZipFile(self.source, "a") as pack:
            pack.writestr("files/level.lvl", b"other")
        with self.assertRaisesRegex(ValueError, "Unsupported"):
            textures.convert(self.source, self.output, [disc(b"a"), disc(b"a")])
        self.assertFalse(self.output.exists())
