"""Shared drawing helpers for the deluxe themes' painted scenes (pure Python).

A scene is a 256 x 192 list of rows of (r, g, b). Each deluxe theme draws:
  top_scene("game")   the table screen, with dark panels behind the text
  top_scene("title")  the title screen, with panels behind the title text
  top_scene("plain")  no panels (dimmed behind the card and setup screens)
  bottom_scene()      the touch screen, with a panel behind the prompt rows
The panel positions follow the text layout in source/render.c (cells are
8 x 8 pixels; the text layer sits 1 pixel down and right).
"""
import math

W, H = 256, 192
BAYER = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]


def rng(seed):
    state = [seed & 0xFFFFFFFF]
    def nxt(n):
        state[0] = (state[0] * 1103515245 + 12345) & 0x7FFFFFFF
        return (state[0] >> 8) % n
    return nxt


def gradient(y, x, stops, colours):
    """Ordered-dither between colour bands (retro look, few colours)."""
    for i in range(len(stops) - 1):
        if y < stops[i + 1]:
            t = (y - stops[i]) / (stops[i + 1] - stops[i])
            return colours[i + 1] if t * 16 > BAYER[y % 4][x % 4] + 0.5 else colours[i]
    return colours[-1]


def blank(colour=(0, 0, 0)):
    return [[colour] * W for _ in range(H)]


def put(img, x, y, c):
    x, y = int(x), int(y)
    if 0 <= x < W and 0 <= y < H:
        img[y][x] = c


def rect(img, x0, y0, x1, y1, c):
    for y in range(int(y0), int(y1) + 1):
        for x in range(int(x0), int(x1) + 1):
            put(img, x, y, c)


def disc(img, cx, cy, r, colour_at):
    for y in range(int(cy - r) - 1, int(cy + r) + 2):
        for x in range(int(cx - r) - 1, int(cx + r) + 2):
            if (x - cx) ** 2 + (y - cy) ** 2 <= r * r:
                c = colour_at(x, y) if callable(colour_at) else colour_at
                if c:
                    put(img, x, y, c)


def ellipse(img, cx, cy, rx, ry, c):
    for y in range(int(cy - ry) - 1, int(cy + ry) + 2):
        for x in range(int(cx - rx) - 1, int(cx + rx) + 2):
            if ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2 <= 1:
                put(img, x, y, c(x, y) if callable(c) else c)


def panel(img, x0, y0, x1, y1, fill, hi, rim, rim_dark, radius=3, top_only=False):
    """Dark panel with a rim (light above the middle, darker below)."""
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            cx = x0 + radius if x < x0 + radius else (x1 - radius if x > x1 - radius else x)
            cy = y0 + radius if y < y0 + radius else (y1 - radius if y > y1 - radius else y)
            if (x - cx) ** 2 + (y - cy) ** 2 > radius * radius:
                continue
            edge = (x in (x0, x1) or y in (y0, y1) or (x - cx) ** 2 + (y - cy) ** 2 > (radius - 1) ** 2)
            if top_only:
                edge = y == y0
            if edge:
                c = rim if y <= (y0 + y1) // 2 else rim_dark
            elif y == y0 + 1:
                c = hi
            else:
                c = fill
            put(img, x, y, c)


def game_panels(img, style):
    """Panels behind the table screen's text (see render.h)."""
    p = lambda *a, **k: panel(img, *a, *style, **k)
    p(70, -4, 259, 9)                       # banner (row 0, cols 9-31)
    for row in (1, 4, 7):                   # player panels: name and tile count
        p(-4, row * 8 - 3, 66, row * 8 + 19)
    p(-4, 136, 66, 155)                     # your panel (rows 17-18)
    p(4, 77, 251, 89, radius=2)             # discard line (row 10)
    p(-4, 158, 259, 195, top_only=True)     # message + starred lines (rows 20-23)


def title_panels(img, style):
    """Panels behind the title screen's text rows 8, 14-15, 18 and 21-22."""
    p = lambda *a, **k: panel(img, *a, *style, **k)
    p(46, 61, 209, 74)
    p(4, 109, 251, 130)
    p(70, 141, 185, 154)
    p(-4, 165, 259, 195, top_only=True)


def bottom_header(img, style):
    panel(img, -4, -4, 259, 18, *style)     # prompt rows 0-1


def finish_top(img, variant, style):
    if variant == "game":
        game_panels(img, style)
    elif variant == "title":
        title_panels(img, style)
    return img


def wave(x, period, amp, phase=0.0):
    return amp * math.sin(x * 2 * math.pi / period + phase)
