# Draws the app icon (a white knight on a 2x2 chessboard tile) and writes:
#   gui/icon/chess.ico   - Windows icon with several sizes (embedded into chess_gui.exe by build_gui.bat)
#   gui/IconData.h       - the same art as PNG bytes, used for the SFML window icon
#
# Original art: the knight uses the same shape coordinates as gui/Ui.cpp (PieceArt).
# Pure Python (no extra packages). Run from the repo root:  python gui/icon/make_icon.py

import math
import os
import struct
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
ICO_SIZES = [16, 20, 24, 32, 40, 48, 64, 128, 256]
WINDOW_ICON_SIZES = [16, 32, 48, 64]

LIGHT = (235, 216, 182)   # the same square colours as the game board (gui/Ui.h)
DARK = (177, 133, 99)
BORDER = (92, 62, 40)
OUTLINE = (20, 20, 22)
IVORY = (248, 244, 232)

# Knight shape in "piece units" (copied from knightShape() in gui/Ui.cpp, PieceArt section)
KNIGHT_POLYGONS = [
    [(-16, 30), (24, 30), (20, -14), (-6, -2)],               # neck and chest
    [(-4, -34), (16, -30), (20, -12), (-22, 6), (-30, -4)],   # head
    [(4, -32), (14, -31), (10, -44)],                         # ear
]
KNIGHT_BASE = (-30, 28, 60, 12)                               # x, y, width, height
KNIGHT_EYE = (-7, -20, 2.8)                                   # x, y, radius


def segment_distance(px, py, ax, ay, bx, by):
    dx, dy = bx - ax, by - ay
    length2 = dx * dx + dy * dy
    t = 0.0 if length2 == 0 else max(0.0, min(1.0, ((px - ax) * dx + (py - ay) * dy) / length2))
    return math.hypot(px - (ax + t * dx), py - (ay + t * dy))


def in_polygon(points, x, y, grow):
    sides = set()
    for i in range(len(points)):
        a, b = points[i], points[(i + 1) % len(points)]
        sides.add((b[0] - a[0]) * (y - a[1]) - (b[1] - a[1]) * (x - a[0]) >= 0)
    if len(sides) == 1:
        return True
    if grow <= 0:
        return False
    return min(segment_distance(x, y, *points[i], *points[(i + 1) % len(points)])
               for i in range(len(points))) <= grow


def in_knight(x, y, grow):
    bx, by, bw, bh = KNIGHT_BASE
    if bx - grow <= x <= bx + bw + grow and by - grow <= y <= by + bh + grow:
        return True
    return any(in_polygon(p, x, y, grow) for p in KNIGHT_POLYGONS)


def icon_color(size, px, py):
    """Colour (r, g, b, a) of one sample point of an icon of the given size."""
    radius = size * 0.18
    # Rounded square: outside the corners is transparent
    cx = min(max(px, radius), size - radius)
    cy = min(max(py, radius), size - radius)
    if math.hypot(px - cx, py - cy) > radius:
        return (0, 0, 0, 0)

    border = max(1.0, size / 28.0)
    edge = min(px, py, size - px, size - py)
    corner_distance = math.hypot(px - cx, py - cy)
    if edge < border or corner_distance > radius - border:
        color = BORDER
    else:
        left = px < size / 2
        top = py < size / 2
        color = LIGHT if left == top else DARK

    # The knight, in piece units
    unit = size * 0.80 / 84.0
    ux = (px - size / 2) / unit
    uy = (py - (size / 2 + 2 * unit)) / unit
    outline_units = max(1.0, size * 0.035) / unit
    if in_knight(ux, uy, outline_units):
        color = OUTLINE
        if in_knight(ux, uy, 0):
            color = IVORY
            ex, ey, er = KNIGHT_EYE
            if size >= 24 and math.hypot(ux - ex, uy - ey) <= er:
                color = OUTLINE
    return color + (255,)


