#!/usr/bin/env python3
"""Generate Mahj DS's retro pixel-art tiles as C data.

Every tile face is drawn here, pixel by pixel, on a 16 x 24 canvas using a
16-colour palette (colour 0 is transparent). The script writes:

  source/tile_art.h, source/tile_art.c
      4bpp DS tile data (8x8-pixel cells) for two sets:
        small  16 x 24 faces (2 x 3 cells) for the top screen
        big    32 x 48 faces (4 x 6 cells, every pixel doubled) for the rack
      plus a few interface cells (felt, rack ledge, cursor arrow) and the
      palettes.

Pure Python (no Pillow needed) so GitHub can check the C files are current:
    python3 tools/build_tile_art.py            # regenerate
    python3 tools/build_tile_art.py --check    # fail if out of date
    python3 tools/build_tile_art.py --preview out.png   # needs Pillow
"""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
W, H = 16, 24

# ----------------------------------------------------------------- palettes
# Colour indices used by the tile faces (bank-relative). Index 15 is never
# used: the libnds text console keeps its text colours there.
T, OUT, FACE, SHADE, SIDE, BACK, BACKDK, BLUE, RED, GREEN, GREENDK, NAVY, PINK, GOLD, SKY = range(15)

TILE_COLOURS = {
    OUT: (28, 26, 36), FACE: (250, 244, 226), SHADE: (214, 204, 178),
    SIDE: (196, 184, 150), BACK: (34, 128, 84), BACKDK: (18, 84, 56),
    BLUE: (40, 84, 196), RED: (206, 40, 44), GREEN: (34, 150, 64),
    GREENDK: (18, 96, 40), NAVY: (30, 32, 70), PINK: (238, 112, 168),
    GOLD: (240, 196, 56), SKY: (130, 176, 240),
}
# Variants recolour only the tile face, so one set of tile data serves all.
CURSOR_FACE = {FACE: (255, 236, 140), SHADE: (232, 196, 88), SIDE: (214, 170, 70)}
LIT_FACE = {FACE: (206, 232, 255), SHADE: (160, 198, 240), SIDE: (130, 168, 214)}

# Interface colours (their own banks).
U_WOODDK, U_WOOD, U_WOODLT, U_WOODHI, U_FELT, U_FELTLT, U_ARROW, U_ARROWDK = range(1, 9)
def ui_bank(felt, felt_light):
    return {U_WOODDK: (84, 46, 20), U_WOOD: (146, 88, 38), U_WOODLT: (196, 136, 68),
            U_WOODHI: (230, 184, 108), U_FELT: felt, U_FELTLT: felt_light,
            U_ARROW: (250, 214, 64), U_ARROWDK: (120, 72, 10)}

# Palette banks as used by the game (gfx.h mirrors these numbers).
BANKS = {
    1: TILE_COLOURS,
    2: {**TILE_COLOURS, **CURSOR_FACE},
    3: {**TILE_COLOURS, **LIT_FACE},
    4: ui_bank((14, 74, 44), (20, 90, 54)),     # top screen: green felt
    5: ui_bank((16, 30, 82), (22, 40, 100)),    # bottom screen: blue felt
}

