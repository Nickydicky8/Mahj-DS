"""Espresso Cappuccino: a deluxe theme - an original café table seen from
above: dark wooden planks, a cappuccino with latte-art heart on a saucer, a
small espresso cup with steam, a croissant, coffee beans and a spoon."""
import scene_kit as k

WOOD, WOOD_DK, WOOD_LT = (78, 48, 30), (56, 33, 21), (98, 62, 40)
CREAM, CREAM_SH = (244, 228, 196), (210, 184, 146)
CUP, CUP_SH, CUP_DK = (252, 246, 234), (224, 212, 194), (190, 174, 152)
COFFEE, COFFEE_DK, CREMA = (124, 76, 44), (86, 50, 30), (170, 112, 66)
FOAM, FOAM_LT = (232, 206, 164), (250, 236, 206)
BEAN, BEAN_DK, BEAN_HI = (50, 28, 18), (28, 14, 8), (104, 66, 42)
FLAKY, FLAKY_DK, FLAKY_HI = (212, 146, 66), (160, 98, 38), (242, 190, 104)
STEEL, STEEL_DK = (200, 204, 210), (132, 138, 148)
STEAM = (196, 164, 134)
PANEL = ((34, 20, 14), (58, 36, 26), (232, 206, 164), (150, 98, 60))


def planks(img, phase=0):
    """Horizontal wooden planks (the texture repeats every 16 x 24 pixels)."""
    for y in range(k.H):
        plank = y // 24
        for x in range(k.W):
            c = WOOD
            if y % 24 == 0:
                c = WOOD_DK
            elif y % 24 == 1:
                c = WOOD_LT
            elif (x + plank * 5 + phase) % 16 in (3, 4, 5, 6) and y % 3 == 1:
                c = WOOD_DK if (x + plank) % 2 else WOOD_LT
            elif (x + plank * 9) % 16 == 11 and y % 5 == 2:
                c = WOOD_LT
            img[y][x] = c


