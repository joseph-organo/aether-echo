"""Renders the icon sources in assets/ui/svg/ to the 240x240 PNGs in assets/ui/icons/.

Each SVG is a 24x24 design; the PNGs are drawn at ten pixels per unit, so tools/asset_pack.py can scale
them down with plenty of detail. This needs cairosvg (pip install cairosvg), which the firmware
build does not: run it only after editing an SVG, then run tools/asset_pack.py.
"""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCES = ROOT / "assets" / "ui" / "svg"
RENDERED = ROOT / "assets" / "ui" / "icons"
PIXELS = 240


def main():
    try:
        import cairosvg
    except ImportError:
        print("render_icons.py: cairosvg is needed (pip install cairosvg)", file=sys.stderr)
        return 1
    RENDERED.mkdir(parents=True, exist_ok=True)
    for source in sorted(SOURCES.glob("*.svg")):
        target = RENDERED / (source.stem + ".png")
        cairosvg.svg2png(url=str(source), write_to=str(target), output_width=PIXELS,
                         output_height=PIXELS)
        print(f"{source.name} -> {target.name}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