# -------------------------------------------------------------------- glyphs
SMALL = {  # 3 x 5 corner indices
    '1': [".#.", "##.", ".#.", ".#.", "###"], '2': ["##.", "..#", ".#.", "#..", "###"],
    '3': ["##.", "..#", ".#.", "..#", "##."], '4': ["#.#", "#.#", "###", "..#", "..#"],
    '5': ["###", "#..", "##.", "..#", "##."], '6': [".##", "#..", "###", "#.#", "###"],
    '7': ["###", "..#", ".#.", ".#.", ".#."], '8': ["###", "#.#", "###", "#.#", "###"],
    '9': ["###", "#.#", "###", "..#", "##."], 'D': ["##.", "#.#", "#.#", "#.#", "##."],
    'F': ["###", "#..", "##.", "#..", "#.."], 'J': ["..#", "..#", "..#", "#.#", ".#."],
}
BIG = {  # 5 x 7 main glyphs
    '1': ["..#..", ".##..", "..#..", "..#..", "..#..", "..#..", ".###."],
    '2': [".###.", "#...#", "....#", "...#.", "..#..", ".#...", "#####"],
    '3': ["####.", "....#", "....#", ".###.", "....#", "....#", "####."],
    '4': ["...#.", "..##.", ".#.#.", "#..#.", "#####", "...#.", "...#."],
    '5': ["#####", "#....", "####.", "....#", "....#", "#...#", ".###."],
    '6': [".###.", "#....", "#....", "####.", "#...#", "#...#", ".###."],
    '7': ["#####", "....#", "...#.", "..#..", ".#...", ".#...", ".#..."],
    '8': [".###.", "#...#", "#...#", ".###.", "#...#", "#...#", ".###."],
    '9': [".###.", "#...#", "#...#", ".####", "....#", "....#", ".###."],
    'N': ["#...#", "##..#", "#.#.#", "#..##", "#...#", "#...#", "#...#"],
    'E': ["#####", "#....", "#....", "####.", "#....", "#....", "#####"],
    'W': ["#...#", "#...#", "#...#", "#.#.#", "#.#.#", "##.##", "#...#"],
    'S': [".####", "#....", "#....", ".###.", "....#", "....#", "####."],
    'J': ["..###", "...#.", "...#.", "...#.", "#..#.", "#..#.", ".##.."],
}
WAN = [  # red "character" mark on the Crak tiles (stylised)
    "#.#..#.#",
    "########",
    "..#..#..",
    ".######.",
    ".#.##.#.",
    ".######.",
    ".#....#.",
    "#..##..#",
]
RED_DRAGON = [  # stylised Zhong
    "...#...", "...#...", "#######", "#..#..#", "#..#..#",
    "#..#..#", "#######", "...#...", "...#...", "...#...",
]
GREEN_DRAGON = [  # stylised Fa
    ".#.#.#.", "#######", ".#...#.", "#######", "..#.#..",
    ".#####.", "#.#.#.#", "#..#..#", "..###..", ".#...#.",
]
FLOWER = [
    "...PP...", "..PPPP..", ".PP..PP.", "PPPGGPPP",
    "PPPGGPPP", ".PP..PP.", "..PPPP..", "...PP...",
]
STAR = ["..#..", ".###.", "#####", ".###.", ".#.#."]
BIRD = [  # the 1 Bam bird
    "....RR......", "...RRRG.....", "...RG#G.....", "....GGG.....",
    "...GGGGG....", "..GGgGGGG...", ".GGggGGGGG..", "GGgg.GGGGGG.",
    "Ggg...GGGGGG", "......G.G...", ".....GG.GG..", "............",
]

# Dot/bam positions on a 3 x 3 grid for counts 2-9 (1 has its own art).
GRID = {
    2: [(1, 0), (1, 2)], 3: [(0, 0), (1, 1), (2, 2)], 4: [(0, 0), (2, 0), (0, 2), (2, 2)],
    5: [(0, 0), (2, 0), (1, 1), (0, 2), (2, 2)],
    6: [(0, 0), (2, 0), (0, 1), (2, 1), (0, 2), (2, 2)],
    7: [(0, 0), (2, 0), (0, 1), (1, 1), (2, 1), (0, 2), (2, 2)],
    8: [(0, 0), (1, 0), (2, 0), (0, 1), (2, 1), (0, 2), (1, 2), (2, 2)],
    9: [(x, y) for y in range(3) for x in range(3)],
}

# ------------------------------------------------------------------ drawing
def blank():
    return [[T] * W for _ in range(H)]

def put(c, x, y, v):
    if 0 <= x < W and 0 <= y < H:
        c[y][x] = v

def glyph(c, rows, x0, y0, colour, mapping=None):
    for y, row in enumerate(rows):
        for x, ch in enumerate(row):
            if mapping and ch in mapping:
                put(c, x0 + x, y0 + y, mapping[ch])
            elif ch == '#':
                put(c, x0 + x, y0 + y, colour)

