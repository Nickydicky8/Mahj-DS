#include "tiles.h"
#include <stdio.h>

static u32 rng_state = 0xA341316Cu;

static u32 next_random(void) {
    /* xorshift32: small and fast enough for a prototype shuffle. */
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

void tiles_build_set(Tile out[TILE_SET_SIZE]) {
    int n = 0;
    int suit, value, copy;

    /* Numbered tiles: 3 suits x 1-9 x 4 copies = 108. */
    for (suit = SUIT_DOTS; suit <= SUIT_CRACKS; ++suit) {
        for (value = 1; value <= 9; ++value) {
            for (copy = 0; copy < 4; ++copy) {
                out[n].suit = (u8)suit;
                out[n++].value = (u8)value;
            }
        }
    }

    /* Winds: 4 values x 4 copies = 16. */
    for (value = WIND_EAST; value <= WIND_NORTH; ++value) {
        for (copy = 0; copy < 4; ++copy) {
            out[n].suit = SUIT_WIND;
            out[n++].value = (u8)value;
        }
    }

    /* Dragons: 3 colors x 4 copies = 12. */
    for (value = DRAGON_RED; value <= DRAGON_WHITE; ++value) {
        for (copy = 0; copy < 4; ++copy) {
            out[n].suit = SUIT_DRAGON;
            out[n++].value = (u8)value;
        }
    }

    /* Eight flowers and eight jokers = 16. */
    for (copy = 0; copy < 8; ++copy) {
        out[n].suit = SUIT_FLOWER;
        out[n++].value = 1;
    }
    for (copy = 0; copy < 8; ++copy) {
        out[n].suit = SUIT_JOKER;
        out[n++].value = 1;
    }
}

void tiles_shuffle(Tile *tiles, int count, u32 seed) {
    int i;
    rng_state ^= (seed != 0) ? seed : 0x9E3779B9u;
    if (rng_state == 0) rng_state = 0x6D2B79F5u;

    for (i = count - 1; i > 0; --i) {
        int j = (int)(next_random() % (u32)(i + 1));
        Tile temp = tiles[i];
        tiles[i] = tiles[j];
        tiles[j] = temp;
    }
}

static int tile_key(Tile tile) {
    return ((int)tile.suit * 16) + (int)tile.value;
}

void tiles_sort(Tile *tiles, int count) {
    int i, j;
    for (i = 1; i < count; ++i) {
        Tile key = tiles[i];
        j = i - 1;
        while (j >= 0 && tile_key(tiles[j]) > tile_key(key)) {
            tiles[j + 1] = tiles[j];
            --j;
        }
        tiles[j + 1] = key;
    }
}

void tile_label(Tile tile, char out[4]) {
    static const char *suit_labels[] = {"D", "B", "C"};
    static const char *wind_labels[] = {"", "E", "S", "W", "N"};
    static const char *dragon_labels[] = {"", "RD", "GD", "WD"};

    if (tile.suit <= SUIT_CRACKS) {
        if (tile.value >= 1 && tile.value <= 9)
            snprintf(out, 4, "%u%s", (unsigned)tile.value, suit_labels[tile.suit]);
        else
            snprintf(out, 4, "??");
    } else if (tile.suit == SUIT_WIND) {
        snprintf(out, 4, "%s", tile.value <= WIND_NORTH ? wind_labels[tile.value] : "?");
    } else if (tile.suit == SUIT_DRAGON) {
        snprintf(out, 4, "%s", tile.value <= DRAGON_WHITE ? dragon_labels[tile.value] : "?");
    } else if (tile.suit == SUIT_FLOWER) {
        snprintf(out, 4, "FL");
    } else if (tile.suit == SUIT_JOKER) {
        snprintf(out, 4, "JK");
    } else {
        snprintf(out, 4, "??");
    }
}

int tiles_validate_set(const Tile tiles[TILE_SET_SIZE]) {
    int counts[7][10] = {{0}};
    int i;

    for (i = 0; i < TILE_SET_SIZE; ++i) {
        Tile t = tiles[i];
        if (t.suit <= SUIT_CRACKS) {
            if (t.value < 1 || t.value > 9) return 0;
        } else if (t.suit == SUIT_WIND) {
            if (t.value < WIND_EAST || t.value > WIND_NORTH) return 0;
        } else if (t.suit == SUIT_DRAGON) {
            if (t.value < DRAGON_RED || t.value > DRAGON_WHITE) return 0;
        } else if (t.suit == SUIT_FLOWER || t.suit == SUIT_JOKER) {
            if (t.value != 1) return 0;
        } else {
            return 0;
        }
        counts[t.suit][t.value]++;
    }

    for (i = 0; i < 3; ++i) {
        int n;
        for (n = 1; n <= 9; ++n) if (counts[i][n] != 4) return 0;
    }
    for (i = 1; i <= 4; ++i) if (counts[SUIT_WIND][i] != 4) return 0;
    for (i = 1; i <= 3; ++i) if (counts[SUIT_DRAGON][i] != 4) return 0;
    if (counts[SUIT_FLOWER][1] != 8 || counts[SUIT_JOKER][1] != 8) return 0;

    return 1;
}
