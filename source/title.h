#ifndef MAHJDS_TITLE_H
#define MAHJDS_TITLE_H
/* Title screen, main menu and game setup:
     MENU     START GAME, THEME (14 themes or Shuffle), Blind pass, Joker
              calls, Music
     PLAYERS  1 player against the computer, or 2-4 people passing the DS
     ICONS    each person picks a player icon (14: 7 people, 7 animals)
   Settings last until the DS is switched off. */
#include <nds.h>
#include "gfx.h"

#define TITLE_SCREEN_MENU    0
#define TITLE_SCREEN_PLAYERS 1
#define TITLE_SCREEN_ICONS   2

#define TITLE_ITEM_START 0
#define TITLE_ITEM_THEME 1
#define TITLE_ITEM_BLIND 2
#define TITLE_ITEM_CALLS 3
#define TITLE_ITEM_MUSIC 4
#define TITLE_ITEM_COUNT 5

/* theme_choice: 0 .. GFX_THEME_COUNT-1 is one theme; TITLE_SHUFFLE picks a
   different theme at random for every hand. */
#define TITLE_SHUFFLE GFX_THEME_COUNT

/* Bottom-screen text rows (render.c draws them, title.c maps touches with
   the same numbers). */
#define TITLE_ROW_START 2
#define TITLE_ROW_THEME 4     /* label; the theme name is on the next row */
#define TITLE_ROW_BLIND 7     /* label; a one-line explanation below it */
#define TITLE_ROW_CALLS 10    /* label; a one-line explanation below it */
#define TITLE_ROW_MUSIC 13    /* label and the theme's song on one row */
#define TITLE_PREVIEW_ROW 15  /* big sample tiles rows 15-20, ledge row 21, help row 22 */
#define TITLE_PLAYERS_ROW0 3  /* players screen: options on rows 3, 6, 9, 12 */
#define TITLE_ICON_ROW0 4     /* icon picker: icons rows 4-6 and 10-12 */
#define TITLE_ICON_ROW1 10
#define TITLE_ICON_COL(i) (2 + ((i) % 7) * 4)

typedef struct {
    int screen;          /* TITLE_SCREEN_* */
    int item;            /* highlighted menu line */
    int theme_choice;    /* 0..GFX_THEME_COUNT-1 or TITLE_SHUFFLE */
    int blind_pass;      /* 1 = ask for blind passes (house rule; default off) */
    int joker_calls;     /* 1 = offer calls that need a Joker (default on) */
    int music;           /* 1 = play music (default on) */
    unsigned frame;      /* counts frames for the blinking prompt and previews */
    int players;         /* 1-4 people; the computer fills the other seats */
    int picking;         /* which person is choosing an icon (0-based) */
    int icon_cursor;     /* highlighted icon, 0-13 */
    int icons[4];        /* icon chosen by each person */
} TitleMenu;

/* Seat of person 0-3: player 1 sits South, then West, North, East. */
#define TITLE_PLAYER_SEAT(p) (((p) + 1) % 4)

void title_init(TitleMenu *m);
/* Reads the keys and touch screen once (call once per frame instead of
   input_update). Returns 1 when setup is finished and the game should start. */
int title_update(TitleMenu *m);
/* The theme to use for a new hand: the chosen one, or with Shuffle a random
   theme different from the current one. `rng` is any changing number. */
int title_theme_for_hand(const TitleMenu *m, u32 rng);
/* Is icon `icon` already taken by a person before `player`? */
int title_icon_taken(const TitleMenu *m, int icon, int player);
/* The song for the menu: the chosen theme's song (Parlor Breeze with Shuffle). */
int title_song(const TitleMenu *m);

#endif
