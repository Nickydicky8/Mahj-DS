#include <nds.h>
#include <time.h>
#include "game.h"
#include "input.h"
#include "render.h"

int main(void) {
    GameState game = {0};

    render_init();
    /* Seed from the DS real-time clock so each session starts with a new deal. */
    game_new_hand(&game, ((u32)time(NULL) * 2654435761u) ^ 0x20261201u);

    /* libnds 2.x power-management-aware main loop. */
    while (pmMainLoop()) {
        swiWaitForVBlank();
        input_update(&game);
        game_advance_ai(&game);
        render_game(&game);
    }

    return 0;
}