def rect(c, x0, y0, x1, y1, colour, fill=False):
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            if fill or x in (x0, x1) or y in (y0, y1):
                put(c, x, y, colour)

def body(back=False):
    """Tile body: rounded outline, ivory face (rows 1-19), ivory side, green back."""
    c = blank()
    for y in range(H):
        for x in range(W):
            edge = x in (0, W - 1) or y in (0, H - 1)
            corner = (x in (0, W - 1)) and (y in (0, H - 1))
            if corner:
                continue
            if edge:
                c[y][x] = OUT
            elif y <= 19:
                c[y][x] = (BACK if back else FACE)
            elif y <= 20:
                c[y][x] = SIDE
            else:
                c[y][x] = BACK
    if not back:   # soft shading on the face's right and bottom edges
        for y in range(2, 20):
            c[y][14] = SHADE
        for x in range(2, 15):
            c[19][x] = SHADE
    return c

def corner(c, ch, colour):
    glyph(c, SMALL[ch], 2, 2, colour)

def dots(n):
    c = body()
    corner(c, str(n), BLUE)
    if n == 1:   # one big ring dot
        for y in range(8, 18):
            for x in range(3, 13):
                d = ((x - 7.5) ** 2 + (y - 12.5) ** 2) ** 0.5
                if d <= 5.0:
                    put(c, x, y, BLUE if d > 3.4 else (RED if d > 1.8 else GOLD))
        return c
    for gx, gy in GRID[n]:
        x, y = 3 + gx * 4, 7 + gy * 4
        colour = RED if (n in (5, 9) and (gx, gy) == (1, 1)) else BLUE
        rect(c, x, y, x + 2, y + 2, colour, fill=True)
        put(c, x + 1, y + 1, SKY if colour == BLUE else GOLD)
    return c

def bams(n):
    c = body()
    corner(c, str(n), GREEN)
    if n == 1:
        glyph(c, BIRD, 3, 7, GREEN, {'G': GREEN, 'g': GREENDK, 'R': RED, '#': NAVY})
        return c
    for gx, gy in GRID[n]:
        x, y = 4 + gx * 4, 7 + gy * 4
        colour = RED if (n in (5, 9) and (gx, gy) == (1, 1)) else GREEN
        for yy in range(y, y + 4):
            put(c, x, yy, colour)
            put(c, x + 1, yy, colour)
        put(c, x, y + 1, GREENDK if colour == GREEN else NAVY)
        put(c, x + 1, y + 1, GREENDK if colour == GREEN else NAVY)
    return c

def craks(n):
    c = body()
    glyph(c, BIG[str(n)], 5, 2, NAVY)
    glyph(c, WAN, 4, 10, RED)
    return c

def wind(letter):
    c = body()
    glyph(c, BIG[letter], 5, 6, NAVY)
    rect(c, 4, 15, 11, 15, SKY, fill=True)   # small underline accent
    return c

def red_dragon():
    c = body(); corner(c, 'D', RED); glyph(c, RED_DRAGON, 5, 7, RED); return c

def green_dragon():
    c = body(); corner(c, 'D', GREEN); glyph(c, GREEN_DRAGON, 5, 7, GREEN); return c

def white_dragon():   # "Soap": a blue double frame (also used as zero)
    c = body(); corner(c, 'D', BLUE)
    rect(c, 3, 7, 12, 17, BLUE); rect(c, 5, 9, 10, 15, BLUE); return c

def flower():
    c = body(); corner(c, 'F', PINK)
    glyph(c, FLOWER, 4, 6, PINK, {'P': PINK, 'G': GOLD})
    for y in range(14, 19):
        put(c, 8, y, GREEN)
    put(c, 9, 16, GREEN); put(c, 10, 15, GREEN); put(c, 7, 17, GREEN); put(c, 6, 16, GREEN)
    return c

def joker():
    c = body(); corner(c, 'J', RED)
    glyph(c, STAR, 6, 3, GOLD)
    glyph(c, BIG['J'], 5, 10, RED)
    return c

