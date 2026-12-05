#include <nds.h>
#include <time.h>
#include "game.h"
#include "gfx.h"
#include "input.h"
#include "render.h"
#include "title.h"

#define AI_TURN_FRAMES 40

/* A new hand seeded from the DS real-time clock, so every deal is fresh. */
static void deal(GameState *game) {
    game_new_hand(game, ((u32)time(NULL) * 2654435761u) ^
                        ((u32)(game->hand_number + 1) * 0x45D9F3Bu) ^ 0x20261201u);
}

int main(void) {
    static GameState game;
    TitleMenu menu;
    int in_menu = 1, ai_wait = 0, themed_hand = -1;

    /* Boot signal: colour both screens before anything else, so a white
       screen always means the program never started. */
    videoSetMode(MODE_0_2D);
    videoSetModeSub(MODE_0_2D);
    BG_PALETTE[0] = RGB15(3, 3, 8);
    BG_PALETTE_SUB[0] = RGB15(2, 2, 6);

    render_init();
    title_init(&menu);

    for (;;) {
        swiWaitForVBlank();

        if (in_menu) {
            if (title_update(&menu)) {
                in_menu = 0;
                game.blind_pass_enabled = (u8)menu.blind_pass;
                deal(&game);
                themed_hand = -1;          /* pick this hand's theme below */
            } else {
                render_title(&menu);
                continue;
            }
        } else if (input_update(&game) == INPUT_TO_MENU) {
            in_menu = 1;
            /* Back on the menu, show the theme that is chosen there. */
            if (menu.theme_choice != TITLE_SHUFFLE) gfx_set_theme(menu.theme_choice);
            render_title(&menu);
            continue;
        }

        /* Each new hand: the chosen theme, or a fresh one with Shuffle. */
        if (themed_hand != game.hand_number) {
            themed_hand = game.hand_number;
            gfx_set_theme(title_theme_for_hand(&menu, (u32)time(NULL) * 2654435761u + (u32)themed_hand * 40503u));
        }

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
