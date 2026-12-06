#!/usr/bin/env python3
"""Generate Mahj DS's retro pixel-art tiles as C data.

Every tile face is drawn here, pixel by pixel, on a 16 x 24 canvas using a
16-colour palette (colour 0 is transparent). The script writes:

  source/tile_art.h, source/tile_art.c
      4bpp DS tile data (8x8-pixel cells) for two sets:
        small  16 x 24 faces (2 x 3 cells) for the top screen, plus the
               MAHJ DS title logo
        big    32 x 48 faces (4 x 6 cells, every pixel doubled) for the rack
      plus interface cells (felt patterns, rack ledge, cursor arrow) and the
      palettes of every theme in tools/themes.py.

Pure Python (no Pillow needed) so GitHub can check the C files are current:
    python3 tools/build_tile_art.py            # regenerate
    python3 tools/build_tile_art.py --check    # fail if out of date
    python3 tools/build_tile_art.py --preview out.png   # needs Pillow
"""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(Path(__file__).resolve().parent))
from themes import THEMES, FELT_PATTERNS, felt_cell  # noqa: E402
import importlib  # noqa: E402
import player_icons  # noqa: E402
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
    'F': ["#####", "#....", "#....", "####.", "#....", "#....", "#...."],
    'D': ["####.", "#...#", "#...#", "#...#", "#...#", "#...#", "####."],
    '0': [".###.", "#...#", "#..##", "#.#.#", "##..#", "#...#", ".###."],
    'X': ["#...#", "#...#", ".#.#.", "..#..", ".#.#.", "#...#", "#...#"],
    'C': [".###.", "#...#", "#....", "#....", "#....", "#...#", ".###."],
    'a': [".....", ".....", ".###.", "....#", ".####", "#...#", ".####"],
    'b': ["#....", "#....", "####.", "#...#", "#...#", "#...#", "####."],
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
def felt_cells():
    return [[[U_FELTLT if v else U_FELT for v in row] for row in felt_cell(p)] for p in FELT_PATTERNS]

def ui_cells():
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
    return [ledge, arrow(0), arrow(1)]
UI_NAMES = ["LEDGE", "ARROW_L", "ARROW_R"]

# ------------------------------------------------------- card list glyphs
# The 2026 card's hands are drawn as coloured characters on a cream strip, like
# the printed card: colour 0 = no suit (dark ink), 1/2/3 = the three printed
# suit colours (green, red, blue - the theme's Bam, Crak and Dot colours).
CARD_CHARS = "0123456789DEFNSWXCab"
CARD_INKS = [OUT, GREEN, RED, BLUE]

def card_cells():
    cells = []
    for ink in CARD_INKS:
        for ch in CARD_CHARS:
            c = [[FACE] * 8 for _ in range(8)]
            for y, row in enumerate(BIG[ch]):
                for x, v in enumerate(row):
                    if v == '#':
                        c[y + 1][x + 1] = ink
            cells.append(c)
    blank = [[FACE] * 8 for _ in range(8)]
    left = [row[:] for row in blank]
    right = [row[:] for row in blank]
    for y, x in [(0, 0), (0, 1), (1, 0), (7, 0), (7, 1), (6, 0)]:
        left[y][x] = T
        right[y][7 - x] = T
    return cells + [blank, left, right]

# ------------------------------------------------------------ small icons
STAR_CELL = ["...#....", "...#....", "..###...", "#######.", ".#####..", "..###...", ".##.##..", ".#...#.."]
TURN_CELL = ["........", ".#......", ".##.....", ".###....", ".####...", ".###....", ".##.....", ".#......"]
TILES_CELL = ["........", ".###.###", "#ddd#ddd", "#ddd#ddd", "#ddd#ddd", "#ddd#ddd", ".###.###", "........"]

def misc_cells():
    """8x8 icons on the top screen: a star (starred card lines), the turn
    marker, and two tile backs (next to each player's tile count)."""
    def draw(rows, colours):
        return [[colours.get(ch, T) for ch in row] for row in rows]
    return [draw(STAR_CELL, {'#': GOLD}), draw(TURN_CELL, {'#': GOLD}),
            draw(TILES_CELL, {'#': OUT, 'd': BACK})]
MISC_NAMES = ["STAR", "TURN", "TILES"]

