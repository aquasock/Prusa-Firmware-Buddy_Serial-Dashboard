#!/usr/bin/env python3

from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

FONT_PATH = Path("utils/m117/Hack-Regular.ttf")
OUTPUT_PATH = Path("src/gui/m117/hack_font.hpp")

CELL_W = 16
CELL_H = 31
FONT_SIZE = 25

FIRST_CHAR = 32
LAST_CHAR = 126

THRESHOLD = 80


def render_glyph(font, char):
    image = Image.new("L", (CELL_W, CELL_H), 0)
    draw = ImageDraw.Draw(image)

    ascent, descent = font.getmetrics()

    # Center the font's full ascent/descent box vertically inside the cell.
    # Every glyph shares this same baseline.
    font_height = ascent + descent
    baseline_y = (CELL_H - font_height) // 2 + ascent

    left, top, right, bottom = draw.textbbox(
        (0, 0),
        char,
        font=font,
        anchor="ls",
    )

    glyph_w = right - left

    # Monospace cell: center horizontally, but preserve the font baseline
    # vertically so punctuation and descenders render correctly.
    x = (CELL_W - glyph_w) // 2 - left

    draw.text(
        (x, baseline_y),
        char,
        font=font,
        fill=255,
        anchor="ls",
    )

    rows = []

    for row in range(CELL_H):
        bits = 0

        for col in range(CELL_W):
            if image.getpixel((col, row)) >= THRESHOLD:
                bits |= 1 << col

        rows.append(bits)

    return rows


def main():
    if not FONT_PATH.exists():
        raise SystemExit(f"Missing font: {FONT_PATH}")

    OUTPUT_PATH.parent.mkdir(
        parents=True,
        exist_ok=True,
    )

    font = ImageFont.truetype(
        str(FONT_PATH),
        FONT_SIZE,
    )

    glyphs = [
        render_glyph(font, chr(code))
        for code in range(FIRST_CHAR, LAST_CHAR + 1)
    ]

    with OUTPUT_PATH.open("w", encoding="utf-8") as f:
        f.write("#pragma once\n\n")
        f.write("#include <array>\n")
        f.write("#include <cstddef>\n")
        f.write("#include <cstdint>\n\n")

        f.write("namespace m117_hack_font {\n\n")

        f.write(f"inline constexpr uint8_t glyph_width = {CELL_W};\n")
        f.write(f"inline constexpr uint8_t glyph_height = {CELL_H};\n")
        f.write(f"inline constexpr uint8_t first_char = {FIRST_CHAR};\n")
        f.write(f"inline constexpr uint8_t last_char = {LAST_CHAR};\n")

        f.write("inline constexpr size_t glyph_count = "
                "last_char - first_char + 1;\n\n")

        f.write("using Glyph = "
                "std::array<uint16_t, glyph_height>;\n\n")

        f.write("inline constexpr "
                "std::array<Glyph, glyph_count> glyphs = {{\n")

        for rows in glyphs:
            values = ", ".join(f"0x{row:04x}" for row in rows)

            f.write(f"    Glyph{{{{ {values} }}}},\n")

        f.write("}};\n\n")

        f.write("inline constexpr const Glyph &glyph(char c) {\n"
                "    const unsigned char uc = "
                "static_cast<unsigned char>(c);\n"
                "\n"
                "    if (uc < first_char || uc > last_char) {\n"
                "        return glyphs['?' - first_char];\n"
                "    }\n"
                "\n"
                "    return glyphs[uc - first_char];\n"
                "}\n\n")

        f.write("} // namespace m117_hack_font\n")

    print(f"Generated: {OUTPUT_PATH}")
    print(f"Font: {CELL_W}x{CELL_H}, "
          f"{LAST_CHAR - FIRST_CHAR + 1} glyphs")


if __name__ == "__main__":
    main()
