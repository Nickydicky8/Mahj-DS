"""Matcha: a deluxe theme - an original tea-house scene seen from above:
tatami mats, a bowl of whisked matcha with a bamboo whisk, a sweet on a small
plate, a shoji window and bamboo stalks."""
import scene_kit as k

TATAMI, TATAMI_DK, TATAMI_LT = (156, 176, 104), (136, 158, 86), (176, 194, 124)
EDGE, EDGE_DK = (60, 78, 44), (40, 54, 30)
BOWL, BOWL_DK, BOWL_HI, BOWL_IN = (74, 86, 70), (44, 54, 44), (116, 130, 108), (58, 66, 52)
TEA, TEA_DK, TEA_LT, FOAM = (130, 172, 70), (96, 138, 52), (170, 204, 100), (196, 220, 134)
BAMBOO, BAMBOO_DK, BAMBOO_HI = (186, 200, 116), (112, 130, 66), (224, 232, 164)
WHISK, WHISK_DK = (226, 208, 156), (166, 140, 90)
PLATE, PLATE_SH = (246, 244, 232), (208, 206, 190)
SWEET, SWEET_DK, SWEET_HI = (240, 164, 180), (200, 112, 134), (252, 214, 222)
PAPER, PAPER_SH, FRAME, FRAME_DK = (248, 246, 228), (222, 220, 196), (122, 86, 52), (84, 56, 32)
LEAF, LEAF_DK = (92, 144, 70), (56, 100, 48)
PANEL = ((30, 50, 32), (48, 74, 48), (232, 240, 208), (140, 168, 110))