# ------------------------------------------------------------ player icons
# Their colours go in palette banks 0, 6 and 15, which nothing else uses
# (colour 15 of each stays the text colour); each 8x8 cell uses one bank.
ICON_BANKS = [0, 6, 15]

def build_icons():
    C = player_icons.COLOURS
    cells = []
    for art in player_icons.ICONS:
        for cy in range(3):
            for cx in range(2):
                cells.append([[None if art[cy * 8 + y][cx * 8 + x] == '.' else rgb15(*C[art[cy * 8 + y][cx * 8 + x]])
                               for x in range(8)] for y in range(8)])
    sets = sorted({frozenset(v for row in c for v in row if v is not None) for c in cells},
                  key=lambda c: (-len(c), sorted(c)))
    banks = []
    for cs in sets:
        if any(cs <= b for b in banks):
            continue
        fits = [b for b in banks if len(b | cs) <= 14]
        if fits:
            min(fits, key=lambda b: (len(b | cs) - len(b), sorted(b))).update(cs)
        elif len(banks) < len(ICON_BANKS):
            banks.append(set(cs))
        else:
            raise SystemExit("player icons need more than 3 palette banks")
    banks = [sorted(b) for b in banks]
    out, cell_bank = [], []
    for c in cells:
        used = {v for row in c for v in row if v is not None}
        b = next(i for i, bank in enumerate(banks) if used <= set(bank))
        out.append([[0 if v is None else banks[b].index(v) + 1 for v in row] for row in c])
        cell_bank.append(ICON_BANKS[b])
    palette = []
    for b in range(len(ICON_BANKS)):
        colours = banks[b] if b < len(banks) else []
        palette.append(colours + [0] * (14 - len(colours)))
    return out, cell_bank, palette

ICON_CELLS, ICON_CELL_BANK, ICON_PALETTE = None, None, None

# ------------------------------------------------------------ sprite buttons
# Touch buttons are sprites on the touch screen, so they can sit a few pixels
# off the 8-pixel text grid and frame a label evenly. Three 8x16 pieces (left
# end, middle, right end); 13 rows high. Sprite palette: 1 fill, 2 edge,
# 3 highlight, 4 shadow.
BTN_LEFT = ["..EEEEEE", ".EHHHHHH", "EHFFFFFF"] + ["EFFFFFFF"] * 8 + [".ESSSSSS", "..EEEEEE"]
BTN_MID = ["EEEEEEEE", "HHHHHHHH"] + ["FFFFFFFF"] * 9 + ["SSSSSSSS", "EEEEEEEE"]

def button_cells():
    key = {'.': 0, 'F': 1, 'E': 2, 'H': 3, 'S': 4}
    def shape(rows):
        rows = [[key[ch] for ch in r] for r in rows] + [[0] * 8] * (16 - len(rows))
        return [rows[0:8], rows[8:16]]
    right = [r[::-1] for r in BTN_LEFT]
    return shape(BTN_LEFT) + shape(BTN_MID) + shape(right)

def _lum(c):
    def ch(v):
        v /= 255
        return v / 12.92 if v <= 0.03928 else ((v + 0.055) / 1.055) ** 2.4
    return 0.2126 * ch(c[0]) + 0.7152 * ch(c[1]) + 0.0722 * ch(c[2])

def _contrast(a, b):
    la, lb = sorted((_lum(a), _lum(b)), reverse=True)
    return (la + 0.05) / (lb + 0.05)

def _blend(a, b, t):
    return tuple(int(round(a[i] + (b[i] - a[i]) * t)) for i in range(3))

def button_colours(th):
    """Fill, edge, highlight, shadow for normal and pressed buttons: the fill
    is the touch-screen felt pushed away from the text colour until the label
    reads clearly (contrast 4.5:1), the edge is the theme's accent colour."""
    text, felt, edge = th["text_bottom"], th["felt_bottom"][0], th["arrow"][0]
    target = (0, 0, 0) if _lum(text) > 0.35 else (255, 255, 255)
    t, fill = 0.3, _blend(felt, target, 0.3)
    while _contrast(text, fill) < 4.5 and t < 0.95:
        t += 0.05
        fill = _blend(felt, target, t)
    pressed = _blend(fill, edge, 0.35)
    if _contrast(text, pressed) < 3.0:
        pressed = _blend(fill, target, 0.5)
    def four(f):
        return [f, edge, _blend(f, (255, 255, 255), 0.22), _blend(f, (0, 0, 0), 0.35)]
    return four(fill) + four(pressed)