def back():
    c = body(back=True)
    for y in range(2, 19):
        for x in range(2, 14):
            if (x + y) % 4 == 0 and (x - y) % 4 == 0:
                put(c, x, y, BACKDK)
    rect(c, 3, 3, 12, 17, BACKDK)
    return c

def empty_slot():   # where a missing rack tile would sit: a faint outline
    c = blank()
    for x in range(1, W - 1):
        put(c, x, 0, SHADE); put(c, x, H - 1, SHADE)
    for y in range(1, H - 1):
        put(c, 0, y, SHADE); put(c, W - 1, y, SHADE)
    return c

# Face order: gfx_face_of() in gfx.c must match.
FACES = ([dots(n) for n in range(1, 10)] + [bams(n) for n in range(1, 10)] +
         [craks(n) for n in range(1, 10)] + [wind(l) for l in "ESWN"] +
         [red_dragon(), green_dragon(), white_dragon(), flower(), joker(), back(), empty_slot()])
FACE_NAMES = ([f"{n} Dot" for n in range(1, 10)] + [f"{n} Bam" for n in range(1, 10)] +
              [f"{n} Crak" for n in range(1, 10)] + ["East", "South", "West", "North",
              "Red Dragon", "Green Dragon", "White Dragon", "Flower", "Joker", "Back", "Empty"])

# --------------------------------------------------------- interface cells
def ui_cells():
    felt = [[U_FELT] * 8 for _ in range(8)]
    for x, y in [(1, 1), (5, 2), (3, 5), (7, 6), (0, 4), (6, 0)]:
        felt[y][x] = U_FELTLT
    ledge = [[U_WOODHI] * 8] + [[U_WOODLT] * 8] + [[U_WOOD] * 8 for _ in range(3)] + \
            [[U_WOODDK] * 8] + [[T] * 8 for _ in range(2)]
    for x in (2, 6):
        ledge[3][x] = U_WOODLT
    def arrow(half):
        a = [row[:] for row in ledge]
        shape = ["...@@...", "..@##@..", ".@####@.", "@@@##@@@", "..@##@..", "..@@@@.."]
        for y, row in enumerate(shape):
            for x in range(8):
                gx = x + (half * 8) - 4    # 16-px-wide arrow centred on two cells
                if 0 <= gx < 8:
                    ch = row[gx]
                    if ch == '#':
                        a[y][x] = U_ARROW
                    elif ch == '@':
                        a[y][x] = U_ARROWDK
        return a
    return [felt, ledge, arrow(0), arrow(1)]
UI_NAMES = ["FELT", "LEDGE", "ARROW_L", "ARROW_R"]

