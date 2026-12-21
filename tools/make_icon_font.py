"""Draws the AETHER icon font (assets/fonts/aether-icons/AetherIcons.ttf).

This is an asset editing tool: it needs fontTools, and its output is committed.
The font holds the glyphs Roboto lacks, so the packs can draw them as text.
"""
import argparse
import math
from pathlib import Path

from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen

UNITS = 2048
ASCENT = 1900
DESCENT = -500
STAR_ADVANCE = 1500
STAR_CENTER = (STAR_ADVANCE // 2, 700)
STAR_OUTER = 780
STAR_INNER_RATIO = 0.46
STAR_ROUNDING = 120
STAR_POINTS = 5
STAR_CODEPOINT = 0x2605


def star_vertices():
    """Outer and inner vertices, clockwise from the top point."""
    vertices = []
    for step in range(2 * STAR_POINTS):
        radius = STAR_OUTER if step % 2 == 0 else STAR_OUTER * STAR_INNER_RATIO
        angle = math.pi / 2 - step * math.pi / STAR_POINTS
        vertices.append((STAR_CENTER[0] + radius * math.cos(angle),
                         STAR_CENTER[1] + radius * math.sin(angle)))
    return vertices


def toward(start, end, distance):
    length = math.hypot(end[0] - start[0], end[1] - start[1])
    scale = distance / length
    return (start[0] + (end[0] - start[0]) * scale, start[1] + (end[1] - start[1]) * scale)


def star_glyph():
    vertices = star_vertices()
    pen = TTGlyphPen(None)
    count = len(vertices)
    for index, vertex in enumerate(vertices):
        before = vertices[index - 1]
        after = vertices[(index + 1) % count]
        if index % 2 == 0:
            enter = toward(vertex, before, STAR_ROUNDING)
            leave = toward(vertex, after, STAR_ROUNDING)
            if index == 0:
                pen.moveTo((round(enter[0]), round(enter[1])))
            else:
                pen.lineTo((round(enter[0]), round(enter[1])))
            pen.qCurveTo((round(vertex[0]), round(vertex[1])), (round(leave[0]), round(leave[1])))
        else:
            pen.lineTo((round(vertex[0]), round(vertex[1])))
    pen.closePath()
    return pen.glyph()


def build(output):
    glyph = star_glyph()
    builder = FontBuilder(UNITS, isTTF=True)
    builder.setupGlyphOrder([".notdef", "star"])
    builder.setupCharacterMap({STAR_CODEPOINT: "star"})
    empty = TTGlyphPen(None).glyph()
    builder.setupGlyf({".notdef": empty, "star": glyph})
    builder.setupHorizontalMetrics({".notdef": (STAR_ADVANCE, 0), "star": (STAR_ADVANCE, 0)})
    builder.setupHorizontalHeader(ascent=ASCENT, descent=DESCENT)
    builder.setupNameTable({"familyName": "AetherIcons", "styleName": "Regular"})
    builder.setupOS2(sTypoAscender=ASCENT, sTypoDescender=DESCENT, usWinAscent=ASCENT,
                     usWinDescent=-DESCENT)
    builder.setupPost()
    builder.save(str(output))


def main():
    default = Path(__file__).resolve().parents[1] / "assets/fonts/aether-icons/AetherIcons.ttf"
    parser = argparse.ArgumentParser(description="Draw the AETHER icon font")
    parser.add_argument("--output", type=Path, default=default)
    arguments = parser.parse_args()
    build(arguments.output)
    print(f"wrote {arguments.output}")


if __name__ == "__main__":
    main()