# ------------------------------------------------------- painted scenes
SCENE_BANK_FIRST, SCENE_BANK_COUNT = 7, 8

def build_scene(images, cell_base):
    """Turn full-screen RGB pictures into 4bpp cells, palette banks 7-14 and
    one tile map per picture. Each 8x8 cell uses one bank of 14 colours."""
    grids = []
    for img in images:
        grid = []
        for cy in range(24):
            for cx in range(32):
                grid.append(tuple(rgb15(*img[cy * 8 + y][cx * 8 + x]) for y in range(8) for x in range(8)))
        grids.append(grid)
    sets = sorted({frozenset(cell) for grid in grids for cell in grid}, key=lambda c: (-len(c), sorted(c)))
    banks = []
    for cs in sets:
        if any(cs <= b for b in banks):
            continue
        fits = [b for b in banks if len(b | cs) <= 14]
        if fits:
            best = min(fits, key=lambda b: (len(b | cs) - len(b), sorted(b)))
            best |= cs
        elif len(banks) < SCENE_BANK_COUNT and len(cs) <= 14:
            banks.append(set(cs))
        else:
            raise SystemExit(f"scene needs more than {SCENE_BANK_COUNT} palette banks of 14 colours")
    banks = [sorted(b) for b in banks]
    cells, index, maps = [], {}, []
    for grid in grids:
        m = []
        for cell in grid:
            bank = next(i for i, b in enumerate(banks) if set(cell) <= set(b))
            px = tuple(banks[bank].index(v) + 1 for v in cell)
            if px not in index:
                index[px] = len(cells)
                cells.append([list(px[y * 8:(y + 1) * 8]) for y in range(8)])
            m.append((cell_base + index[px]) | ((SCENE_BANK_FIRST + bank) << 12))
        maps.append(m)
    palette = []
    for b in range(SCENE_BANK_COUNT):
        colours = banks[b] if b < len(banks) else []
        palette += colours + [0] * (14 - len(colours))
    return cells, maps, palette

SCENE_VARIANTS = ("game", "title", "plain")   # top-screen maps, in TILEART_SCENE_MAP_* order

def scene_keys():
    """Deluxe scenes in the order their themes first appear."""
    keys = []
    for th in THEMES:
        if th.get("scene") and th["scene"] not in keys:
            keys.append(th["scene"])
    return keys

def scene_images(key):
    """(top pictures for game/title/plain, bottom picture) of one scene.
    Sakura Sunset (v26) predates the title variant: its title screen is the
    plain scene, as before."""
    mod = importlib.import_module("scene_" + key)
    if key == "sakura":
        plain = mod.top_scene(False)
        return [mod.top_scene(True), plain, plain], mod.bottom_scene()
    return [mod.top_scene(v) for v in SCENE_VARIANTS], mod.bottom_scene()

def bg_lead_cells():
    """BG2 (the back layer) starts with the same cells on both screens:
    transparent, then the felt patterns. A deluxe scene's cells are loaded
    after them when its theme is chosen (one scene in video memory at a time)."""
    return [[[T] * 8 for _ in range(8)]] + felt_cells()

def build_scenes():
    base = len(bg_lead_cells())
    out = []
    for key in scene_keys():
        tops, bottom = scene_images(key)
        top_cells, top_maps, top_pal = build_scene(tops, base)
        bot_cells, bot_maps, bot_pal = build_scene([bottom], base)
        for cells in (top_cells, bot_cells):
            if base + len(cells) > 1024:
                raise SystemExit(f"scene {key} needs {len(cells)} cells; only {1024 - base} fit")
        out.append(dict(key=key, cells=(top_cells, bot_cells), top_maps=top_maps,
                        bottom_map=bot_maps[0], palette=(top_pal, bot_pal)))
    return out