# ------------------------------------------------------------- 4bpp packing
def cells_of(canvas, scale):
    h, w = len(canvas) * scale, len(canvas[0]) * scale
    big = [[canvas[y // scale][x // scale] for x in range(w)] for y in range(h)]
    out = []
    for cy in range(h // 8):
        for cx in range(w // 8):
            out.append([big[cy * 8 + y][cx * 8:(cx + 1) * 8] for y in range(8)])
    return out

def pack(cell):
    """One 8x8 cell -> 8 little-endian u32 words (4bpp, left pixel = low nibble)."""
    words = []
    for row in cell:
        v = 0
        for x in range(8):
            v |= (row[x] & 15) << (4 * x)
        words.append(v)
    return words

def build_set(scale):
    cells = [[[T] * 8 for _ in range(8)]]           # cell 0: fully transparent
    for face in FACES:
        cells += cells_of(face, scale)
    cells += ui_cells()
    return cells

def rgb15(r, g, b):
    return (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10)

def c_words(name, cells):
    words = [w for cell in cells for w in pack(cell)]
    lines = []
    for i in range(0, len(words), 8):
        lines.append("    " + ", ".join(f"0x{w:08X}" for w in words[i:i + 8]) + ",")
    return f"const u32 {name}[{len(words)}] = {{\n" + "\n".join(lines) + "\n};\n"

def generate():
    small, big = build_set(1), build_set(2)
    n_faces = len(FACES)
    header = f"""#ifndef MAHJDS_TILE_ART_H
#define MAHJDS_TILE_ART_H
/* Generated by tools/build_tile_art.py - do not edit by hand. */
#include <nds.h>

#define TILEART_FACE_COUNT     {n_faces}
#define TILEART_SMALL_CELLS_PER_FACE 6    /* 16 x 24 px = 2 x 3 cells */
#define TILEART_BIG_CELLS_PER_FACE  24    /* 32 x 48 px = 4 x 6 cells */
#define TILEART_SMALL_UI_BASE  {1 + n_faces * 6}
#define TILEART_BIG_UI_BASE    {1 + n_faces * 24}
#define TILEART_SMALL_CELLS    {len(small)}
#define TILEART_BIG_CELLS      {len(big)}
""" + "".join(f"#define TILEART_UI_{n:<8} {i}\n" for i, n in enumerate(UI_NAMES)) + \
    "".join(f"#define TILEART_FACE_{n.upper().replace(' ', '_'):<13} {i}\n"
            for i, n in enumerate(FACE_NAMES) if not n[0].isdigit()) + f"""
#define TILEART_BANK_FIRST {min(BANKS)}
#define TILEART_BANK_COUNT {len(BANKS)}

extern const u32 tileart_small[{len(small) * 8}];
extern const u32 tileart_big[{len(big) * 8}];
/* Colours 1-14 of each bank, banks TILEART_BANK_FIRST.. in order. */
extern const u16 tileart_palette[{len(BANKS) * 14}];

#endif
"""
    pal = []
    for b in sorted(BANKS):
        for i in range(1, 15):
            pal.append(rgb15(*BANKS[b].get(i, (0, 0, 0))))
    body_c = ("/* Generated by tools/build_tile_art.py - do not edit by hand. */\n"
              '#include "tile_art.h"\n\n' + c_words("tileart_small", small) + "\n" +
              c_words("tileart_big", big) + "\n" +
              f"const u16 tileart_palette[{len(pal)}] = {{\n" +
              "\n".join("    " + ", ".join(f"0x{v:04X}" for v in pal[i:i + 14]) + ","
                        for i in range(0, len(pal), 14)) + "\n};\n")
    return header, body_c

def preview(path):
    from PIL import Image
    cols, scale = 10, 4
    rows = (len(FACES) + cols - 1) // cols
    img = Image.new("RGB", (cols * (W + 4) * scale, rows * (H + 4) * scale * 2 + 40), (14, 74, 44))
    for bank_row, bank in enumerate((1, 2)):
        for i, face in enumerate(FACES):
            ox = (i % cols) * (W + 4) + 2
            oy = (i // cols) * (H + 4) + 2 + bank_row * rows * (H + 4) + bank_row * 2
            for y in range(H):
                for x in range(W):
                    v = face[y][x]
                    if v:
                        for sy in range(scale):
                            for sx in range(scale):
                                img.putpixel(((ox + x) * scale + sx, (oy + y) * scale + sy), BANKS[bank][v])
    img.save(path)

def main():
    header, body_c = generate()
    targets = {ROOT / "source/tile_art.h": header, ROOT / "source/tile_art.c": body_c}
    if "--check" in sys.argv:
        stale = [p.name for p, text in targets.items() if not p.exists() or p.read_text() != text]
        if stale:
            sys.exit("tile art is out of date: run python3 tools/build_tile_art.py (" + ", ".join(stale) + ")")
        print("PASS: source/tile_art.c/.h match tools/build_tile_art.py.")
        return
    if "--preview" in sys.argv:
        preview(sys.argv[sys.argv.index("--preview") + 1])
        return
    for p, text in targets.items():
        p.write_text(text)
    print(f"Wrote {len(FACES)} faces to source/tile_art.c/.h "
          f"(small set {len(build_set(1))} cells, big set {len(build_set(2))} cells).")

if __name__ == "__main__":
    main()
