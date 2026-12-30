# /// script
# dependencies = ["pillow"]
# ///
"""Enlarge a converted font, for when the original TrueType files aren't at hand.

    uv run firmware/tools/enlarge_font.py BodoniModa62 88

make_fonts.py gives slightly crisper results from the original fonts.
"""

import re
import sys
from pathlib import Path

from PIL import Image, ImageFilter

FONTS = Path(__file__).parent.parent / "src" / "fonts"


def main():
    name, size = sys.argv[1], int(sys.argv[2])
    old = int(re.search(r"\d+$", name).group())
    new_name, k = name[: -len(str(old))] + str(size), size / old
    text = (FONTS / f"{name}.h").read_text()
    data = [int(v, 16) for v in re.findall(r"0x[0-9A-F]{2}", text[text.index("Bitmaps[]"):text.index("GFXglyph")])]
    table = text[text.index("Glyphs[]"):text.index("const GFXfont")]
    glyphs = [tuple(map(int, g)) for g in re.findall(r"\{(\d+), (\d+), (\d+), (\d+), (-?\d+), (-?\d+)\}", table)]
    first, last, advance_y = re.search(r"(0x\w\w), (0x\w\w), (\d+)\};", text).groups()

    out, table = [], []
    for offset, w, h, advance, x, y in glyphs:
        # Draw at 8x around the cursor, smooth the steps away, then shrink.
        pad, big = 4, 8
        image = Image.new("L", (w + 2 * pad, h + 2 * pad))
        for i in range(w * h):
            if data[offset + i // 8] >> (7 - i % 8) & 1:
                image.putpixel((pad + i % w, pad + i // w), 255)
        image = image.resize((image.width * big, image.height * big), Image.BICUBIC)
        image = image.filter(ImageFilter.GaussianBlur(5)).point(lambda v: 255 if v > 82 else 0)
        image = image.filter(ImageFilter.GaussianBlur(4)).point(lambda v: 255 if v > 118 else 0)
        width, height = round(image.width / big * k) + 1, round(image.height / big * k) + 1
        # Keep whole pixels between the old and new cursor positions.
        left, top = (x - pad) * k, (y - pad) * k
        dx, dy = int(left // 1), int(top // 1)
        step = big / k
        image = image.transform((width * 4, height * 4), Image.AFFINE,
                                (step / 4, 0, (dx - left) * step, 0, step / 4, (dy - top) * step))
        image = image.resize((width, height), Image.BOX).point(lambda v: 255 if v > 110 else 0)
        box = image.getbbox()
        image = image.crop(box)
        bits = [int(v > 0) for v in image.tobytes()]
        bits += [0] * (-len(bits) % 8)
        table.append((len(out), image.width, image.height, round(advance * k), dx + box[0], dy + box[1]))
        out += [int("".join(map(str, bits[i:i + 8])), 2) for i in range(0, len(bits), 8)]

    rows = [", ".join(f"0x{b:02X}" for b in out[i:i + 12]) for i in range(0, len(out), 12)]
    (FONTS / f"{new_name}.h").write_text("\n".join([
        f"// Enlarged from {name} by tools/enlarge_font.py. Do not edit.",
        "// Bodoni Moda, SIL Open Font License 1.1.",
        "#pragma once",
        "#include <Adafruit_GFX.h>",
        "",
        f"const uint8_t {new_name}Bitmaps[] PROGMEM = {{",
        *(f"    {row}," for row in rows),
        "};",
        "",
        f"const GFXglyph {new_name}Glyphs[] PROGMEM = {{",
        *("    {" + ", ".join(map(str, g)) + "}," for g in table),
        "};",
        "",
        f"const GFXfont {new_name} PROGMEM = {{",
        f"    (uint8_t *){new_name}Bitmaps, (GFXglyph *){new_name}Glyphs,",
        f"    {first}, {last}, {round(int(advance_y) * k)}}};",
        "",
    ]))


main()
