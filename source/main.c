#include <nds.h>
#include <time.h>
#include "game.h"
#include "input.h"
#include "render.h"

#define AI_TURN_FRAMES 40

int main(void) {
    GameState game = {0};
    int ai_wait = 0;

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
        /* Pace the opponents: one opponent turn every AI_TURN_FRAMES frames
           (60 frames = 1 second) so you can follow each discard. */
        if (game.phase == PHASE_AI_TURN && game.view_mode == VIEW_RACK) {
            if (++ai_wait >= AI_TURN_FRAMES) { ai_wait = 0; game_advance_ai(&game); }
        } else {
            ai_wait = 0;
        }
        render_game(&game);
    }
    return 0;
}
