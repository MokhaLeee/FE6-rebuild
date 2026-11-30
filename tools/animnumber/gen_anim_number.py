#!/usr/bin/env python3
"""Generate the banim HP cost number art.

Two 11-cell banks (ten digits plus a sign): the green one for a positive
number and the warm one for a negative number.  The layout is the one
EfxAnimNumber.c expects: a 176x32 indexed image, each 16x16 cell stored as two
16x8 halves (the lower half one tile row further down).

Digits are a 7x6 pixel font doubled to 14x12, outlined to 16x14 and finished
with a two pixel drop shadow, so a glyph fills its 16 pixel cell and two digit
numbers sit next to each other.  The sign spans the full cell too and sits
lower, at the optical middle of the digit block.

The sprite script (anim_number.s) is a hand port of the cskillsys
animscr_num.s and lives next to this generator, not here.

    python3 tools/animnumber/gen_anim_number.py --all

writes Img_EfxAnimNumber.png (STYLE) and the three candidates; the sprite
script anim_number.s is not touched.  Then `make`: gbagfx turns the PNG into
.4bpp / .gbapal.
"""

import struct
import sys
import zlib

W, H = 176, 32

STYLE = "C"
STYLES = ("A", "B", "C")

ART_PATH = "gamedata/animnumber/Img_EfxAnimNumber.png"
VARIANT_PATH = "gamedata/animnumber/Img_EfxAnimNumber_%s.png"

# 7x6 pixel font, doubled to 14x12
FONT = {
    "0": ["0111110", "1000001", "1000001", "1000001", "1000001", "0111110"],
    "1": ["0001000", "0011000", "0111000", "0001000", "0001000", "0111110"],
    "2": ["0111110", "1000001", "0000110", "0011000", "0100000", "1111111"],
    "3": ["0111110", "0000001", "0011110", "0000001", "1000001", "0111110"],
    "4": ["0000110", "0001110", "0010110", "0100110", "1111111", "0000110"],
    "5": ["1111111", "1000000", "1111110", "0000001", "1000001", "0111110"],
    "6": ["0011110", "0100000", "1000000", "1111110", "1000001", "0111110"],
    "7": ["1111111", "0000011", "0000110", "0001100", "0011000", "0011000"],
    "8": ["0111110", "1000001", "0111110", "1000001", "1000001", "0111110"],
    "9": ["0111110", "1000001", "0111111", "0000001", "0000010", "0111100"],
}

# Every style indexes into one palette; index 0 stays transparent.
TRANSPARENT = 0
PALETTE = {
    "A": [
        (0, 0, 0),        # 0 transparent
        (20, 6, 2),       # 1 negative outline
        (152, 34, 10),    # 2 negative extrusion near
        (96, 16, 6),      # 3 negative extrusion far
        (255, 255, 245),  # 4 negative face top
        (255, 226, 120),  # 5
        (250, 150, 40),   # 6
        (206, 70, 8),     # 7 negative face bottom
        (4, 20, 8),       # 8 positive outline
        (16, 110, 44),    # 9 positive extrusion near
        (8, 66, 26),      # 10 positive extrusion far
        (240, 255, 240),  # 11 positive face top
        (190, 250, 190),  # 12
        (92, 222, 104),   # 13
        (22, 132, 60),    # 14 positive face bottom
    ],
    "B": [
        (0, 0, 0),        # 0 transparent
        (26, 8, 4),       # 1 negative outline
        (255, 255, 255),  # 2 negative rim
        (255, 214, 92),   # 3 negative fill top
        (248, 152, 32),   # 4
        (232, 104, 8),    # 5
        (190, 52, 0),     # 6 negative fill bottom
        (6, 22, 8),       # 7 positive outline
        (255, 255, 255),  # 8 positive rim
        (214, 255, 214),  # 9 positive fill top
        (120, 236, 128),  # 10
        (48, 188, 80),    # 11
        (16, 120, 44),    # 12 positive fill bottom
    ],
    "C": [
        (0, 0, 0),        # 0 transparent
        (12, 8, 6),       # 1 negative outline
        (198, 40, 4),     # 2 negative shadow
        (255, 255, 255),  # 3 negative face top
        (255, 250, 224),  # 4
        (255, 240, 186),  # 5
        (250, 226, 150),  # 6 negative face bottom
        (8, 12, 10),      # 7 positive outline
        (10, 116, 52),    # 8 positive shadow
        (255, 255, 255),  # 9 positive face top
        (236, 255, 236),  # 10
        (206, 246, 206),  # 11
        (186, 236, 186),  # 12 positive face bottom
    ],
}

# colour indices per style and bank: (outline, rim/extrusion/shadow, face)
STYLE_COLOURS = {
    "A": {"neg": (1, (2, 3), (4, 5, 6, 7)), "pos": (8, (9, 10), (11, 12, 13, 14))},
    "B": {"neg": (1, 2, (3, 4, 5, 6)), "pos": (7, 8, (9, 10, 11, 12))},
    "C": {"neg": (1, 2, (3, 4, 5, 6)), "pos": (7, 8, (9, 10, 11, 12))},
}

# cell layout: body top left corner inside the 16x16 cell, per glyph kind
DIGIT_POS = (1, 1)      # 14x12 body, 1px outline -> 16x14, shadow to row 15
SIGN_POS = (1, 7)       # full width bar, sits at the optical middle, a bit low