def render(size):
    """Returns rows of (r, g, b, a) pixels, smoothed by averaging several samples per pixel."""
    samples = 4 if size <= 64 else 3
    rows = []
    for y in range(size):
        row = []
        for x in range(size):
            r = g = b = a = 0
            for sy in range(samples):
                for sx in range(samples):
                    c = icon_color(size, x + (sx + 0.5) / samples, y + (sy + 0.5) / samples)
                    r += c[0] * c[3]
                    g += c[1] * c[3]
                    b += c[2] * c[3]
                    a += c[3]
            if a == 0:
                row.append((0, 0, 0, 0))
            else:
                row.append((round(r / a), round(g / a), round(b / a), round(a / (samples * samples))))
        rows.append(row)
    return rows


def png_bytes(rows):
    height, width = len(rows), len(rows[0])
    raw = b"".join(b"\x00" + bytes(v for pixel in row for v in pixel) for row in rows)

    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)

    header = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)  # 8-bit RGBA
    return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header) + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b"")


def bmp_icon_bytes(rows):
    """Classic icon image: 32-bit BGRA bitmap (bottom row first) plus a 1-bit transparency mask."""
    size = len(rows)
    header = struct.pack("<IiiHHIIiiII", 40, size, size * 2, 1, 32, 0, 0, 0, 0, 0, 0)
    pixels = b"".join(bytes((p[2], p[1], p[0], p[3])) for row in reversed(rows) for p in row)
    mask_row_bytes = ((size + 31) // 32) * 4
    mask = b""
    for row in reversed(rows):
        bits = bytearray(mask_row_bytes)
        for x, p in enumerate(row):
            if p[3] == 0:
                bits[x // 8] |= 0x80 >> (x % 8)
        mask += bytes(bits)
    return header + pixels + mask


def write_ico(path, images):
    entries = b""
    data = b""
    offset = 6 + 16 * len(images)
    for size, blob in images:
        dimension = 0 if size >= 256 else size  # 0 means 256 in the icon format
        entries += struct.pack("<BBBBHHII", dimension, dimension, 0, 0, 1, 32, len(blob), offset + len(data))
        data += blob
    with open(path, "wb") as f:
        f.write(struct.pack("<HHH", 0, 1, len(images)) + entries + data)


def write_header(path, pngs):
    lines = [
        "#ifndef GUI_ICONDATA_H",
        "#define GUI_ICONDATA_H",
        "",
        "// GENERATED by gui/icon/make_icon.py - do not edit by hand.",
        "// The app icon as PNG files in memory (the same art as gui/icon/chess.ico).",
        "// GuiGame uses them as the window icon, so chess_gui.exe needs no extra files.",
        "",
    ]
    for size, blob in pngs:
        lines.append("static const unsigned char ICON_%d_PNG[] = {" % size)
        for i in range(0, len(blob), 20):
            lines.append("    " + ", ".join("0x%02x" % b for b in blob[i:i + 20]) + ",")
        lines.append("};")
        lines.append("")
    lines.append("#endif")
    with open(path, "w", newline="\n") as f:
        f.write("\n".join(lines) + "\n")


def main():
    rendered = {size: render(size) for size in sorted(set(ICO_SIZES + WINDOW_ICON_SIZES))}
    ico_images = []
    for size in ICO_SIZES:
        # Big sizes are stored as PNG (smaller file), small ones as classic bitmaps (works everywhere)
        blob = png_bytes(rendered[size]) if size >= 128 else bmp_icon_bytes(rendered[size])
        ico_images.append((size, blob))
    write_ico(os.path.join(ROOT, "gui", "icon", "chess.ico"), ico_images)
    write_header(os.path.join(ROOT, "gui", "IconData.h"),
                 [(size, png_bytes(rendered[size])) for size in WINDOW_ICON_SIZES])
    print("Wrote gui/icon/chess.ico (%s px) and gui/IconData.h" % ", ".join(str(s) for s in ICO_SIZES))


if __name__ == "__main__":
    main()
