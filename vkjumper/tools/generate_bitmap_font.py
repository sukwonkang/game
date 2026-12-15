#!/usr/bin/env python3
"""Bake the bundled Ubuntu Sans font into antialiased glyph spans."""
from pathlib import Path
import sys

from PIL import Image, ImageDraw, ImageFont

font_path = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("assets/fonts/UbuntuSans.ttf")
out_path = Path(sys.argv[2]) if len(sys.argv) > 2 else Path("src/game/ubuntu_sans_glyphs.h")
font = ImageFont.truetype(str(font_path), 24)
chars = ''.join(chr(c) for c in range(32, 127))
baseline = 24
cap_top = font.getbbox("H", anchor="ls")[1]
glyphs = []
all_spans = []
for ch in chars:
    left, _, right, bottom = font.getbbox(ch, anchor="ls")
    width = max(1, right - left)
    height = max(1, baseline + bottom + 4)
    image = Image.new("L", (width, height), 0)
    ImageDraw.Draw(image).text((-left, baseline), ch, font=font, fill=255, anchor="ls")
    pix = image.load()
    spans = []
    for y in range(height):
        x = 0
        while x < width:
            a = pix[x, y]
            if a == 0:
                x += 1
                continue
            start, total, count = x, a, 1
            x += 1
            while x < width and pix[x, y] != 0:
                total += pix[x, y]
                count += 1
                x += 1
            spans.append((y, start, x, (total + count // 2) // count))
    glyphs.append((font.getlength(ch), left, spans, baseline + cap_top))
    all_spans.extend(spans)

lines = ["#pragma once", "#include <array>", "#include <cstdint>", "namespace UbuntuSans {",
         "struct Span { uint8_t y, x0, x1, coverage; };",
         "struct Glyph { float advance; int8_t left; uint16_t spanOffset; uint16_t spanCount; int8_t top; };",
         "inline constexpr std::array<Glyph, 95> glyphs = {{"]
offset = 0
for advance, left, spans, top in glyphs:
    lines.append(f"  {{{advance:.4f}f, {left}, {offset}, {len(spans)}, {top}}},")
    offset += len(spans)
lines.append("}};")
lines.append(f"inline constexpr std::array<Span, {len(all_spans)}> spans = {{{{")
for y, x0, x1, coverage in all_spans:
    lines.append(f"  {{{y}, {x0}, {x1}, {coverage}}},")
lines.extend(["}};", "}"])
out_path.parent.mkdir(parents=True, exist_ok=True)
out_path.write_text("\n".join(lines) + "\n")
