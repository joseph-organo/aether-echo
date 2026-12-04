"""Builds the UI asset pack the player draws from flash (src/gfx/asset_pack.c).

assets/ui/manifest.json lists the assets in id order. Each entry has a name, a file (PNG, GIF or ICO,
relative to assets/ui/), a kind, and optionally crop, height, width or scale:
  color  full-colour art drawn with its own pixels (RGB565 plus 4-bit alpha)
  alpha  a one-colour shape drawn in a tint chosen at draw time (4-bit alpha only); a file without
         transparency is read as brightness, so white on black draws as a solid shape
crop trims the transparent border first; height or width resizes (keeping the aspect ratio) and
scale multiplies the size (alpha shapes are averaged down so edges keep exact coverage; colour art uses
Lanczos). A GIF contributes its first frame and an ICO its largest size.

A pack is little-endian:
  0x00  header (16 bytes): "EAPK", version (u8), asset count (u8), 0 (u16), pack size (u32), 0 (u32)
  0x10  one 12-byte directory entry per asset: image offset (u32), width (u16), height (u16),
        kind (u8: 0 color, 1 alpha), 3 zero bytes
  ...   per asset: one u32 offset per row (from the image start), then the rows
A row is x0 (u16), count (u16), then for color `count` RGB565 u16 values, then `count` 4-bit alphas
packed two per byte (first pixel in the low nibble). Only the span from the first to the last
visible pixel of a row is stored; an empty row has count 0.

Besides the pack, src/ui/include/ui/asset_ids.h gets one ASSET_<NAME> constant per asset.
"""
import argparse
import json
import struct
import sys
from pathlib import Path

from PIL import Image

MAGIC = b"EAPK"
VERSION = 1
HEADER = struct.Struct("<4sBBHII")
ENTRY = struct.Struct("<IHHB3x")
KIND_COLOR = 0
KIND_ALPHA = 1
KINDS = {"color": KIND_COLOR, "alpha": KIND_ALPHA}
ALPHA_MAX = 15
VISIBLE = 8
LIMIT = 0x30000
ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "assets" / "ui" / "manifest.json"
PACK = ROOT / "src" / "ui" / "packs" / "ui.bin"
IDS = ROOT / "src" / "ui" / "include" / "ui" / "asset_ids.h"


class AssetError(Exception):
    pass


def open_source(path):
    try:
        image = Image.open(path)
    except OSError as error:
        raise AssetError(f"{path}: {error}") from None
    if image.format == "ICO":
        image = image.ico.getimage(max(image.ico.sizes()))
    has_alpha = "A" in image.getbands() or "transparency" in image.info
    image.seek(0)
    return image.convert("RGBA"), has_alpha


def brightness_as_alpha(image):
    gray = image.convert("L")
    return Image.merge("RGBA", (gray, gray, gray, gray))


def target_size(spec, size):
    width, height = size
    if "height" in spec:
        return max(1, round(width * spec["height"] / height)), spec["height"]
    if "width" in spec:
        return spec["width"], max(1, round(height * spec["width"] / width))
    if "scale" in spec:
        return max(1, round(width * spec["scale"])), max(1, round(height * spec["scale"]))
    return width, height


def prepare(spec, folder):
    name = spec.get("name")
    if not name or not name.replace("_", "").isalnum():
        raise AssetError(f"asset name {name!r} must be letters, digits and underscores")
    if spec.get("kind") not in KINDS:
        raise AssetError(f"{name}: kind must be one of {', '.join(KINDS)}")
    image, has_alpha = open_source(folder / spec["file"])
    if KINDS[spec["kind"]] == KIND_ALPHA and not has_alpha:
        image = brightness_as_alpha(image)
    if spec.get("crop"):
        box = image.getchannel("A").point(lambda value: 255 if value > VISIBLE else 0).getbbox()
        if box is None:
            raise AssetError(f"{name}: nothing visible to crop to")
        image = image.crop(box)
    size = target_size(spec, image.size)
    if size != image.size:
        method = Image.BOX if KINDS[spec["kind"]] == KIND_ALPHA else Image.LANCZOS
        image = image.convert("RGBa").resize(size, method).convert("RGBA")
    if image.width > 0xFFFF or image.height > 0xFFFF:
        raise AssetError(f"{name}: {image.width}x{image.height} is too large")
    return name, KINDS[spec["kind"]], image