# ------------------------------------------------------------------- logo
LOGO_GLYPHS = {
    'M': ["#...#", "##.##", "#.#.#", "#.#.#", "#...#", "#...#", "#...#"],
    'A': [".###.", "#...#", "#...#", "#####", "#...#", "#...#", "#...#"],
    'H': ["#...#", "#...#", "#...#", "#####", "#...#", "#...#", "#...#"],
    'J': BIG['J'], 'S': BIG['S'],
    'D': ["####.", "#...#", "#...#", "#...#", "#...#", "#...#", "####."],
}
LOGO_SCALE = 4

def logo():
    """'MAHJ DS' in chunky 4x-scaled letters: gold fill, cream top highlight,
    dark outline and drop shadow. Uses tile colour slots, so it follows the theme."""
    text, gap, space = "MAHJ DS", 4, 12
    widths = [space if ch == ' ' else 5 * LOGO_SCALE for ch in text]
    content = sum(widths) + gap * (len(text) - 1) + 3      # + outline and shadow
    w = (content + 4 + 15) // 16 * 16                     # even cell count: centres on the screen
    h = 7 * LOGO_SCALE + 6
    h = (h + 7) // 8 * 8
    fill = [[False] * w for _ in range(h)]
    x0 = (w - content) // 2 + 1
    for ch, cw in zip(text, widths):
        if ch != ' ':
            for gy, row in enumerate(LOGO_GLYPHS[ch]):
                for gx, v in enumerate(row):
                    if v == '#':
                        for yy in range(LOGO_SCALE):
                            for xx in range(LOGO_SCALE):
                                fill[2 + gy * LOGO_SCALE + yy][x0 + gx * LOGO_SCALE + xx] = True
        x0 += cw + gap
    c = [[T] * w for _ in range(h)]
    for y in range(h):          # drop shadow, 2 px down-right
        for x in range(w):
            if y >= 2 and x >= 2 and fill[y - 2][x - 2]:
                c[y][x] = OUT
    for y in range(h):          # outline
        for x in range(w):
            if not fill[y][x] and any(0 <= y + dy < h and 0 <= x + dx < w and fill[y + dy][x + dx]
                                      for dy in (-1, 0, 1) for dx in (-1, 0, 1)):
                c[y][x] = OUT
    for y in range(h):          # body with a highlight on top edges
        for x in range(w):
            if fill[y][x]:
                c[y][x] = FACE if (y == 0 or not fill[y - 1][x]) else GOLD
    return c

LOGO = logo()
LOGO_W_CELLS, LOGO_H_CELLS = len(LOGO[0]) // 8, len(LOGO) // 8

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
    if scale == 1:      # the logo, card glyphs and small icons live on the top screen
        cells += cells_of(LOGO, 1)
        cells += card_cells()
        cells += misc_cells()
    cells += ICON_CELLS                             # player icons on both screens (1x)
    return cells

SLOTS = ["OUT", "FACE", "SHADE", "SIDE", "BACK", "BACKDK", "BLUE", "RED", "GREEN", "GREENDK",
         "NAVY", "PINK", "GOLD", "SKY"]

def theme_banks(th):
    """The five palette banks of a theme: 1 tiles, 2 cursor, 3 lit, 4/5 interface."""
    base = {i + 1: th["tile"][s] for i, s in enumerate(SLOTS)}
    cur = dict(base); cur[FACE], cur[SHADE], cur[SIDE] = th["cursor"]
    lit = dict(base); lit[FACE], lit[SHADE], lit[SIDE] = th["lit"]
    def ui(felt):
        w = th["wood"]
        return {U_WOODDK: w[0], U_WOOD: w[1], U_WOODLT: w[2], U_WOODHI: w[3],
                U_FELT: felt[0], U_FELTLT: felt[1], U_ARROW: th["arrow"][0], U_ARROWDK: th["arrow"][1]}
    return {1: base, 2: cur, 3: lit, 4: ui(th["felt_top"]), 5: ui(th["felt_bottom"])}

def rgb15(r, g, b):
    return (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10)

def c_words(name, cells):
    words = [w for cell in cells for w in pack(cell)]
    lines = []
    for i in range(0, len(words), 8):
        lines.append("    " + ", ".join(f"0x{w:08X}" for w in words[i:i + 8]) + ",")
    return f"const u32 {name}[{len(words)}] = {{\n" + "\n".join(lines) + "\n};\n"

