#ifndef MAHJDS_TITLE_H
#define MAHJDS_TITLE_H
/* Title screen and main menu: START GAME, THEME (10 themes or Shuffle) and
   the blind-pass house rule. Settings last until the DS is switched off. */
#include <nds.h>
#include "gfx.h"

#define TITLE_ITEM_START 0
#define TITLE_ITEM_THEME 1
#define TITLE_ITEM_BLIND 2
#define TITLE_ITEM_COUNT 3

/* theme_choice: 0 .. GFX_THEME_COUNT-1 is one theme; TITLE_SHUFFLE picks a
   different theme at random for every hand. */
#define TITLE_SHUFFLE GFX_THEME_COUNT

/* Bottom-screen text rows of the menu (render.c draws them, title.c maps
   touches with the same numbers). */
#define TITLE_ROW_START 3
#define TITLE_ROW_THEME 6     /* label; the theme name is on the next row */
#define TITLE_ROW_BLIND 10    /* label; a one-line explanation below it */
#define TITLE_PREVIEW_ROW 13  /* big sample tiles rows 13-18, ledge row 19 */

typedef struct {
    int item;            /* highlighted menu line */
    int theme_choice;    /* 0..GFX_THEME_COUNT-1 or TITLE_SHUFFLE */
    int blind_pass;      /* 1 = ask for blind passes (house rule; default off) */
    unsigned frame;      /* counts frames for the blinking prompt and previews */
} TitleMenu;

void title_init(TitleMenu *m);
/* Reads the keys and touch screen once (call once per frame instead of
   input_update). Returns 1 when the player starts a game. */
int title_update(TitleMenu *m);
/* The theme to use for a new hand: the chosen one, or with Shuffle a random
   theme different from the current one. `rng` is any changing number. */
int title_theme_for_hand(const TitleMenu *m, u32 rng);

#endif
