"""Forest Quest: a deluxe theme in the spirit of top-down fantasy adventure
games - an original scene (no heroes, symbols, items or maps from any game):
a clearing ringed by dark trees, a river with a wooden bridge, a waterfall
from rocky cliffs, a stone path, bushes, flowers and a treasure chest; mossy
stone floor tiles on the touch screen."""
import scene_kit as k

GRASS, GRASS_DK, GRASS_LT = (88, 152, 72), (64, 120, 56), (128, 184, 96)
TREE, TREE_HI, TREE_DK, TREE_EDGE = (36, 96, 52), (64, 136, 72), (20, 60, 36), (12, 40, 28)
WATER, WATER_LT, WATER_DK = (56, 112, 200), (144, 192, 244), (36, 76, 152)
FOAM = (232, 244, 252)
ROCK, ROCK_HI, ROCK_DK = (136, 120, 100), (176, 160, 136), (84, 72, 64)
STONE, STONE_DK = (184, 176, 152), (140, 132, 112)
PLANK, PLANK_DK = (176, 124, 68), (112, 76, 40)
CHEST, CHEST_DK, GOLD = (156, 96, 44), (96, 56, 28), (240, 196, 72)
FLOWER = (236, 224, 120)
PANEL = ((34, 28, 22), (56, 46, 34), (232, 196, 104), (148, 116, 60))


def tree(img, cx, cy, r):
    k.disc(img, cx, cy, r + 1, TREE_EDGE)
    k.disc(img, cx, cy, r, lambda x, y: TREE_HI if (x - cx) + (y - cy) < -r * 0.6 else
           (TREE_DK if (x - cx) + (y - cy) > r * 0.7 else TREE))


def top_scene(variant="game"):
    img = k.blank()
    nxt = k.rng(1986)
    for y in range(k.H):
        for x in range(k.W):
            c = GRASS
            if (x * 5 + y * 9) % 31 == 0:
                c = GRASS_DK
            elif (x * 11 + y * 3) % 67 == 0:
                c = GRASS_LT
            img[y][x] = c
    # rocky cliffs top-right with a waterfall feeding the river
    for x in range(150, k.W):
        bottom = 46 + k.wave(x, 50, 4) + (x - 150) * 0.1
        for y in range(0, int(bottom)):
            c = ROCK
            if (x // 12 + y // 9) % 2 == 0 and (x % 12 == 0 or y % 9 == 0):
                c = ROCK_DK
            elif (x % 12 == 1 or y % 9 == 1):
                c = ROCK_HI
            img[y][x] = c
        for y in range(int(bottom), int(bottom) + 3):
            k.put(img, x, y, ROCK_DK)
    for y in range(0, 62):                                      # waterfall
        for x in range(196, 212):
            k.put(img, x, y, FOAM if (y * 3 + x * 7) % 9 < 2 else (WATER_LT if (x + y) % 5 == 0 else WATER))
    # river from the waterfall down and across to the left
    for x in range(k.W):
        if x > 190:
            break
        cy = 92 + k.wave(x, 140, 8, 1.2)
        for y in range(int(cy - 9), int(cy + 9)):
            edge = abs(y - cy) > 7
            k.put(img, x, y, WATER_DK if edge else (WATER_LT if (x * 2 + y * 5) % 23 == 0 else WATER))
    # plunge pool at the foot of the falls, with foam where the water lands
    k.ellipse(img, 202, 84, 22, 13, WATER_DK)
    k.ellipse(img, 202, 83, 20, 11, lambda x, y: WATER_LT if (x * 2 + y * 5) % 23 == 0 else WATER)
    k.ellipse(img, 204, 76, 10, 4, lambda x, y: FOAM if (x + y) % 3 else WATER_LT)
    for y in range(58, 74):                                     # the falls meet the pool
        for x in range(196, 212):
            k.put(img, x, y, FOAM if (y * 3 + x * 7) % 9 < 3 else WATER_LT)
    # wooden bridge over the river
    bx = 104
    cy = 92 + k.wave(bx + 10, 140, 8, 1.2)
    for y in range(int(cy - 12), int(cy + 12)):
        for x in range(bx, bx + 22):
            k.put(img, x, y, PLANK_DK if (y % 4 == 0 or x in (bx, bx + 21)) else PLANK)
    # stone path from the bridge down to the bottom edge
    for y in range(int(cy + 12), k.H):
        cx = bx + 11 + k.wave(y, 90, 6)
        for x in range(int(cx - 9), int(cx + 9)):
            k.put(img, x, y, STONE_DK if (x // 6 + y // 5) % 2 == 0 and (x % 6 == 0 or y % 5 == 0) else STONE)
    # forest ring: big trees along the top-left and the edges, bushes
    for cx, cy, r in [(10, 8, 14), (34, 2, 13), (60, 10, 13), (88, 0, 12), (118, 6, 12), (138, 18, 10),
                      (4, 40, 12), (8, 70, 11), (6, 132, 12), (250, 112, 12), (246, 150, 11), (30, 176, 12),
                      (222, 184, 13), (60, 186, 10)]:
        tree(img, cx, cy, r)
    for cx, cy in [(40, 60), (78, 130), (160, 140), (186, 118), (50, 150), (232, 82)]:
        tree(img, cx, cy, 5)
    # treasure chest in the clearing
    cx, cy = 162, 156
    k.rect(img, cx - 9, cy - 6, cx + 9, cy + 6, CHEST_DK)
    k.rect(img, cx - 8, cy - 5, cx + 8, cy + 5, CHEST)
    k.rect(img, cx - 8, cy - 1, cx + 8, cy, GOLD)
    k.rect(img, cx - 1, cy - 2, cx + 1, cy + 2, GOLD)
    # flowers
    for _ in range(24):
        x, y = nxt(256), 50 + nxt(140)
        if img[y][x] == GRASS:
            k.put(img, x, y, FLOWER); k.put(img, x + 1, y, FLOWER); k.put(img, x, y + 1, (200, 120, 200))
    return k.finish_top(img, variant, PANEL)


def bottom_scene():
    img = k.blank()
    for y in range(k.H):
        for x in range(k.W):
            row = y // 16
            bx = (x + (8 if row % 2 else 0)) % 24
            by = y % 16
            if bx == 0 or by == 0:
                c = (30, 28, 34)
            elif bx == 1 or by == 1:
                c = (84, 80, 88)
            else:
                c = k.gradient(y, x, [0, 191], [(66, 62, 72), (50, 48, 56)])
                if (x * 7 + y * 13) % 61 == 0:
                    c = (56, 96, 56)                                 # moss
            img[y][x] = c
    k.bottom_header(img, PANEL)
    return img