def c_u16(name, values):
    lines = ["    " + ", ".join(f"0x{v:04X}" for v in values[i:i + 12]) + "," for i in range(0, len(values), 12)]
    return f"const u16 {name}[{len(values)}] = {{\n" + "\n".join(lines) + "\n};\n\n"

def scene_tables(scenes):
    """C arrays of every scene, then the tileart_scene table (identical maps,
    like Sakura's title and plain views, are written once)."""
    text, rows, maps = "", [], {}
    def map_name(name, values):
        nonlocal text
        key = tuple(values)
        if key not in maps:
            maps[key] = name
            text += "static " + c_u16(name, values)
        return maps[key]
    for sc in scenes:
        k = sc["key"]
        for side, cells in zip(("top", "bottom"), sc["cells"]):
            text += "static " + c_words(f"scene_{k}_{side}_cells", cells) + "\n"
            text += "static " + c_u16(f"scene_{k}_{side}_palette", sc["palette"][side == "bottom"])
        top = [map_name(f"scene_{k}_top_{v}", m) for v, m in zip(SCENE_VARIANTS, sc["top_maps"])]
        bottom = map_name(f"scene_{k}_bottom", sc["bottom_map"])
        rows.append(f'    {{"{k}", {{scene_{k}_top_cells, scene_{k}_bottom_cells}}, '
                    f'{{{len(sc["cells"][0])}, {len(sc["cells"][1])}}},\n'
                    f'     {{{", ".join(top)}}}, {bottom},\n'
                    f'     {{scene_{k}_top_palette, scene_{k}_bottom_palette}}}},')
    return text + "const TileArtScene tileart_scene[TILEART_SCENE_COUNT] = {\n" + "\n".join(rows) + "\n};\n\n"

