"""Sakura Sunset: the deluxe theme's painted scenes, drawn in pure Python.

Three 256 x 192 pictures (RGB tuples), used by tools/build_tile_art.py:
  top_scene(panels=True)   the table screen: dusk sky, cherry tree, setting
                           sun, mountains, a pagoda on a hill and a lake, with
                           dark gold-trimmed panels where the game prints text
  top_scene(panels=False)  the same scene without panels (title screen; dimmed
                           behind the card list)
  bottom_scene()           the touch screen: plum lacquer with a wave pattern,
                           blossom sprigs and text panels

The panel positions follow the text layout in source/render.c/render.h (cells
are 8 x 8 pixels; the text layer sits 1 pixel down and right): the banner on
row 0 (columns 9-31), player panels for rows 1, 4, 7 and 17 (name and tile
count on the first two rows, columns 0-8), the discard line on row 10, and
the message line plus starred hands on rows 20-23; on the touch screen the
prompt rows 0-1.
"""
import math

W, H = 256, 192

# ------------------------------------------------------------------ colours
SKY = [(22, 16, 50), (34, 22, 68), (50, 28, 86), (72, 34, 100), (98, 42, 108),
       (128, 54, 112), (160, 72, 114), (190, 98, 116)]
SKY_STOPS = [0, 24, 46, 64, 80, 92, 102, 112]
STAR, STAR_DIM = (232, 222, 255), (150, 140, 204)
SUN_TOP, SUN_MID, SUN_LOW = (255, 214, 150), (252, 172, 124), (232, 118, 112)
FAR, FAR_HI = (94, 50, 108), (128, 70, 124)
NEAR, NEAR_HI = (62, 32, 84), (90, 48, 104)
HILL = (40, 22, 58)
WATER = [(48, 30, 84), (38, 24, 72), (28, 18, 58)]
REFLECT, REFLECT_DIM = (232, 146, 124), (150, 80, 116)
PAGODA, ROOF_RIM, WINDOW = (26, 14, 40), (122, 66, 108), (255, 198, 112)
BARK, BARK_HI = (52, 26, 40), (84, 44, 60)
BLOSSOM = [(255, 192, 214), (244, 148, 186), (206, 100, 156), (146, 62, 124)]
BLOSSOM_HI = (255, 240, 246)
PANEL, PANEL_HI, GOLD, GOLD_DK = (24, 14, 40), (36, 22, 58), (220, 176, 96), (140, 98, 58)
PLUM = [(64, 26, 70), (54, 22, 62), (44, 18, 54), (36, 14, 46)]
WAVE = (80, 38, 88)

BAYER = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]


def _rng(seed):
    state = [seed & 0xFFFFFFFF]
    def nxt(n):
        state[0] = (state[0] * 1103515245 + 12345) & 0x7FFFFFFF
        return (state[0] >> 8) % n
    return nxt


def _gradient(y, x, stops, colours):
    """Ordered-dither between colour bands (retro look, few colours)."""
    for i in range(len(stops) - 1):
        if y < stops[i + 1]:
            t = (y - stops[i]) / (stops[i + 1] - stops[i])
            return colours[i + 1] if t * 16 > BAYER[y % 4][x % 4] + 0.5 else colours[i]
    return colours[-1]


def _blank(colour=(0, 0, 0)):
    return [[colour] * W for _ in range(H)]


def _put(img, x, y, c):
    if 0 <= x < W and 0 <= y < H:
        img[y][x] = c


def _disc(img, cx, cy, r, colour_at):
    for y in range(int(cy - r) - 1, int(cy + r) + 2):
        for x in range(int(cx - r) - 1, int(cx + r) + 2):
            if (x - cx) ** 2 + (y - cy) ** 2 <= r * r:
                c = colour_at(x, y)
                if c:
                    _put(img, x, y, c)


