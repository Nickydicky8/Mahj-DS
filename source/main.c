#include <nds.h>
#include <string.h>
#include <time.h>
#include "game.h"
#include "gfx.h"
#include "input.h"
#include "music.h"
#include "record.h"
#include "render.h"
#include "tile_art.h"
#include "title.h"

#define AI_TURN_FRAMES 40

/* A new hand seeded from the DS real-time clock, so every deal is fresh. */
static void deal(GameState *game) {
    game_new_hand(game, ((u32)time(NULL) * 2654435761u) ^
                        ((u32)(game->hand_number + 1) * 0x45D9F3Bu) ^ 0x20261201u);
}

/* Seat the people chosen in setup (player 1 South, then West, North, East),
   give each their icon, and give the computer players random icons that
   nobody chose - new ones every match. */
static void seat_players(GameState *game, const TitleMenu *menu, u32 seed) {
    int p, seat, used[TILEART_ICON_COUNT] = {0};
    u32 rng = seed | 1u;
    game->human_mask = 0;
    memset(game->player_number, 0, sizeof game->player_number);
    memset(game->starred, 0, sizeof game->starred);
    for (p = 0; p < menu->players; ++p) {
        seat = TITLE_PLAYER_SEAT(p);
        game->human_mask |= (u8)(1u << seat);
        game->player_number[seat] = (u8)(p + 1);
        game->player_icon[seat] = (u8)menu->icons[p];
        used[menu->icons[p] % TILEART_ICON_COUNT] = 1;
    }
    for (seat = 0; seat < PLAYER_COUNT; ++seat) {
        int icon;
        if (game->human_mask & (1u << seat)) continue;
        do {
            rng = rng * 1103515245u + 12345u;
            icon = (int)((rng >> 8) % TILEART_ICON_COUNT);
        } while (used[icon]);
        used[icon] = 1;
        game->player_icon[seat] = (u8)icon;
    }
    /* The blind pass is a single-player option. */
    game->blind_pass_enabled = (u8)(menu->blind_pass && menu->players == 1);
    game->call_frames = (u16)title_call_frames(menu);
}

int main(void) {
    static GameState game;
    TitleMenu menu;
    static Record record;
    int in_menu = 1, ai_wait = 0, themed_hand = -1;

    /* Boot signal: colour both screens before anything else, so a white
       screen always means the program never started. */
    videoSetMode(MODE_0_2D);
    videoSetModeSub(MODE_0_2D);
    BG_PALETTE[0] = RGB15(3, 3, 8);
    BG_PALETTE_SUB[0] = RGB15(2, 2, 6);

    render_init();
    music_init();
    title_init(&menu);
    record_init(&record);             /* saving stays OFF until the player turns it on */
    menu.record = &record;

    for (;;) {
        swiWaitForVBlank();
        gfx_vblank();                      /* sprites drawn last frame */
        music_update();                    /* next step of the song, envelopes */
        music_set_enabled(menu.music);

        if (in_menu) {
            if (title_update(&menu)) {
                in_menu = 0;
                seat_players(&game, &menu, (u32)time(NULL) * 2654435761u + menu.frame);
                deal(&game);
                themed_hand = -1;          /* pick this hand's theme below */
            } else {
                music_play(title_song(&menu));  /* the chosen theme's song */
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

        music_play(music_song_for_theme(gfx_theme()));   /* this hand's theme's song */
        game_tick(&game);                  /* call window and call-offer clocks */
        record_note_game(&record, &game);  /* a finished single-player hand is saved */

        /* Pace the computer players: one turn every AI_TURN_FRAMES frames
           (60 frames = 1 second) so you can follow each discard. */
        if (game.phase == PHASE_AI_TURN && game.view_mode == VIEW_RACK && !game.handoff) {
            if (++ai_wait >= AI_TURN_FRAMES) { ai_wait = 0; game_advance_ai(&game); }
        } else {
            ai_wait = 0;
        }
        render_game(&game);
    }
    return 0;
}