def tatami(img, x0, y0, x1, y1, vertical):
    """A woven mat: fine lines along its length, dark binding at the edges."""
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            u = (y if vertical else x)
            v = (x if vertical else y)
            c = TATAMI
            if (v + (u // 8) * 3) % 4 == 0:
                c = TATAMI_DK
            elif (v + u) % 8 == 3:
                c = TATAMI_LT
            img[y][x] = c
    for x in range(x0, x1 + 1):
        for y in (y0, y1):
            img[y][x] = EDGE
    for y in range(y0, y1 + 1):
        for x in (x0, x1):
            img[y][x] = EDGE
    for x in range(x0 + 1, x1):
        k.put(img, x, y0 + 1, EDGE_DK if False else TATAMI_DK)


def bowl(img, cx, cy, r):
    k.ellipse(img, cx + 3, cy + 4, r + 2, r + 1, EDGE)               # shadow on the mat
    k.disc(img, cx, cy, r, BOWL_DK)
    k.disc(img, cx, cy, r - 1, lambda x, y: BOWL_HI if (x - cx) + (y - cy) < -r else BOWL)
    k.disc(img, cx, cy, r - 5, BOWL_IN)
    k.disc(img, cx, cy, r - 6, TEA)
    # swirls in the tea and a few bubbles
    for t in range(0, 40):
        a = t * 0.5
        rr = (r - 8) * (t / 40)
        k.put(img, cx + rr * k.math.cos(a), cy + rr * k.math.sin(a), TEA_DK)
    for dx, dy in ((-6, -5), (4, -8), (8, 3), (-2, 6), (-9, 2), (1, -2)):
        k.disc(img, cx + dx, cy + dy, 2, FOAM)
        k.put(img, cx + dx - 1, cy + dy - 1, TEA_LT)
    k.disc(img, cx - 4, cy - 2, 5, TEA_LT)


def whisk(img, cx, cy):
    """A bamboo whisk seen from above: a handle and a bundle of fine tines."""
    k.rect(img, cx - 3, cy + 10, cx + 3, cy + 22, BAMBOO)
    k.rect(img, cx + 3, cy + 10, cx + 3, cy + 22, BAMBOO_DK)
    k.rect(img, cx - 3, cy + 15, cx + 3, cy + 15, BAMBOO_DK)
    k.ellipse(img, cx, cy, 8, 10, WHISK_DK)
    k.ellipse(img, cx, cy - 1, 7, 9, WHISK)
    for i in range(-6, 7, 2):
        for j in range(-8, 9):
            if (i * i) / 49 + (j * j) / 81 < 1:
                k.put(img, cx + i, cy + j, WHISK_DK)
    k.ellipse(img, cx - 2, cy - 4, 2, 3, PAPER)


def sweet(img, cx, cy):
    k.ellipse(img, cx, cy + 1, 13, 10, PLATE_SH)
    k.ellipse(img, cx, cy, 13, 9, PLATE)
    k.disc(img, cx, cy - 1, 6, SWEET_DK)
    k.disc(img, cx, cy - 2, 5, lambda x, y: SWEET_HI if (x - cx) + (y - cy) < -3 else SWEET)
    k.put(img, cx, cy - 4, LEAF)
    k.rect(img, cx + 1, cy - 5, cx + 2, cy - 4, LEAF_DK)


def shoji(img, x0, y0, cols, rows, cell):
    w, h = cols * cell, rows * cell
    k.rect(img, x0 - 3, y0 - 3, x0 + w + 2, y0 + h + 2, FRAME_DK)
    k.rect(img, x0 - 2, y0 - 2, x0 + w + 1, y0 + h + 1, FRAME)
    k.rect(img, x0, y0, x0 + w - 1, y0 + h - 1, PAPER)
    for r in range(rows):
        for c in range(cols):
            k.rect(img, x0 + c * cell + 2, y0 + r * cell + 2, x0 + c * cell + cell - 2, y0 + r * cell + cell - 2, PAPER)
            k.rect(img, x0 + c * cell + 1, y0 + r * cell + cell - 3, x0 + c * cell + cell - 1, y0 + r * cell + cell - 2, PAPER_SH)
    for c in range(cols + 1):
        k.rect(img, x0 + c * cell - 1, y0, x0 + c * cell, y0 + h - 1, FRAME)
    for r in range(rows + 1):
        k.rect(img, x0, y0 + r * cell - 1, x0 + w - 1, y0 + r * cell, FRAME)


def bamboo(img, x, y0, y1):
    for y in range(y0, y1 + 1):
        node = (y - y0) % 22 in (0, 1)
        for dx in range(-3, 4):
            c = BAMBOO_DK if node or abs(dx) == 3 else (BAMBOO_HI if dx == -1 else BAMBOO)
            k.put(img, x + dx, y, c)
    for y in range(y0 + 10, y1, 22):
        for t in range(1, 9):                                     # a leaf
            k.put(img, x + 4 + t, y - t // 2, LEAF if t % 2 else LEAF_DK)
            k.put(img, x + 4 + t, y - t // 2 + 1, LEAF_DK)


def top_scene(variant="game"):
    img = k.blank()
    # tatami mats: one big mat across the middle, one up the right
    tatami(img, 0, 0, 255, 191, False)
    for x0, x1, vertical in ((0, 127, False), (128, 255, False)):
        pass
    for y in range(k.H):                                   # the seam between two mats
        for x in (127, 128):
            img[y][x] = EDGE
    for x in range(k.W):
        for y in (95, 96):
            img[y][x] = EDGE
    if variant == "title":                           # keep the middle clear for the logo
        bowl(img, 26, 44, 15)
        whisk(img, 36, 74)
        sweet(img, 230, 150)
        shoji(img, 214, 8, 2, 3, 14)
    else:
        bowl(img, 152, 44, 19)
        whisk(img, 186, 30)
        sweet(img, 226, 68)
        shoji(img, 204, 8, 3, 3, 14)
    bamboo(img, 248, 70, 100)
    bamboo(img, 120, 12, 40)
    bamboo(img, 130, 138, 190)
    bamboo(img, 232, 138, 190)
    return k.finish_top(img, variant, PANEL)


def bottom_scene():
    img = k.blank()
    for y in range(k.H):
        for x in range(k.W):
            c = (74, 98, 54)
            if (x + (y // 8) * 3) % 4 == 0:
                c = (62, 84, 46)
            elif (x + y) % 8 == 3:
                c = (84, 108, 62)
            img[y][x] = c
    for y in range(k.H):
        for x in (0, 1, 254, 255):
            img[y][x] = EDGE_DK
    for y in (95, 96):
        for x in range(k.W):
            img[y][x] = EDGE_DK
    for x0, y0 in ((226, 168), (10, 150)):                        # a few fallen leaves
        for t in range(10):
            k.put(img, x0 + t, y0 - t // 2, LEAF if t % 2 else LEAF_DK)
            k.put(img, x0 + t, y0 - t // 2 + 1, LEAF_DK)
    k.bottom_header(img, PANEL)
    return img
