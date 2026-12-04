#include <assert.h>
#include <stdio.h>
#include "tiles.h"
int main(void) {
    Tile set[TILE_SET_SIZE], copy[TILE_SET_SIZE];
    int i;
    tiles_build_set(set);
    assert(tiles_validate_set(set));
    for (i=0;i<TILE_SET_SIZE;i++) copy[i]=set[i];
    tiles_shuffle(copy,TILE_SET_SIZE,0x12345678u);
    assert(tiles_validate_set(copy));
    tiles_sort(copy,TILE_SET_SIZE);
    assert(tiles_validate_set(copy));
    puts("PASS: 152-tile American set, shuffle and sort preserve counts.");
    return 0;
}