def bean(img, x, y, flip=False):
    k.ellipse(img, x, y, 4, 3, BEAN)
    k.ellipse(img, x - 1, y - 1, 2, 1, BEAN_HI)
    for i in range(-3, 4):
        k.put(img, x + i, y + (i // 2 if flip else -(i // 2)), BEAN_DK)


def heart(img, cx, cy, s):
    k.disc(img, cx - s * 0.5, cy - s * 0.3, s * 0.52, FOAM_LT)
    k.disc(img, cx + s * 0.5, cy - s * 0.3, s * 0.52, FOAM_LT)
    for y in range(int(cy - s * 0.3), int(cy + s * 1.0)):
        half = max(0, s * 1.02 - (y - (cy - s * 0.3)) * 0.82)
        for x in range(int(cx - half), int(cx + half) + 1):
            k.put(img, x, y, FOAM_LT)


def cup(img, cx, cy, r, art=True):
    """A cup and saucer seen from above, handle to the right."""
    k.ellipse(img, cx, cy + 1, r + 8, r + 7, CREAM_SH)             # saucer
    k.ellipse(img, cx, cy, r + 7, r + 6, CUP_SH)
    k.ellipse(img, cx, cy - 1, r + 6, r + 5, CUP)
    k.ellipse(img, cx + r + 4, cy, 7, 5, CUP_SH)                   # handle
    k.ellipse(img, cx + r + 4, cy, 4, 2, CUP_SH if False else CREAM_SH)
    k.disc(img, cx, cy, r, CUP_DK)                                 # cup rim
    k.disc(img, cx, cy, r - 1, CUP)
    k.disc(img, cx, cy, r - 3, COFFEE_DK)                          # coffee
    k.disc(img, cx, cy, r - 4, lambda x, y: CREMA if (x - cx) + (y - cy) < -2 else COFFEE)
    if art:
        k.disc(img, cx, cy, r - 7, FOAM)
        heart(img, cx, cy - r * 0.18, r * 0.34)
        k.rect(img, cx - 1, cy + r * 0.25, cx, cy + r * 0.62, COFFEE)   # a stroke through the art


def croissant(img, cx, cy):
    pts = [(-15, 8, 4), (-10, 1, 5), (-4, -3, 6), (3, -4, 7), (10, -2, 6), (15, 4, 5), (17, 10, 4)]
    for dx, dy, r in pts:
        k.disc(img, cx + dx, cy + dy + 1, r + 1, FLAKY_DK)
    for dx, dy, r in pts:
        k.disc(img, cx + dx, cy + dy, r, lambda x, y, dx=dx, dy=dy: FLAKY_HI if (x - cx - dx) + (y - cy - dy) < -3 else FLAKY)
    for dx, dy, r in pts[1:]:
        for t in range(-r + 1, r):
            k.put(img, cx + dx - r + 1, cy + dy + t, FLAKY_DK)


def spoon(img, x0, y0):
    for i in range(24):
        k.put(img, x0 - i, y0 + i // 2, STEEL if i % 3 else STEEL_DK)
        k.put(img, x0 - i, y0 + i // 2 + 1, STEEL_DK)
    k.ellipse(img, x0 + 4, y0 - 2, 5, 3, STEEL)
    k.ellipse(img, x0 + 4, y0 - 2, 3, 2, STEEL_DK)


def steam(img, cx, cy):
    for s in (-4, 3):
        for t in range(0, 20):
            if t % 3 != 2:
                k.put(img, cx + s + k.wave(t, 14, 3, s), cy - t, STEAM)


def top_scene(variant="game"):
    img = k.blank()
    planks(img)
    nxt = k.rng(31)
    # The free parts of the table screen: top right (above the discards) and
    # the strip under them; the middle is covered by the discard tiles.
    for x, y, f in ((132, 20, 0), (142, 27, 1), (118, 62, 1), (240, 66, 0), (126, 142, 0), (236, 146, 1),
                    (84, 146, 0), (100, 150, 1), (252, 22, 1)):
        bean(img, x, y, f)
    title = variant == "title"                       # the logo sits in the middle on the title screen
    if title:
        cup(img, 26, 44, 13)
        spoon(img, 66, 66)
        croissant(img, 30, 148)
    else:
        cup(img, 166, 43, 17)
        spoon(img, 208, 62)
        croissant(img, 188, 142)
    cup(img, 232, 40, 9, art=False)
    steam(img, 232, 22)
    # a few crumbs
    for _ in range(14):
        x, y = 128 + nxt(120), 138 + nxt(18)
        if img[y][x] in (WOOD, WOOD_LT, WOOD_DK):
            k.put(img, x, y, FLAKY_HI)
    return k.finish_top(img, variant, PANEL)


def bottom_scene():
    img = k.blank()
    planks(img, phase=8)
    # darken the table so the tiles stand out: a dithered shade over everything
    for y in range(k.H):
        for x in range(k.W):
            c = img[y][x]
            if (x + y) % 2 == 0 or y % 24 == 0:
                img[y][x] = tuple(int(v * 0.72) for v in c)
    for y in range(k.H):
        for x in range(k.W):
            if (x % 2 + y % 2) % 2 == 1:
                img[y][x] = tuple(int(v * 0.72) for v in WOOD) if img[y][x] == tuple(int(v * 0.72) for v in WOOD_LT) else img[y][x]
    # coffee-cup rings and a few beans
    for cx, cy in ((34, 150), (214, 60)):
        k.ellipse(img, cx, cy, 16, 16, (68, 40, 24))
        k.ellipse(img, cx, cy, 13, 13, (50, 30, 19))
    for x, y, f in ((120, 30, 0), (230, 176, 1), (14, 28, 1), (180, 180, 0)):
        bean(img, x, y, f)
    k.bottom_header(img, PANEL)
    return img