def _blossom_cluster(img, cx, cy, r, nxt):
    """A billowing cloud of blossoms: overlapping puffs lit from the top left,
    darker underneath, speckled with single flowers."""
    puffs = [(cx, cy, r * 0.62)]
    for k in range(7):
        a = k * 0.9 + nxt(60) / 100.0
        puffs.append((cx + math.cos(a) * r * 0.55, cy + math.sin(a) * r * 0.42, r * (0.34 + nxt(22) / 100.0)))
    puffs.sort(key=lambda p: -p[1])                  # lower puffs first, upper ones on top
    for bx, by, br in puffs:
        for y in range(int(by - br) - 1, int(by + br) + 2):
            for x in range(int(bx - br) - 1, int(bx + br) + 2):
                nx, ny = (x - bx) / br, (y - by) / br
                d2 = nx * nx + ny * ny
                if d2 > 1:
                    continue
                light = -(nx * 0.55 + ny * 0.85) + (1 - d2) * 0.6 + (BAYER[y % 4][x % 4] - 7.5) / 40.0
                c = BLOSSOM[0] if light > 0.55 else BLOSSOM[1] if light > 0.05 else \
                    BLOSSOM[2] if light > -0.45 else BLOSSOM[3]
                if c == BLOSSOM[0] and (x * 5 + y * 3) % 7 == 0:
                    c = BLOSSOM[1]
                _put(img, x, y, c)
    for _ in range(int(r * 0.8)):                    # single flowers
        x, y = cx + nxt(int(2 * r)) - r, cy + nxt(int(1.6 * r)) - int(0.8 * r)
        if (x - cx) ** 2 + ((y - cy) * 1.2) ** 2 < r * r * 0.8:
            for dx, dy in ((0, 0), (1, 0), (-1, 0), (0, 1), (0, -1)):
                _put(img, x + dx, y + dy, BLOSSOM_HI if (dx, dy) == (0, 0) else BLOSSOM[0])


def _branch(img, x0, y0, x1, y1, w0, w1):
    steps = int(max(abs(x1 - x0), abs(y1 - y0))) + 1
    for i in range(steps + 1):
        t = i / steps
        x, y = x0 + (x1 - x0) * t, y0 + (y1 - y0) * t
        w = w0 + (w1 - w0) * t
        for dy in range(-int(w), int(w) + 1):
            for dx in range(-int(w), int(w) + 1):
                if dx * dx + dy * dy <= w * w:
                    _put(img, int(x + dx), int(y + dy), BARK_HI if dx < 0 and dy < 0 else BARK)


def _panel(img, x0, y0, x1, y1, radius=3, top_only=False):
    """Dark panel with a gold rim (inner highlight line under the rim)."""
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            # rounded corners
            cx = x0 + radius if x < x0 + radius else (x1 - radius if x > x1 - radius else x)
            cy = y0 + radius if y < y0 + radius else (y1 - radius if y > y1 - radius else y)
            if (x - cx) ** 2 + (y - cy) ** 2 > radius * radius:
                continue
            edge = (x in (x0, x1) or y in (y0, y1) or (x - cx) ** 2 + (y - cy) ** 2 > (radius - 1) ** 2)
            if top_only:
                edge = y == y0
            if edge:
                c = GOLD if y <= (y0 + y1) // 2 else GOLD_DK
            elif y == y0 + 1 or (top_only and y == y0 + 1):
                c = PANEL_HI
            else:
                c = PANEL
            _put(img, x, y, c)