def quantise(red, green, blue, alpha):
    colour = ((red * 31 + 127) // 255) << 11 | ((green * 63 + 127) // 255) << 5
    return colour | (blue * 31 + 127) // 255, (alpha * ALPHA_MAX + 127) // 255


def encode_row(raw, width, row, kind):
    colours = []
    alphas = []
    first = None
    last = None
    for x in range(width):
        at = 4 * (row * width + x)
        colour, alpha = quantise(*raw[at:at + 4])
        if alpha:
            first = x if first is None else first
            last = x
        colours.append(colour)
        alphas.append(alpha)
    if first is None:
        return struct.pack("<HH", 0, 0)
    span = slice(first, last + 1)
    count = last - first + 1
    out = bytearray(struct.pack("<HH", first, count))
    if kind == KIND_COLOR:
        for colour in colours[span]:
            out += struct.pack("<H", colour)
    shown = alphas[span] + [0] * (count % 2)
    for index in range(0, len(shown), 2):
        out.append(shown[index] | shown[index + 1] << 4)
    return bytes(out)


def encode_image(image, kind):
    raw = image.tobytes()
    rows = [encode_row(raw, image.width, row, kind) for row in range(image.height)]
    offsets = []
    position = 4 * image.height
    for row in rows:
        offsets.append(position)
        position += len(row)
    return struct.pack(f"<{image.height}I", *offsets) + b"".join(rows)


def build_pack(assets):
    if not 0 < len(assets) < 256:
        raise AssetError("a pack holds 1 to 255 assets")
    blocks = [(name, kind, image, encode_image(image, kind)) for name, kind, image in assets]
    offset = HEADER.size + ENTRY.size * len(blocks)
    directory = b""
    for _name, kind, image, block in blocks:
        directory += ENTRY.pack(offset, image.width, image.height, kind)
        offset += len(block)
    if offset > LIMIT:
        raise AssetError(f"the pack is {offset:,} bytes; the limit is {LIMIT:,}")
    header = HEADER.pack(MAGIC, VERSION, len(blocks), 0, offset, 0)
    return header + directory + b"".join(block for *_rest, block in blocks)


def decode_pack(pack):
    magic, version, count, _zero, size, _zero2 = HEADER.unpack_from(pack)
    if magic != MAGIC or version != VERSION or size != len(pack):
        raise AssetError("not an asset pack this tool knows")
    decoded = []
    for index in range(count):
        offset, width, height, kind = ENTRY.unpack_from(pack, HEADER.size + ENTRY.size * index)
        pixels = [[(0, 0)] * width for _row in range(height)]
        for row in range(height):
            (start,) = struct.unpack_from("<I", pack, offset + 4 * row)
            at = offset + start
            x0, count_x = struct.unpack_from("<HH", pack, at)
            at += 4
            colour_bytes = 2 * count_x if kind == KIND_COLOR else 0
            for step in range(count_x):
                colour = 0
                if kind == KIND_COLOR:
                    (colour,) = struct.unpack_from("<H", pack, at + 2 * step)
                byte = pack[at + colour_bytes + step // 2]
                pixels[row][x0 + step] = (colour, (byte >> (4 * (step % 2))) & ALPHA_MAX)
        decoded.append((kind, width, height, pixels))
    return decoded


def ids_header(names):
    lines = ["#pragma once", "", "enum {"]
    lines += [f"    ASSET_{name.upper()} = {index}," for index, name in enumerate(names)]
    lines[-1] = lines[-1].rstrip(",")
    lines += ["};", ""]
    return "\n".join(lines)


def load_assets(manifest):
    try:
        specs = json.loads(manifest.read_text(encoding="utf-8"))["assets"]
    except (OSError, ValueError, KeyError) as error:
        raise AssetError(f"{manifest}: {error}") from None
    names = [spec.get("name") for spec in specs]
    if len(set(names)) != len(names):
        raise AssetError("asset names must be unique")
    return [prepare(spec, manifest.parent) for spec in specs]


def expand(colour):
    red, green, blue = colour >> 11, colour >> 5 & 63, colour & 31
    return (red * 255 + 15) // 31, (green * 255 + 31) // 63, (blue * 255 + 15) // 31


def preview(pack, directory, background):
    directory.mkdir(parents=True, exist_ok=True)
    for index, (kind, width, height, pixels) in enumerate(decode_pack(pack)):
        picture = Image.new("RGB", (width, height), background)
        for y, row in enumerate(pixels):
            for x, (colour, alpha) in enumerate(row):
                if alpha:
                    shown = expand(colour) if kind == KIND_COLOR else (255, 255, 255)
                    mixed = tuple((back * (ALPHA_MAX - alpha) + fore * alpha + ALPHA_MAX // 2)
                                  // ALPHA_MAX for back, fore in zip(background, shown))
                    picture.putpixel((x, y), mixed)
        picture.save(directory / f"asset_{index}.png")


def parse_arguments(argv):
    parser = argparse.ArgumentParser(description="Build the UI asset pack.")
    parser.add_argument("--manifest", type=Path, default=MANIFEST)
    parser.add_argument("--pack", type=Path, default=PACK)
    parser.add_argument("--ids", type=Path, default=IDS)
    parser.add_argument("--check", action="store_true",
                        help="fail instead of writing when the pack or header is out of date")
    parser.add_argument("--preview", type=Path,
                        help="also write one PNG per asset, drawn over the theme background")
    parser.add_argument("--background", default="16,17,20")
    return parser.parse_args(argv)


def main(argv=None):
    arguments = parse_arguments(argv)
    try:
        assets = load_assets(arguments.manifest)
        pack = build_pack(assets)
        header = ids_header([name for name, _kind, _image in assets])
        background = tuple(int(part) for part in arguments.background.split(","))
        if arguments.check:
            current = arguments.pack.read_bytes() if arguments.pack.exists() else None
            current_ids = arguments.ids.read_text() if arguments.ids.exists() else None
            if current != pack or current_ids != header:
                print("the asset pack or asset_ids.h is out of date: run tools/asset_pack.py",
                      file=sys.stderr)
                return 1
        else:
            arguments.pack.parent.mkdir(parents=True, exist_ok=True)
            arguments.pack.write_bytes(pack)
            arguments.ids.write_text(header, newline="\n")
        if arguments.preview:
            preview(pack, arguments.preview, background)
    except AssetError as error:
        print(f"asset_pack.py: {error}", file=sys.stderr)
        return 1
    for name, _kind, image in assets:
        print(f"{name}: {image.width}x{image.height}")
    print(f"asset pack: {len(pack):,} bytes, {len(assets)} asset(s)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
