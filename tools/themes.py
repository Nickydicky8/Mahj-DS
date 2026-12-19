"""Mahj DS colour themes, used by tools/build_tile_art.py.

A theme only swaps palette colours, the 8x8 felt pattern and the text colour,
so all tile art is shared. The ORDER here is the in-game order; theme 0 is
the default (Midnight Brass, the player's pick on 2026-12-05). Add a theme by
appending a dict with the same keys and re-running build_tile_art.py.
"""
# Tile colour slots (match tools/build_tile_art.py):
# OUT FACE SHADE SIDE BACK BACKDK BLUE(dots) RED(craks) GREEN(bams) GREENDK NAVY(glyphs) PINK GOLD SKY
_THEMES = [
 dict(key="classic", name="Classic Parlor", blurb="Ivory tiles on green baize, oak rack, blue touch screen. The current look.",
      tile=dict(OUT=(28,26,36), FACE=(250,244,226), SHADE=(214,204,178), SIDE=(196,184,150), BACK=(34,128,84), BACKDK=(18,84,56),
                BLUE=(40,84,196), RED=(206,40,44), GREEN=(34,150,64), GREENDK=(18,96,40), NAVY=(30,32,70), PINK=(238,112,168), GOLD=(240,196,56), SKY=(130,176,240)),
      cursor=((255,236,140),(232,196,88),(214,170,70)), lit=((206,232,255),(160,198,240),(130,168,214)),
      felt_top=((14,74,44),(20,90,54)), felt_bottom=((16,30,82),(22,40,100)), pattern_top="speckle", pattern_bottom="speckle",
      wood=((84,46,20),(146,88,38),(196,136,68),(230,184,108)), arrow=((250,214,64),(120,72,10)),
      text_top=(255,255,255), text_bottom=(255,255,255)),
 dict(key="midnight", name="Midnight Brass", blurb="A late-night club: navy and burgundy felt, cream tiles with navy backs, brass rack, gold lettering.",
      tile=dict(OUT=(16,14,24), FACE=(246,236,210), SHADE=(214,198,166), SIDE=(190,172,136), BACK=(34,46,104), BACKDK=(18,24,62),
                BLUE=(38,74,160), RED=(176,34,40), GREEN=(28,120,70), GREENDK=(16,80,44), NAVY=(24,24,52), PINK=(214,96,140), GOLD=(230,180,60), SKY=(120,150,220)),
      cursor=((255,226,130),(226,186,80),(196,150,56)), lit=((196,214,250),(150,174,226),(120,140,196)),
      felt_top=((16,22,46),(24,32,64)), felt_bottom=((52,14,30),(66,20,38)), pattern_top="diamond", pattern_bottom="diamond",
      wood=((96,62,14),(176,132,44),(220,180,84),(250,224,146)), arrow=((250,226,150),(96,62,14)),
      text_top=(240,214,140), text_bottom=(240,214,140)),
 dict(key="pocket", name="Pocket Mono", blurb="Four shades of green, like a 1989 handheld. Pure retro, and easy on the eyes.",
      tile=dict(OUT=(15,56,15), FACE=(155,188,15), SHADE=(139,172,15), SIDE=(139,172,15), BACK=(48,98,48), BACKDK=(15,56,15),
                BLUE=(15,56,15), RED=(15,56,15), GREEN=(48,98,48), GREENDK=(15,56,15), NAVY=(15,56,15), PINK=(48,98,48), GOLD=(48,98,48), SKY=(139,172,15)),
      cursor=((139,172,15),(48,98,48),(48,98,48)), lit=((139,172,15),(139,172,15),(48,98,48)),
      felt_top=((48,98,48),(15,56,15)), felt_bottom=((48,98,48),(15,56,15)), pattern_top="checker", pattern_bottom="checker",
      wood=((15,56,15),(48,98,48),(139,172,15),(155,188,15)), arrow=((155,188,15),(15,56,15)),
      text_top=(155,188,15), text_bottom=(155,188,15)),
 dict(key="jade", name="Jade Palace", blurb="White tiles with jade backs on rosewood and black lacquer, red-lacquer rack, lattice pattern.",
      tile=dict(OUT=(20,30,24), FACE=(244,246,236), SHADE=(206,214,200), SIDE=(176,196,180), BACK=(40,150,110), BACKDK=(20,100,72),
                BLUE=(30,90,170), RED=(200,30,30), GREEN=(20,130,80), GREENDK=(12,86,52), NAVY=(20,40,30), PINK=(226,100,130), GOLD=(226,180,70), SKY=(130,200,190)),
      cursor=((255,232,150),(230,196,96),(200,160,70)), lit=((200,240,224),(150,210,186),(110,176,150)),
      felt_top=((62,24,20),(80,34,28)), felt_bottom=((22,20,20),(40,32,30)), pattern_top="grid", pattern_bottom="grid",
      wood=((110,16,16),(176,30,28),(214,64,50),(240,140,90)), arrow=((240,200,90),(90,10,10)),
      text_top=(244,222,176), text_bottom=(244,222,176)),
 dict(key="neon", name="Neon Arcade", blurb="Dark glass tiles with glowing outlines and neon suits on black, like an 80s arcade cabinet.",
      tile=dict(OUT=(255,60,200), FACE=(26,22,44), SHADE=(44,38,76), SIDE=(70,54,120), BACK=(56,16,84), BACKDK=(255,60,200),
                BLUE=(60,220,255), RED=(255,70,120), GREEN=(90,255,120), GREENDK=(30,160,70), NAVY=(240,240,255), PINK=(255,120,220), GOLD=(255,226,70), SKY=(170,240,255)),
      cursor=((96,74,10),(136,104,20),(170,130,30)), lit=((10,56,86),(20,86,126),(30,110,160)),
      felt_top=((6,6,16),(18,10,40)), felt_bottom=((8,4,20),(28,10,52)), pattern_top="scanline", pattern_bottom="scanline",
      wood=((60,0,90),(140,30,200),(200,80,255),(255,180,255)), arrow=((120,255,240),(20,90,90)),
      text_top=(120,255,240), text_bottom=(255,140,230)),
 dict(key="palmbeach", name="Palm Beach", blurb="A sunny mahj-club afternoon: mint and pink, white tiles with coral backs, wicker rack, polka dots.",
      tile=dict(OUT=(96,64,86), FACE=(255,252,246), SHADE=(232,222,214), SIDE=(240,200,196), BACK=(246,128,120), BACKDK=(214,92,96),
                BLUE=(60,120,200), RED=(230,74,110), GREEN=(30,160,120), GREENDK=(20,110,84), NAVY=(84,60,104), PINK=(240,110,170), GOLD=(246,190,60), SKY=(140,196,240)),
      cursor=((255,240,150),(240,212,100),(226,186,90)), lit=((210,236,255),(172,212,246),(150,190,230)),
      felt_top=((150,214,190),(172,228,206)), felt_bottom=((240,170,186),(248,194,206)), pattern_top="dots", pattern_bottom="dots",
      wood=((168,136,104),(222,198,158),(242,226,194),(255,246,226)), arrow=((240,96,140),(150,40,80)),
      text_top=(70,44,80), text_bottom=(90,30,60)),
 dict(key="bakelite", name="Butterscotch Bakelite", blurb="Grandma's 1950s set: butterscotch tiles, brown backs, maroon felt, walnut rack.",
      tile=dict(OUT=(62,30,10), FACE=(246,206,120), SHADE=(224,172,84), SIDE=(200,140,60), BACK=(120,60,22), BACKDK=(84,40,14),
                BLUE=(30,70,140), RED=(168,30,20), GREEN=(30,108,50), GREENDK=(18,72,32), NAVY=(52,30,18), PINK=(200,80,100), GOLD=(150,90,20), SKY=(110,140,190)),
      cursor=((255,240,186),(246,214,140),(226,180,100)), lit=((214,232,236),(180,206,214),(150,176,186)),
      felt_top=((96,22,34),(116,32,44)), felt_bottom=((70,16,26),(88,24,34)), pattern_top="diamond", pattern_bottom="speckle",
      wood=((60,34,16),(110,66,30),(156,100,52),(196,144,86)), arrow=((246,206,120),(62,30,10)),
      text_top=(252,232,184), text_bottom=(252,232,184)),
 dict(key="midcentury", name="Mid-Century Modern", blurb="Teal and mustard with orange tile backs and a light walnut rack, 1960s living-room style.",
      tile=dict(OUT=(40,36,32), FACE=(248,240,220), SHADE=(222,208,180), SIDE=(232,180,130), BACK=(226,110,40), BACKDK=(176,76,24),
                BLUE=(20,100,130), RED=(210,80,30), GREEN=(110,140,40), GREENDK=(70,96,24), NAVY=(40,36,32), PINK=(220,110,110), GOLD=(226,170,40), SKY=(110,180,190)),
      cursor=((255,236,150),(236,206,96),(220,170,80)), lit=((196,236,236),(150,210,210),(120,180,186)),
      felt_top=((20,110,110),(32,128,126)), felt_bottom=((196,150,40),(212,168,58)), pattern_top="diagonal", pattern_bottom="diagonal",
      wood=((80,50,30),(140,92,52),(186,132,80),(220,176,120)), arrow=((240,110,40),(110,40,10)),
      text_top=(255,246,226), text_bottom=(56,38,24)),
 dict(key="seaside", name="Seaside", blurb="Ocean waves on top, warm sand below, white tiles with sea-glass backs and a driftwood rack.",
      tile=dict(OUT=(30,50,70), FACE=(252,252,248), SHADE=(220,224,224), SIDE=(190,220,220), BACK=(90,190,190), BACKDK=(50,140,150),
                BLUE=(30,90,180), RED=(220,80,70), GREEN=(40,150,110), GREENDK=(24,100,74), NAVY=(30,50,80), PINK=(240,120,140), GOLD=(240,190,70), SKY=(140,200,236)),
      cursor=((255,238,150),(236,208,100),(214,180,90)), lit=((206,240,255),(160,214,246),(130,186,226)),
      felt_top=((20,96,150),(40,120,176)), felt_bottom=((226,204,150),(240,220,172)), pattern_top="waves", pattern_bottom="speckle",
      wood=((110,100,90),(170,158,140),(210,200,184),(236,230,218)), arrow=((240,110,90),(120,40,30)),
      text_top=(240,250,255), text_bottom=(70,52,36)),
 dict(key="contrast", name="Night High-Contrast", blurb="Maximum readability: pure white tiles, bold suit colours, black table, bright yellow rack and cursor.",
      tile=dict(OUT=(0,0,0), FACE=(255,255,255), SHADE=(206,206,206), SIDE=(170,170,170), BACK=(70,70,70), BACKDK=(36,36,36),
                BLUE=(0,80,255), RED=(226,0,0), GREEN=(0,146,40), GREENDK=(0,96,24), NAVY=(0,0,0), PINK=(236,0,140), GOLD=(255,190,0), SKY=(90,170,255)),
      cursor=((255,230,0),(220,190,0),(190,160,0)), lit=((120,220,255),(80,190,240),(60,160,220)),
      felt_top=((14,14,16),(14,14,16)), felt_bottom=((10,10,12),(10,10,12)), pattern_top="plain", pattern_bottom="plain",
      wood=((120,90,0),(230,180,0),(255,214,40),(255,240,140)), arrow=((255,255,255),(0,0,0)),
      text_top=(255,255,255), text_bottom=(255,255,255)),
 dict(key="sakura", name="Sakura Sunset", deluxe=True, scene="sakura",
      blurb="Deluxe: a painted dusk scene with a cherry tree, pagoda and lake, with gold-trimmed panels.",
      tile=dict(OUT=(30,20,40), FACE=(252,246,238), SHADE=(222,206,206), SIDE=(204,170,196), BACK=(66,104,200), BACKDK=(38,62,146),
                BLUE=(44,86,196), RED=(204,40,64), GREEN=(30,140,84), GREENDK=(18,92,54), NAVY=(40,26,64), PINK=(236,110,164), GOLD=(232,180,70), SKY=(140,176,240)),
      cursor=((255,232,140),(236,198,90),(214,166,74)), lit=((214,226,255),(170,190,240),(140,158,214)),
      felt_top=((34,22,68),(50,28,86)), felt_bottom=((54,22,62),(64,26,70)), pattern_top="plain", pattern_bottom="plain",
      wood=((96,24,44),(160,46,70),(206,92,104),(240,170,156)), arrow=((250,214,120),(110,60,20)),
      text_top=(255,236,214), text_bottom=(255,236,214)),
 # The next three are original scenes in the spirit of classic 8-bit and
 # 16-bit games (a side-scrolling platformer, a handheld creature-RPG route,
 # a top-down forest adventure). They use no characters, items, logos,
 # names, maps or music from any real game: see tools/scene_*.py.
 dict(key="skyhop", name="Sky Hopper", deluxe=True, scene="skyhop",
      blurb="Deluxe: a bright 8-bit sky with puffy clouds, rolling hills, floating platforms and gold coins.",
      tile=dict(OUT=(24,24,40), FACE=(252,248,236), SHADE=(222,214,196), SIDE=(232,190,150), BACK=(212,72,40), BACKDK=(150,44,24),
                BLUE=(36,84,216), RED=(214,40,32), GREEN=(32,150,56), GREENDK=(20,100,36), NAVY=(24,30,74), PINK=(236,104,150), GOLD=(248,196,40), SKY=(120,170,250)),
      cursor=((255,236,120),(244,206,60),(220,170,40)), lit=((206,230,255),(160,200,250),(126,168,230)),
      felt_top=((84,140,248),(104,156,252)), felt_bottom=((108,64,32),(132,82,42)), pattern_top="plain", pattern_bottom="plain",
      wood=((96,40,16),(184,84,36),(224,128,64),(252,190,120)), arrow=((248,196,40),(120,70,10)),
      text_top=(255,255,255), text_bottom=(255,248,224)),
 dict(key="meadow", name="Meadow Route", deluxe=True, scene="meadow",
      blurb="Deluxe: a sunny route seen from above, with a sandy path, tall grass, a pond, a fence and a cottage.",
      tile=dict(OUT=(28,40,32), FACE=(252,252,240), SHADE=(220,226,210), SIDE=(190,214,180), BACK=(64,120,216), BACKDK=(40,80,160),
                BLUE=(40,96,200), RED=(214,56,56), GREEN=(30,140,70), GREENDK=(18,94,46), NAVY=(28,40,56), PINK=(236,96,120), GOLD=(236,184,48), SKY=(140,190,246)),
      cursor=((255,240,140),(240,210,90),(216,178,70)), lit=((210,236,255),(168,208,246),(134,176,222)),
      felt_top=((136,208,112),(104,176,88)), felt_bottom=((36,96,52),(28,80,44)), pattern_top="plain", pattern_bottom="plain",
      wood=((92,60,30),(156,108,60),(204,160,100),(236,208,150)), arrow=((248,248,232),(60,90,60)),
      text_top=(248,248,232), text_bottom=(248,248,232)),
 dict(key="forest", name="Forest Quest", deluxe=True, scene="forest",
      blurb="Deluxe: a forest clearing with a river, a wooden bridge, a waterfall and a treasure chest, on stone floors.",
      tile=dict(OUT=(30,24,18), FACE=(246,236,206), SHADE=(220,204,168), SIDE=(196,176,130), BACK=(40,110,64), BACKDK=(22,70,40),
                BLUE=(36,80,170), RED=(184,40,32), GREEN=(30,120,60), GREENDK=(18,80,40), NAVY=(40,32,24), PINK=(204,96,120), GOLD=(222,170,56), SKY=(130,170,220)),
      cursor=((255,228,130),(232,196,86),(204,160,64)), lit=((210,232,214),(170,206,178),(136,176,146)),
      felt_top=((88,152,72),(64,120,56)), felt_bottom=((66,62,72),(50,48,56)), pattern_top="plain", pattern_bottom="plain",
      wood=((60,40,22),(112,76,40),(160,116,64),(232,196,104)), arrow=((232,196,104),(80,56,20)),
      text_top=(240,222,160), text_bottom=(240,226,180)),
 dict(key="espresso", name="Espresso Cappuccino", deluxe=True, scene="espresso",
      blurb="Deluxe: a café table from above - a cappuccino with latte-art heart, an espresso, a croissant and coffee beans on dark wood.",
      tile=dict(OUT=(36,22,14), FACE=(252,244,228), SHADE=(226,208,182), SIDE=(208,170,130), BACK=(104,60,36), BACKDK=(62,34,20),
                BLUE=(44,84,150), RED=(188,46,40), GREEN=(52,110,64), GREENDK=(32,76,42), NAVY=(48,30,22), PINK=(214,120,130), GOLD=(214,160,60), SKY=(150,180,210)),
      cursor=((255,236,150),(238,204,100),(214,170,76)), lit=((236,228,206),(210,196,166),(180,164,134)),
      felt_top=((78,48,30),(98,62,40)), felt_bottom=((56,33,21),(70,42,28)), pattern_top="plain", pattern_bottom="plain",
      wood=((60,34,20),(110,66,38),(160,102,60),(214,158,98)), arrow=((244,228,196),(70,40,20)),
      text_top=(250,236,208), text_bottom=(250,236,208)),
 dict(key="matcha", name="Matcha", deluxe=True, scene="matcha",
      blurb="Deluxe: a calm tea house from above - tatami mats, a bowl of whisked matcha, a bamboo whisk, a sweet and a shoji window.",
      tile=dict(OUT=(28,36,24), FACE=(250,250,236), SHADE=(222,226,204), SIDE=(190,210,160), BACK=(86,122,60), BACKDK=(52,82,38),
                BLUE=(40,90,150), RED=(196,60,70), GREEN=(46,128,60), GREENDK=(28,88,40), NAVY=(30,40,36), PINK=(236,150,170), GOLD=(214,176,64), SKY=(150,196,214)),
      cursor=((255,240,150),(240,214,100),(214,182,76)), lit=((214,236,200),(176,214,160),(140,184,126)),
      felt_top=((156,176,104),(136,158,86)), felt_bottom=((74,98,54),(62,84,46)), pattern_top="plain", pattern_bottom="plain",
      wood=((50,38,24),(96,72,44),(150,118,72),(206,176,112)), arrow=((246,244,226),(50,70,40)),
      text_top=(252,250,236), text_bottom=(250,248,232)),
]

