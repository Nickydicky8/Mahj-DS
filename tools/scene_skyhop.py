"""Sky Hopper: a deluxe theme in the spirit of bright 8-bit side-scrolling
platformers - an original scene (no characters, items or level designs
from any game): blue sky, puffy clouds, rolling hills, floating grassy
platforms with gold coins, and earthy soil on the touch screen."""
import scene_kit as k

SKY = [(84, 140, 248), (104, 156, 252), (124, 172, 252), (148, 188, 252), (172, 204, 252)]
SKY_STOPS = [0, 40, 80, 112, 140]
CLOUD, CLOUD_SH, CLOUD_DK = (252, 252, 252), (212, 230, 252), (172, 200, 244)
HILL_FAR, HILL_FAR_HI = (112, 196, 120), (152, 220, 144)
HILL, HILL_HI, HILL_DK = (60, 164, 72), (104, 200, 96), (36, 120, 52)
GRASS, GRASS_HI, GRASS_DK = (72, 184, 64), (144, 224, 96), (36, 128, 44)
SOIL, SOIL_DK, SOIL_LT, PEBBLE = (176, 112, 56), (120, 72, 36), (208, 148, 88), (232, 196, 140)
COIN, COIN_DK, COIN_HI = (248, 196, 40), (184, 120, 16), (255, 244, 176)
BIRD = (52, 60, 92)
PANEL = ((22, 30, 74), (40, 52, 108), (252, 252, 252), (172, 200, 244))   # fill, hi, rim, rim dark


def cloud(img, cx, cy, size):
    puffs = [(cx, cy, size), (cx - size * 0.9, cy + size * 0.3, size * 0.7),
             (cx + size * 0.9, cy + size * 0.25, size * 0.75), (cx + size * 0.35, cy - size * 0.4, size * 0.7)]
    base = cy + size * 0.75
    for px, py, r in puffs:
        k.disc(img, px, py, r + 1, CLOUD_DK)
    for px, py, r in puffs:
        k.disc(img, px, py, r, lambda x, y: CLOUD_SH if y > base - 3 else CLOUD)
    for x in range(int(cx - size * 1.6), int(cx + size * 1.7)):
        for y in range(int(base - 2), int(base + 1)):
            if img[max(0, min(191, y))][max(0, min(255, x))] in (CLOUD, CLOUD_SH):
                k.put(img, x, y, CLOUD_SH)


def platform(img, x0, y0, width):
    k.rect(img, x0, y0, x0 + width, y0 + 3, GRASS)
    for x in range(x0, x0 + width + 1):
        k.put(img, x, y0 - 1, GRASS_HI if x % 3 else GRASS)
        k.put(img, x, y0 + 4, GRASS_DK)
    k.rect(img, x0 + 2, y0 + 5, x0 + width - 2, y0 + 13, SOIL)
    for x in range(x0 + 2, x0 + width - 1):
        k.put(img, x, y0 + 14, SOIL_DK)
        if (x * 7) % 11 == 0:
            k.put(img, x, y0 + 8, PEBBLE)
            k.put(img, x + 1, y0 + 11, SOIL_DK)
    for x in (x0 + 4, x0 + width - 6):                     # rounded underside
        k.rect(img, x, y0 + 15, x + 2, y0 + 16, SOIL_DK)


def coin(img, cx, cy):
    k.ellipse(img, cx, cy, 3.5, 5, COIN_DK)
    k.ellipse(img, cx, cy, 2.5, 4, COIN)
    k.rect(img, cx - 1, cy - 3, cx - 1, cy - 1, COIN_HI)
    k.rect(img, cx + 1, cy - 2, cx + 1, cy + 3, COIN_DK)


def top_scene(variant="game"):
    img = k.blank()
    nxt = k.rng(77)
    for y in range(k.H):
        for x in range(k.W):
            img[y][x] = k.gradient(y, x, SKY_STOPS, SKY)
    for cx, cy, s in [(40, 22, 11), (150, 14, 9), (222, 40, 12), (100, 58, 8), (190, 86, 7), (24, 92, 7)]:
        cloud(img, cx, cy, s)
    # far hills, then near rolling hills with a lit edge
    for x in range(k.W):
        top = 128 + k.wave(x, 120, 10, 0.6) + k.wave(x, 47, 4)
        for y in range(int(top), k.H):
            img[y][x] = HILL_FAR_HI if y < top + 2 else HILL_FAR
    for x in range(k.W):
        top = 146 + k.wave(x, 90, 9, 2.0) + k.wave(x, 33, 3, 1.0)
        for y in range(int(top), k.H):
            img[y][x] = HILL_HI if y < top + 2 else (HILL_DK if (x + y) % 13 == 0 else HILL)
    # floating platforms with coins in arcs above them
    for x0, y0, w, coins in [(150, 92, 52, 5), (22, 112, 40, 3), (196, 132, 46, 4), (92, 124, 34, 3)]:
        platform(img, x0, y0, w)
        for c in range(coins):
            t = (c + 0.5) / coins
            coin(img, x0 + 4 + t * (w - 8), y0 - 10 - 10 * (1 - (2 * t - 1) ** 2))
    # ground: grass edge over soil with pebbles
    for x in range(k.W):
        top = 172 + (1 if (x // 6) % 2 else 0)
        for y in range(top, k.H):
            if y < top + 2:
                c = GRASS_HI if y == top else GRASS
            elif y < top + 4:
                c = GRASS_DK if y == top + 2 else SOIL_DK
            else:
                c = SOIL_LT if (x * 5 + y * 3) % 23 == 0 else SOIL
            img[y][x] = c
    for _ in range(5):                                       # birds
        x, y = 30 + nxt(200), 30 + nxt(50)
        for dx, dy in ((0, 0), (1, 1), (2, 0), (-1, -1), (3, -1)):
            k.put(img, x + dx, y + dy, BIRD)
    return k.finish_top(img, variant, PANEL)


def bottom_scene():
    img = k.blank()
    for y in range(k.H):
        for x in range(k.W):
            c = k.gradient(y, x, [0, 96, 191], [(132, 82, 42), (108, 64, 32), (84, 50, 24)])
            # layered soil with stones and roots
            if (x * 13 + y * 7) % 97 == 0:
                c = PEBBLE
            elif (x + 2 * y) % 41 == 0:
                c = SOIL_DK
            img[y][x] = c
    for cx, cy, r in [(12, 40, 6), (244, 70, 7), (8, 150, 5), (248, 130, 5), (30, 104, 4)]:
        k.ellipse(img, cx, cy, r + 2, r, SOIL_DK)
        k.ellipse(img, cx - 1, cy - 1, r, r - 2, (200, 170, 130))
    k.bottom_header(img, PANEL)
    return img