def generate():
    global ICON_CELLS, ICON_CELL_BANK, ICON_PALETTE
    if ICON_CELLS is None:
        ICON_CELLS, ICON_CELL_BANK, ICON_PALETTE = build_icons()
    small, big = build_set(1), build_set(2)
    lead, scenes = bg_lead_cells(), build_scenes()
    assert len(small) <= 1024 and len(big) <= 1024
    scene_index = {sc["key"]: i for i, sc in enumerate(scenes)}
    n_faces = len(FACES)
    ui_base_small = 1 + n_faces * 6
    logo_base = ui_base_small + len(UI_NAMES)
    card_base = logo_base + LOGO_W_CELLS * LOGO_H_CELLS
    misc_base = card_base + len(CARD_INKS) * len(CARD_CHARS) + 3
    small_icon_base = misc_base + len(MISC_NAMES)
    big_icon_base = 1 + n_faces * 24 + len(UI_NAMES)
    assert small[small_icon_base] == ICON_CELLS[0] and big[big_icon_base] == ICON_CELLS[0]
    header = f"""#ifndef MAHJDS_TILE_ART_H
#define MAHJDS_TILE_ART_H
/* Generated by tools/build_tile_art.py - do not edit by hand. */
#include <nds.h>

#define TILEART_FACE_COUNT     {n_faces}
#define TILEART_THEME_COUNT    {len(THEMES)}
#define TILEART_SMALL_CELLS_PER_FACE 6    /* 16 x 24 px = 2 x 3 cells */
#define TILEART_BIG_CELLS_PER_FACE  24    /* 32 x 48 px = 4 x 6 cells */
#define TILEART_SMALL_UI_BASE  {ui_base_small}
#define TILEART_BIG_UI_BASE    {1 + n_faces * 24}
#define TILEART_SMALL_LOGO_BASE {logo_base}
/* Card list: cell = CARD_BASE + ink * TILEART_CARD_CHAR_COUNT + index of the
   character in TILEART_CARD_CHARS; then a blank strip cell and two end caps. */
#define TILEART_SMALL_CARD_BASE {card_base}
#define TILEART_CARD_CHARS     "{CARD_CHARS}"
#define TILEART_CARD_CHAR_COUNT {len(CARD_CHARS)}
#define TILEART_CARD_INK_COUNT {len(CARD_INKS)}
#define TILEART_CARD_BLANK     (TILEART_SMALL_CARD_BASE + {len(CARD_INKS) * len(CARD_CHARS)})
#define TILEART_CARD_CAP_L     (TILEART_CARD_BLANK + 1)
#define TILEART_CARD_CAP_R     (TILEART_CARD_BLANK + 2)
/* Small 8x8 icons (top screen, tile palette bank 1). */
#define TILEART_SMALL_MISC_BASE {misc_base}
""" + "".join(f"#define TILEART_MISC_{n:<6} (TILEART_SMALL_MISC_BASE + {i})\n" for i, n in enumerate(MISC_NAMES)) + f"""
/* Player icons: 14 of them, 2 x 3 cells each at 16 x 24 px, on both screens.
   Each cell's palette bank is in tileart_icon_cell_bank (0, 6 or 15). */
#define TILEART_ICON_COUNT      {len(player_icons.ICONS)}
#define TILEART_ICON_PEOPLE     {len(player_icons.PEOPLE)}
#define TILEART_SMALL_ICON_BASE {small_icon_base}
#define TILEART_BIG_ICON_BASE   {big_icon_base}
extern const u8 tileart_icon_cell_bank[TILEART_ICON_COUNT * 6];
extern const u16 tileart_icon_palette[3][14];   /* banks 0, 6, 15 */
extern const char *const tileart_icon_name[TILEART_ICON_COUNT];
/* Touch-button sprites: 3 pieces of 8 x 16 (2 cells each), and per theme the
   sprite colours 1-4 for a normal [0..3] and a pressed [4..7] button. */
#define TILEART_BUTTON_CELLS 6
extern const u32 tileart_button[TILEART_BUTTON_CELLS * 8];
extern const u16 tileart_theme_button[TILEART_THEME_COUNT][8];
#define TILEART_LOGO_W_CELLS   {LOGO_W_CELLS}
#define TILEART_LOGO_H_CELLS   {LOGO_H_CELLS}
#define TILEART_SMALL_CELLS    {len(small)}
#define TILEART_BIG_CELLS      {len(big)}
""" + "".join(f"#define TILEART_UI_{n:<15} {i}\n" for i, n in enumerate(UI_NAMES)) + \
    "".join(f"#define TILEART_FACE_{n.upper().replace(' ', '_'):<13} {i}\n"
            for i, n in enumerate(FACE_NAMES) if not n[0].isdigit()) + f"""
#define TILEART_BANK_FIRST 1
#define TILEART_BANK_COUNT 5

/* Back layer (BG2) cells: 0 transparent, 1 + TILEART_FELT_* the felt patterns
   (the same on both screens), then from TILEART_SCENE_CELL_BASE the cells of
   the chosen deluxe theme's painted scene, loaded when the theme changes. */
""" + "".join(f"#define TILEART_FELT_{n.upper():<9} {i}\n" for i, n in enumerate(FELT_PATTERNS)) + f"""#define TILEART_BG_LEAD_CELLS   {len(lead)}
#define TILEART_SCENE_CELL_BASE {len(lead)}
#define TILEART_SCENE_MAX_CELLS (1024 - TILEART_SCENE_CELL_BASE)
#define TILEART_SCENE_BANK_FIRST {SCENE_BANK_FIRST}
#define TILEART_SCENE_BANK_COUNT {SCENE_BANK_COUNT}
#define TILEART_SCENE_COUNT     {len(scenes)}
/* Top-screen scene maps: with the table's text panels, with the title
   screen's panels, and with no panels (dimmed behind the card and setup). */
#define TILEART_SCENE_MAP_GAME  0
#define TILEART_SCENE_MAP_TITLE 1
#define TILEART_SCENE_MAP_PLAIN 2
extern const u32 tileart_bg_lead[TILEART_BG_LEAD_CELLS * 8];
typedef struct {{
    const char *key;               /* tools/scene_<key>.py */
    const u32 *cells[2];           /* [0] top screen, [1] touch screen (4bpp cells) */
    u16 cell_count[2];
    const u16 *top_map[3];         /* TILEART_SCENE_MAP_*: 32 x 24 entries, bank in the top 4 bits */
    const u16 *bottom_map;
    const u16 *palette[2];         /* colours 1-14 of banks 7-14, per screen */
}} TileArtScene;
extern const TileArtScene tileart_scene[TILEART_SCENE_COUNT];
/* Per theme: 0 = felt pattern, else 1 + its index in tileart_scene. */
extern const u8 tileart_theme_scene[TILEART_THEME_COUNT];

extern const u32 tileart_small[{len(small) * 8}];
extern const u32 tileart_big[{len(big) * 8}];
/* Per theme: colours 1-14 of banks 1-5, in order. */
extern const u16 tileart_theme_palette[TILEART_THEME_COUNT][5 * 14];
/* Per theme, [0] top screen, [1] bottom screen. */
extern const u16 tileart_theme_text[TILEART_THEME_COUNT][2];      /* text colour */
extern const u16 tileart_theme_backdrop[TILEART_THEME_COUNT][2];  /* felt colour */
extern const u8  tileart_theme_felt[TILEART_THEME_COUNT][2];      /* TILEART_FELT_* */
extern const char *const tileart_theme_name[TILEART_THEME_COUNT];

#endif
"""
    pal_rows, text_rows, back_rows, felt_rows, names = [], [], [], [], []
    for th in THEMES:
        b = theme_banks(th)
        vals = [rgb15(*b[bank].get(i, (0, 0, 0))) for bank in range(1, 6) for i in range(1, 15)]
        pal_rows.append("    {" + ", ".join(f"0x{v:04X}" for v in vals) + "},")
        text_rows.append(f"    {{0x{rgb15(*th['text_top']):04X}, 0x{rgb15(*th['text_bottom']):04X}}},")
        back_rows.append(f"    {{0x{rgb15(*th['felt_top'][0]):04X}, 0x{rgb15(*th['felt_bottom'][0]):04X}}},")
        felt_rows.append(f"    {{{FELT_PATTERNS.index(th['pattern_top'])}, {FELT_PATTERNS.index(th['pattern_bottom'])}}},"
                         f"  /* {th['name']} */")
        names.append(f'    "{th["name"]}",')
    body_c = ("/* Generated by tools/build_tile_art.py - do not edit by hand. */\n"
              '#include "tile_art.h"\n\n' + c_words("tileart_small", small) + "\n" +
              c_words("tileart_big", big) + "\n" +
              "const u16 tileart_theme_palette[TILEART_THEME_COUNT][5 * 14] = {\n" + "\n".join(pal_rows) + "\n};\n\n" +
              "const u16 tileart_theme_text[TILEART_THEME_COUNT][2] = {\n" + "\n".join(text_rows) + "\n};\n\n" +
              "const u16 tileart_theme_backdrop[TILEART_THEME_COUNT][2] = {\n" + "\n".join(back_rows) + "\n};\n\n" +
              "const u8 tileart_theme_felt[TILEART_THEME_COUNT][2] = {\n" + "\n".join(felt_rows) + "\n};\n\n" +
              "const char *const tileart_theme_name[TILEART_THEME_COUNT] = {\n" + "\n".join(names) + "\n};\n\n" +
              "const u8 tileart_theme_scene[TILEART_THEME_COUNT] = {" +
              ", ".join(str(scene_index[th["scene"]] + 1) if th.get("scene") else "0" for th in THEMES) + "};\n\n" +
              c_words("tileart_bg_lead", lead) + "\n" + scene_tables(scenes) +
              "const u8 tileart_icon_cell_bank[TILEART_ICON_COUNT * 6] = {" +
              ", ".join(str(b) for b in ICON_CELL_BANK) + "};\n\n" +
              "const u16 tileart_icon_palette[3][14] = {\n" +
              "".join("    {" + ", ".join(f"0x{v:04X}" for v in row) + "},\n" for row in ICON_PALETTE) + "};\n\n" +
              "const char *const tileart_icon_name[TILEART_ICON_COUNT] = {" +
              ", ".join(f'"{n}"' for n in player_icons.NAMES) + "};\n\n" +
              c_words("tileart_button", button_cells()) + "\n" +
              "const u16 tileart_theme_button[TILEART_THEME_COUNT][8] = {\n" +
              "".join("    {" + ", ".join(f"0x{rgb15(*c):04X}" for c in button_colours(th)) + "},\n" for th in THEMES) +
              "};\n")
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
          f"(small set {len(build_set(1))} cells, big set {len(build_set(2))} cells, "
          f"{len(player_icons.ICONS)} player icons).")

if __name__ == "__main__":
    main()
