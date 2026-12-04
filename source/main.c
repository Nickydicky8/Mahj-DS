#include <nds.h>
#include <time.h>
#include "game.h"
#include "input.h"
#include "render.h"

int main(void) {
    GameState game = {0};

    /* Boot signal: colour both screens before anything else, so a white
       screen always means the program never started. */
    videoSetMode(MODE_0_2D);
    videoSetModeSub(MODE_0_2D);
    BG_PALETTE[0] = RGB15(1, 9, 5);
    BG_PALETTE_SUB[0] = RGB15(3, 4, 12);

    render_init();
    /* Seed from the DS real-time clock so each session starts with a new deal. */
    game_new_hand(&game, ((u32)time(NULL) * 2654435761u) ^ 0x20261201u);

    for (;;) {
        swiWaitForVBlank();
        input_update(&game);
        game_advance_ai(&game);
        render_game(&game);
    }
    return 0;
}
