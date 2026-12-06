"""Meadow Route: a deluxe theme in the spirit of handheld creature-collecting
RPGs seen from above - an original scene (no creatures, items, places or
characters from any game): a sunny route with a sandy path, patches of tall
grass, a white fence, round trees, a pond, flowers and a little cottage."""
import scene_kit as k

GRASS, GRASS_DK, GRASS_LT = (136, 208, 112), (104, 176, 88), (176, 232, 144)
TALL, TALL_DK, TALL_HI = (56, 144, 72), (24, 84, 48), (104, 192, 96)
PATH, PATH_EDGE, PATH_DOT = (236, 216, 160), (200, 172, 112), (216, 192, 136)
TREE, TREE_HI, TREE_DK, TRUNK = TALL, TALL_HI, TALL_DK, (128, 84, 44)
WATER, WATER_LT, WATER_EDGE = (88, 152, 240), (168, 208, 252), (56, 104, 184)
FENCE, FENCE_SH = (248, 248, 232), (176, 200, 168)     # = the panel rim colours
ROOF, ROOF_DK, WALL, WALL_SH, DOOR = (216, 80, 72), (152, 48, 48), FENCE, (216, 192, 136), (128, 84, 44)
FLOWER_R, FLOWER_Y = (240, 88, 104), (252, 216, 72)
PANEL = ((20, 52, 36), (36, 76, 52), (248, 248, 232), (176, 200, 168))


def tree(img, cx, top):
    k.rect(img, cx - 2, top + 16, cx + 1, top + 21, TRUNK)
    k.disc(img, cx, top + 9, 10, TREE_DK)
    k.disc(img, cx, top + 8, 9, lambda x, y: TREE_HI if (x - cx) + (y - top - 8) < -6 else TREE)
    for dx, dy in ((-4, 4), (3, 7), (-1, 11), (5, 2)):
        k.put(img, cx + dx, top + dy, TREE_DK)


def tall_grass(img, x0, y0, cols, rows):
    """A patch of tall grass: rows of zig-zag blades (8 x 8 each)."""
    for r in range(rows):
        for c in range(cols):
            bx, by = x0 + c * 8, y0 + r * 8
            k.rect(img, bx, by + 3, bx + 7, by + 7, TALL)
            for i in range(4):
                k.put(img, bx + i * 2, by + 2 - (i % 2), TALL_HI)
                k.put(img, bx + i * 2 + 1, by + 3 - (i % 2), TALL)
            k.put(img, bx + 1, by + 6, TALL_DK); k.put(img, bx + 5, by + 5, TALL_DK)
            k.put(img, bx + 3, by + 7, TALL_DK)


def fence(img, x0, x1, y):
    k.rect(img, x0, y + 2, x1, y + 3, FENCE)
    k.rect(img, x0, y + 4, x1, y + 4, FENCE_SH)
    for x in range(x0, x1 + 1, 8):
        k.rect(img, x, y - 1, x + 2, y + 7, FENCE)
        k.rect(img, x + 2, y, x + 2, y + 7, FENCE_SH)


def cottage(img, x0, y0):
    k.rect(img, x0 + 2, y0 + 12, x0 + 34, y0 + 30, WALL)
    k.rect(img, x0 + 30, y0 + 12, x0 + 34, y0 + 30, WALL_SH)
    for i in range(14):                                     # roof
        k.rect(img, x0 - 1 + i // 3, y0 + i, x0 + 37 - i // 3, y0 + i, ROOF if i % 4 else ROOF_DK)
    k.rect(img, x0 + 14, y0 + 20, x0 + 21, y0 + 30, DOOR)
    k.rect(img, x0 + 5, y0 + 17, x0 + 10, y0 + 22, WATER)
    k.rect(img, x0 + 25, y0 + 17, x0 + 30, y0 + 22, WATER)


def top_scene(variant="game"):
    img = k.blank()
    nxt = k.rng(26)
    for y in range(k.H):
        for x in range(k.W):
            c = GRASS
            if (x // 4 + y // 4) % 7 == 0 and (x + y) % 3 == 0:
                c = GRASS_DK
            elif (x * 7 + y * 3) % 53 == 0:
                c = GRASS_LT
            img[y][x] = c
    # sandy path: down from the top, then across to the right
    for y in range(k.H):
        cx = 120 + k.wave(y, 160, 10)
        for x in range(int(cx - 12), int(cx + 12)):
            k.put(img, x, y, PATH_EDGE if abs(x - cx) > 10 else (PATH_DOT if (x * 3 + y) % 17 == 0 else PATH))
    for x in range(120, k.W):
        for y in range(118, 140):
            k.put(img, x, y, PATH_EDGE if y in (118, 139) else (PATH_DOT if (x + y * 5) % 19 == 0 else PATH))
    # tall grass patches
    tall_grass(img, 144, 40, 6, 4)
    tall_grass(img, 24, 120, 6, 3)
    tall_grass(img, 160, 150, 8, 2)
    # pond with ripples
    k.ellipse(img, 62, 76, 30, 16, WATER_EDGE)
    k.ellipse(img, 62, 75, 28, 14, WATER)
    for dx in (-14, 4, 14):
        k.rect(img, 62 + dx, 72 + (dx % 5), 62 + dx + 5, 72 + (dx % 5), WATER_LT)
    # trees along the top and the edges
    for cx in range(8, 256, 22):
        tree(img, cx, -6 + (cx // 22) % 2 * 3)
    for cy in (40, 96, 150):
        tree(img, 246, cy)
    tree(img, 10, 150)
    # fence and cottage
    fence(img, 160, 250, 106)
    cottage(img, 196, 60)
    # flowers
    for _ in range(26):
        x, y = nxt(256), 30 + nxt(160)
        if img[y][x] == GRASS:
            c = FLOWER_R if nxt(2) else FLOWER_Y
            for dx, dy in ((0, -1), (-1, 0), (1, 0), (0, 1)):
                k.put(img, x + dx, y + dy, c)
            k.put(img, x, y, FENCE)
    return k.finish_top(img, variant, PANEL)


def bottom_scene():
    img = k.blank()
    for y in range(k.H):
        for x in range(k.W):
            img[y][x] = k.gradient(y, x, [0, 100, 191], [(36, 96, 52), (28, 80, 44), (20, 64, 36)])
    # rows of dark tall grass, like walking through a patch
    for by in range(24, k.H, 16):
        for bx in range((by // 16) % 2 * 4, k.W, 8):
            for i in range(4):
                k.put(img, bx + i * 2, by - (i % 2), (56, 128, 68))
                k.put(img, bx + i * 2 + 1, by + 1 - (i % 2), (44, 108, 58))
    k.bottom_header(img, PANEL)
    return img
