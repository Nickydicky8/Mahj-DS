"""Opponent portraits for the deluxe theme (16 x 24 pixels, palette bank 6).

Original characters: North, a silver-haired lady with glasses; West, a young
man with brown hair; East, a woman with red hair. '.' is transparent.
"""
PALETTE = {  # key: (palette index, colour)
    'o': (1, (34, 20, 36)),     's': (2, (246, 204, 172)), 'S': (3, (214, 158, 132)),
    'b': (4, (236, 136, 140)),  'w': (5, (252, 250, 250)), 'g': (6, (204, 204, 220)),
    'G': (7, (146, 144, 168)),  'h': (8, (138, 84, 46)),   'H': (9, (88, 52, 30)),
    'r': (10, (220, 90, 50)),   'R': (11, (150, 52, 32)),  '1': (12, (156, 122, 206)),
    '2': (13, (60, 150, 150)),  '3': (14, (226, 172, 72)),
}

NORTH = [
    "......oooo......",
    ".....oggggo.....",
    ".....oggGgo.....",
    "....oooooooo....",
    "...ogggggggggo..",
    "..ogggggggggggo.",
    "..oggGsssssGggo.",
    "..ogsssssssssgo.",
    "..ogsoosssoosgo.",
    "..ogoowooowoogo.",
    "..ogsoosssoosgo.",
    "..oGsssssssssGo.",
    "...osbsssssbso..",
    "...ossosssosso..",
    "....ossooossSo..",
    ".....oSsssSo....",
    "......oSSSo.....",
    "....oo1ooo1oo...",
    "..oo1111111111o.",
    ".o111w11111w111o",
    ".o1111w111w1111o",
    "o111111ww1111111",
    "o111111111111111",
    "o111111111111111",
]
WEST = [
    "................",
    "....oooooooo....",
    "...ohhhhhhhhho..",
    "..ohhhhhHhhhhho.",
    "..ohhhHhhhhhhho.",
    ".ohhHhhhhhhHhhho",
    ".ohHsssHhsssHhho",
    ".ohssssssssssho.",
    "..ossHHssHHsso..",
    "..osswossowsso..",
    "..ossssssssssSo.",
    "...osssssssssSo.",
    "...ossosssossSo.",
    "...osssooossSo..",
    "....osssssssSo..",
    ".....oSsssSso...",
    "......oSSSo.....",
    "....ooo2s2ooo...",
    "..oo222222222oo.",
    ".o22222222222222",
    ".o222o222222o222",
    "o2222o222222o222",
    "o222222222222222",
    "o222222222222222",
]
EAST = [
    "....oooooooo....",
    "...orrrrrrrrro..",
    "..orrrrRrrrrrro.",
    ".orrrRrrrrrRrrro",
    ".orrRrrrrrrrRrro",
    "orrRsssRrsssRrro",
    "orrsssssssssssro",
    "orrssRRsssRRssro",
    "orrsswosssowssro",
    "orRssssssssssRro",
    "orRbsssssssbsRro",
    "orRsssosssosRrro",
    "orrRsssooosSRrro",
    "orrRosssssSoRrro",
    "orrro.oSSSo.orro",
    "oRro..oSSSo..oro",
    ".oo..oo333oo..o.",
    "....o33333333o..",
    "...o3333333333o.",
    "..o333w3333w333o",
    "..o3333w33w3333o",
    ".o33333333333333",
    ".o33333333333333",
    ".o33333333333333",
]
PORTRAITS = [NORTH, WEST, EAST]     # order: TILEART_PORTRAIT_NORTH, _WEST, _EAST

def check():
    for art in PORTRAITS:
        assert len(art) == 24, len(art)
        for row in art:
            assert len(row) == 16, row
            for ch in row:
                assert ch == '.' or ch in PALETTE or ch == '0', ch