# Midnight Brass first (default), then the rest in their original order.
THEMES = [t for t in _THEMES if t["key"] == "midnight"] + [t for t in _THEMES if t["key"] != "midnight"]

FELT_PATTERNS = ["speckle", "diamond", "checker", "grid", "dots", "diagonal", "waves", "scanline", "plain"]

def felt_cell(pattern):
    """8x8 felt texture: 0 = felt colour, 1 = felt highlight."""
    c = [[0] * 8 for _ in range(8)]
    for y in range(8):
        for x in range(8):
            on = False
            if pattern == "speckle":   on = (x, y) in [(1, 1), (5, 2), (3, 5), (7, 6), (0, 4), (6, 0)]
            elif pattern == "diamond": on = (x + y) % 8 == 0 or (x - y) % 8 == 0
            elif pattern == "checker": on = ((x // 4) + (y // 4)) % 2 == 0 and (x + y) % 2 == 0
            elif pattern == "grid":    on = x == 0 or y == 0
            elif pattern == "dots":    on = (x, y) in [(1, 1), (2, 1), (1, 2), (2, 2), (5, 5), (6, 5), (5, 6), (6, 6)]
            elif pattern == "diagonal":on = (x + y) % 4 == 0
            elif pattern == "waves":   on = y == [3, 2, 2, 3, 4, 5, 5, 4][x] or y == ([3, 2, 2, 3, 4, 5, 5, 4][x] + 4) % 8
            elif pattern == "scanline":on = y % 2 == 0
            c[y][x] = 1 if on else 0
    return c
