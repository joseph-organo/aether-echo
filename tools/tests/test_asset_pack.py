import json
import struct
import sys
import tempfile
import unittest
from pathlib import Path

from PIL import Image

TOOLS_DIRECTORY = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(TOOLS_DIRECTORY))

import asset_pack


def write_png(path, size, pixels):
    image = Image.new("RGBA", size, (0, 0, 0, 0))
    for point, colour in pixels.items():
        image.putpixel(point, colour)
    image.save(path)


def write_project(root, assets, files):
    folder = Path(root) / "ui"
    folder.mkdir()
    for name, (size, pixels) in files.items():
        write_png(folder / name, size, pixels)
    manifest = folder / "manifest.json"
    manifest.write_text(json.dumps({"assets": assets}), encoding="utf-8")
    return manifest


RED = (255, 0, 0, 255)
HALF_BLUE = (0, 0, 255, 128)


class BuildTest(unittest.TestCase):
    def build(self, assets, files):
        with tempfile.TemporaryDirectory() as root:
            manifest = write_project(root, assets, files)
            return asset_pack.build_pack(asset_pack.load_assets(manifest))

    def test_a_colour_asset_round_trips_with_only_the_visible_span_of_each_row(self):
        pack = self.build(
            [{"name": "dot", "file": "dot.png", "kind": "color"}],
            {"dot.png": ((6, 3), {(2, 0): RED, (3, 0): HALF_BLUE, (0, 2): RED})})
        header = struct.unpack_from("<4sBBHII", pack)
        self.assertEqual((b"EAPK", 1, 1, 0, len(pack), 0), header)
        ((kind, width, height, pixels),) = asset_pack.decode_pack(pack)
        self.assertEqual((asset_pack.KIND_COLOR, 6, 3), (kind, width, height))
        self.assertEqual((0xF800, 15), pixels[0][2])
        self.assertEqual((0x001F, 8), pixels[0][3])
        self.assertEqual(0, pixels[0][0][1])
        self.assertEqual(0, pixels[0][4][1])
        self.assertEqual([(0, 0)] * 6, pixels[1])
        self.assertEqual((0xF800, 15), pixels[2][0])
        (first, count) = struct.unpack_from("<HH", pack, self.row_at(pack, 0, 0))
        self.assertEqual((2, 2), (first, count))

    def row_at(self, pack, asset, row):
        offset = struct.unpack_from("<I", pack, asset_pack.HEADER.size + asset_pack.ENTRY.size * asset)[0]
        return offset + struct.unpack_from("<I", pack, offset + 4 * row)[0]

    def test_an_empty_row_is_four_bytes(self):
        pack = self.build(
            [{"name": "dot", "file": "dot.png", "kind": "color"}],
            {"dot.png": ((4, 2), {(1, 1): RED})})
        self.assertEqual((0, 0), struct.unpack_from("<HH", pack, self.row_at(pack, 0, 0)))

    def test_a_shape_keeps_only_alpha_and_reads_brightness_without_transparency(self):
        with tempfile.TemporaryDirectory() as root:
            folder = Path(root) / "ui"
            folder.mkdir()
            Image.new("L", (3, 1), 0).save(folder / "dark.png")
            gray = Image.new("L", (3, 1), 0)
            gray.putpixel((1, 0), 255)
            gray.save(folder / "gray.png")
            (folder / "manifest.json").write_text(json.dumps({"assets": [
                {"name": "gray", "file": "gray.png", "kind": "alpha"}]}), encoding="utf-8")
            pack = asset_pack.build_pack(asset_pack.load_assets(folder / "manifest.json"))
        ((kind, _width, _height, pixels),) = asset_pack.decode_pack(pack)
        self.assertEqual(asset_pack.KIND_ALPHA, kind)
        self.assertEqual([0, 15, 0], [alpha for _colour, alpha in pixels[0]])
        self.assertEqual(asset_pack.HEADER.size + asset_pack.ENTRY.size + 4 + 4 + 1,
                         len(pack))

    def test_crop_and_resize_follow_the_manifest(self):
        pixels = {(x, y): RED for x in range(4, 8) for y in range(2, 6)}
        pack = self.build(
            [{"name": "box", "file": "box.png", "kind": "color", "crop": True, "height": 8}],
            {"box.png": ((20, 10), pixels)})
        ((_kind, width, height, rows),) = asset_pack.decode_pack(pack)
        self.assertEqual((8, 8), (width, height))
        self.assertTrue(all(alpha == 15 for row in rows for _colour, alpha in row))

    def test_assets_keep_manifest_order_and_the_header_names_them(self):
        header = asset_pack.ids_header(["logo", "shuffle"])
        self.assertEqual("#pragma once\n\nenum {\n    ASSET_LOGO = 0,\n    ASSET_SHUFFLE = 1\n};\n",
                         header)

    def test_bad_manifests_are_refused(self):
        with tempfile.TemporaryDirectory() as root:
            manifest = write_project(
                root,
                [{"name": "a", "file": "a.png", "kind": "color"},
                 {"name": "a", "file": "a.png", "kind": "color"}],
                {"a.png": ((2, 2), {(0, 0): RED})})
            with self.assertRaises(asset_pack.AssetError):
                asset_pack.load_assets(manifest)
        with tempfile.TemporaryDirectory() as root:
            manifest = write_project(
                root, [{"name": "a", "file": "a.png", "kind": "sepia"}],
                {"a.png": ((2, 2), {(0, 0): RED})})
            with self.assertRaises(asset_pack.AssetError):
                asset_pack.load_assets(manifest)

    def test_check_flags_a_stale_pack_and_passes_a_fresh_one(self):
        with tempfile.TemporaryDirectory() as root:
            manifest = write_project(
                root, [{"name": "a", "file": "a.png", "kind": "color"}],
                {"a.png": ((2, 2), {(0, 0): RED})})
            pack = Path(root) / "out.bin"
            ids = Path(root) / "ids.h"
            arguments = ["--manifest", str(manifest), "--pack", str(pack), "--ids", str(ids)]
            self.assertEqual(1, asset_pack.main(arguments + ["--check"]))
            self.assertEqual(0, asset_pack.main(arguments))
            self.assertEqual(0, asset_pack.main(arguments + ["--check"]))
            write_png(manifest.parent / "a.png", (2, 2), {(1, 1): RED})
            self.assertEqual(1, asset_pack.main(arguments + ["--check"]))


class CommittedPackTest(unittest.TestCase):
    def test_the_committed_pack_lists_the_manifest_assets_at_their_sizes(self):
        assets = asset_pack.load_assets(asset_pack.MANIFEST)
        decoded = asset_pack.decode_pack(asset_pack.PACK.read_bytes())
        self.assertEqual([(image.width, image.height) for _name, _kind, image in assets],
                         [(width, height) for _kind, width, height, _pixels in decoded])
        self.assertEqual(asset_pack.ids_header([name for name, _kind, _image in assets]),
                         asset_pack.IDS.read_text())


if __name__ == "__main__":
    unittest.main()