# ------------------------------------------------------------- top screen
def top_scene(panels=True):
    img = _blank()
    nxt = _rng(2026)
    # Sky with stars.
    for y in range(H):
        for x in range(W):
            img[y][x] = _gradient(y, x, SKY_STOPS, SKY)
    for _ in range(46):
        x, y = nxt(W), nxt(60)
        _put(img, x, y, STAR if nxt(3) == 0 else STAR_DIM)
    # Setting sun with retro stripes across its lower half.
    cx, cy, r = 132, 110, 26
    def sun(x, y):
        dy = y - cy
        if dy > -4 and (dy + 40) % 6 >= 6 - (dy + 8) // 6:
            return None
        return _gradient(y - (cy - r), x, [0, 18, 34, 52], [SUN_TOP, SUN_TOP, SUN_MID, SUN_LOW])
    _disc(img, cx, cy, r, sun)
    # Far and near mountain ranges (lit rims face the sun).
    for x in range(W):
        h1 = int(102 + 9 * math.sin(x * 0.034 + 1.2) + 5 * math.sin(x * 0.091) + 2.5 * math.sin(x * 0.23))
        h2 = int(121 + 9 * math.sin(x * 0.027 + 2.6) + 4 * math.sin(x * 0.12 + 1) + 2 * math.sin(x * 0.33))
        for y in range(h1, 142):
            img[y][x] = FAR_HI if y == h1 else FAR
        for y in range(h2, 142):
            img[y][x] = NEAR_HI if y == h2 and x < cx + 40 else NEAR
    # Lake with the sun's reflection.
    for y in range(142, H):
        for x in range(W):
            img[y][x] = _gradient(y - 142, x, [0, 20, 44], WATER)
    for y in range(144, 182, 2):
        half = max(3, 26 - (y - 144) // 2)
        for x in range(cx - half, cx + half):
            k = (x * 7 + y * 13) % 11
            if k < 5:
                img[y][x] = REFLECT if abs(x - cx) < half * 0.55 and k < 3 else REFLECT_DIM
    # Wooded hill and pagoda on the right.
    for x in range(162, W):
        top = 128 - 9 * math.exp(-((x - 228) / 26.0) ** 2) + 15 * max(0, (202 - x) / 40.0) ** 1.2
        top -= 2.5 * abs(math.sin(x * 0.45)) + 1.5 * abs(math.sin(x * 0.17 + 1))   # treeline
        for y in range(int(top), H):
            img[y][x] = HILL
    px, base = 226, 132
    tiers = [(24, 10, 36), (20, 9, 32), (16, 8, 27), (12, 8, 22)]
    y = base
    for body_w, body_h, roof_w in tiers:
        for yy in range(y - body_h, y):
            for xx in range(px - body_w // 2, px + body_w // 2):
                _put(img, xx, yy, PAGODA)
        for wx in (px - 4, px + 2):                     # lit windows
            for yy in range(y - body_h + 3, y - 2):
                _put(img, wx, yy, WINDOW); _put(img, wx + 1, yy, WINDOW)
        y -= body_h
        for t in range(4):                              # upturned roof
            half = roof_w // 2 - t
            for xx in range(px - half, px + half + 1):
                _put(img, xx, y - t, ROOF_RIM if t == 3 else PAGODA)
        _put(img, px - roof_w // 2 - 1, y - 1, ROOF_RIM); _put(img, px + roof_w // 2 + 1, y - 1, ROOF_RIM)
        y -= 4
    for yy in range(y - 12, y):                         # spire with rings
        _put(img, px, yy, PAGODA); _put(img, px - 1, yy, PAGODA)
        if yy % 3 == 0:
            _put(img, px - 2, yy, ROOF_RIM); _put(img, px + 1, yy, ROOF_RIM)
    # Cherry tree on the left: trunk, branches and blossom clouds.
    _branch(img, 8, 192, 14, 96, 7, 5)
    _branch(img, 14, 100, 30, 52, 5, 3)
    _branch(img, 26, 64, 84, 26, 3, 1.5)
    _branch(img, 18, 80, 2, 40, 3, 1.5)
    _branch(img, 40, 50, 112, 14, 2, 1)
    for cx_, cy_, r_ in [(24, 34, 20), (54, 22, 18), (88, 18, 15), (6, 52, 14), (112, 10, 11),
                         (40, 52, 13), (72, 38, 11), (130, 4, 8),
                         (38, 14, 14), (72, 26, 13), (100, 6, 10), (12, 22, 12)]:
        _blossom_cluster(img, cx_, cy_, r_, nxt)
    # A sprig reaching in from the top right.
    _branch(img, 258, 6, 200, 20, 3, 1)
    for cx_, cy_, r_ in [(246, 12, 12), (232, 4, 9), (222, 18, 10), (202, 22, 7)]:
        _blossom_cluster(img, cx_, cy_, r_, nxt)
    # Falling petals.
    for _ in range(26):
        x, y = 60 + nxt(190), 30 + nxt(110)
        _put(img, x, y, BLOSSOM[1]); _put(img, x + 1, y, BLOSSOM[0])
    if panels:
        _panel(img, 70, -4, 259, 9)                       # banner (row 0, cols 9-31)
        for row in (1, 4, 7):                             # player panels
            _panel(img, -4, row * 8 - 3, 66, row * 8 + 19)
        _panel(img, -4, 136, 66, 155)                     # your panel (rows 17-18)
        _panel(img, 4, 77, 251, 89, radius=2)             # discard line (row 10)
        _panel(img, -4, 158, 259, 195, top_only=True)     # message + stars (rows 20-23)
    return img


# ---------------------------------------------------------- bottom screen
def bottom_scene():
    img = _blank()
    nxt = _rng(1225)
    for y in range(H):
        for x in range(W):
            img[y][x] = _gradient(y, x, [0, 60, 120, 191], PLUM)
            # seigaiha (overlapping waves): arcs every 16 x 8 pixels
            for ox in (0, 8):
                cx = (x - ox) // 16 * 16 + ox + 8
                cy = (y // 8) * 8 + (8 if ox == 0 else 4)
                d = ((x - cx) ** 2 + ((y - cy) * 2) ** 2) ** 0.5
                if 6.5 <= d < 7.5 and y < cy:
                    img[y][x] = WAVE
    # Blossom sprigs at the corners of the rack area.
    _branch(img, -2, 30, 14, 40, 2, 1)
    _blossom_cluster(img, 6, 36, 7, nxt); _blossom_cluster(img, 14, 46, 5, nxt)
    _branch(img, 258, 96, 244, 110, 2, 1)
    _blossom_cluster(img, 250, 100, 7, nxt); _blossom_cluster(img, 242, 112, 5, nxt)
    _blossom_cluster(img, 2, 130, 6, nxt)
    _panel(img, -4, -4, 259, 18)                          # prompt rows 0-1
    return img
