#ifndef AMERICAN_MAHJONGG_TILES_H
#define AMERICAN_MAHJONGG_TILES_H

#include <nds.h>

#define TILE_SET_SIZE 152
#define RACK_SIZE 14
#define PLAYER_COUNT 4

typedef enum {
    SUIT_DOTS = 0,
    SUIT_BAMS,
    SUIT_CRACKS,
    SUIT_WIND,
    SUIT_DRAGON,
    SUIT_FLOWER,
    SUIT_JOKER
} TileSuit;

typedef enum {
    WIND_EAST = 1,
    WIND_SOUTH,
    WIND_WEST,
    WIND_NORTH
} WindValue;

typedef enum {
    DRAGON_RED = 1,
    DRAGON_GREEN,
    DRAGON_WHITE
} DragonValue;

typedef struct {
    u8 suit;
    u8 value;
} Tile;

void tiles_build_set(Tile out[TILE_SET_SIZE]);
void tiles_shuffle(Tile *tiles, int count, u32 seed);
void tiles_sort(Tile *tiles, int count);
void tile_label(Tile tile, char out[4]);
int tiles_validate_set(const Tile tiles[TILE_SET_SIZE]);

#endif