img = []


def glyph_bits(ch):
    """Glyph pixels in doubled space, before outline/shadow."""
    if ch == "-":
        return {(x, y) for x in range(14) for y in range(2)}
    if ch == "+":
        bits = {(x, y) for x in range(14) for y in range(2)}
        bits |= {(x, y) for x in range(6, 8) for y in range(-5, 6)}
        return bits
    bits = set()
    for y, row in enumerate(FONT[ch]):
        for x, v in enumerate(row):
            if v == "1":
                bits |= {(x * 2 + dx, y * 2 + dy) for dx in (0, 1) for dy in (0, 1)}
    return bits


def dilate(bits):
    out = set(bits)
    for x, y in bits:
        for dx in (-1, 0, 1):
            for dy in (-1, 0, 1):
                out.add((x + dx, y + dy))
    return out


def clear_holes(base_x, base_y, body_cell):
    """Drop anything that ended up inside the glyph's holes.

    The shadow/extrusion is a shifted copy of the silhouette, so on a glyph
    with an enclosed counter (0, 4, 6, 8, 9) it would show through the hole;
    only pixels reachable from the cell border may stay.
    """
    seen = [[False] * 16 for _ in range(16)]
    queue = []

    def visit(x, y):
        if (x, y) not in body_cell and not seen[y][x]:
            seen[y][x] = True
            queue.append((x, y))

    for i in range(16):
        visit(i, 0)
        visit(i, 15)
        visit(0, i)
        visit(15, i)

    while queue:
        x, y = queue.pop()
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            nx, ny = x + dx, y + dy
            if 0 <= nx < 16 and 0 <= ny < 16:
                visit(nx, ny)

    for y in range(16):
        for x in range(16):
            if not seen[y][x] and (x, y) not in body_cell:
                img[base_y + y][base_x + x] = TRANSPARENT


def draw_cell(style, base_x, base_y, bits, neg, pos):
    outline, extra, face = STYLE_COLOURS[style]["neg" if neg else "pos"]
    body = dilate(bits)

    ox, oy = pos
    body_cell = {(x + ox, y + oy) for x, y in body}
    body_ink = {(x + ox, y + oy) for x, y in bits}

    ys = [p[1] for p in body_cell]
    y0 = min(ys)
    height = max(ys) - min(ys)

    def put(points, colour):
        for sx, sy in points:
            if 0 <= sx < 16 and 0 <= sy < 16:
                img[base_y + sy][base_x + sx] = colour

    if style == "A":
        # two step diagonal extrusion behind the body
        put({(x, y + 2) for x, y in body_cell}, extra[1])
        put({(x + 1, y + 1) for x, y in body_cell}, extra[0])
        put(body_cell, outline)
        for x, y in body_ink:
            r = y - y0
            if r <= 0:
                colour = face[0]
            elif r <= height * 0.45:
                colour = face[1]
            elif r <= height * 0.8:
                colour = face[2]
            else:
                colour = face[3]
            img[base_y + y][base_x + x] = colour
    elif style == "B":
        # dark outline, white rim, flat fill
        put(body_cell, outline)
        put(body_cell - body_ink, extra)
        for x, y in body_ink:
            r = y - y0
            colour = face[0] if r <= height * 0.35 else (
                face[1] if r <= height * 0.7 else (face[2] if r <= height * 0.9 else face[3])
            )
            img[base_y + y][base_x + x] = colour
    else:
        # white face, dark outline, two pixel drop shadow
        put({(x, y + 2) for x, y in body_cell}, extra)
        put(body_cell, outline)
        for x, y in body_ink:
            r = y - y0
            colour = face[0] if r <= 1 else (
                face[1] if r <= height * 0.5 else (face[2] if r <= height * 0.8 else face[3])
            )
            img[base_y + y][base_x + x] = colour

    clear_holes(base_x, base_y, body_cell)


def render(style):
    global img
    img = [[TRANSPARENT] * W for _ in range(H)]
    for bank in (0, 1):
        y0 = bank * 16
        for digit in range(10):
            draw_cell(style, digit * 16, y0, glyph_bits(str(digit)), bank == 1, DIGIT_POS)
        draw_cell(style, 160, y0, glyph_bits("-" if bank == 1 else "+"), bank == 1, SIGN_POS)


def chunk(typ, data):
    return (
        struct.pack(">I", len(data))
        + typ
        + data
        + struct.pack(">I", zlib.crc32(typ + data) & 0xFFFFFFFF)
    )


def write_png(path, style):
    palette = PALETTE[style]
    raw = b"".join(b"\x00" + bytes(row) for row in img)
    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", struct.pack(">IIBBBBB", W, H, 8, 3, 0, 0, 0))
    png += chunk(b"PLTE", bytes(c for rgb in palette for c in rgb) + bytes(3 * (256 - len(palette))))
    png += chunk(b"IDAT", zlib.compress(raw, 9))
    png += chunk(b"IEND", b"")

    with open(path, "wb") as f:
        f.write(png)


def main():
    keep_all = "--all" in sys.argv[1:]

    if keep_all:
        for style in STYLES:
            render(style)
            write_png(VARIANT_PATH % style, style)

    render(STYLE)
    write_png(ART_PATH, STYLE)


if __name__ == "__main__":
    main()
