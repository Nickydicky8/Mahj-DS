#ifndef MAHJDS_TITLE_H
#define MAHJDS_TITLE_H
/* Title screen, main menu and game setup:
     MENU     START GAME, THEME (16 themes or Shuffle), Blind pass, Call time,
              Music, Record
     RECORD   the player's results and the hands won (saved in a file)
     PLAYERS  1 player against the computer, or 2-4 people passing the DS
     ICONS    each person picks a player icon (14: 7 people, 7 animals)
   Settings last until the DS is switched off. */
#include <nds.h>
#include "gfx.h"

struct Record;

#define TITLE_SCREEN_MENU    0
#define TITLE_SCREEN_PLAYERS 1
#define TITLE_SCREEN_ICONS   2
#define TITLE_SCREEN_RECORD  3

#define TITLE_ITEM_START 0
#define TITLE_ITEM_THEME 1
#define TITLE_ITEM_BLIND 2
#define TITLE_ITEM_CALLS 3     /* call time: how long you get to call a tile */
#define TITLE_ITEM_MUSIC 4
#define TITLE_ITEM_RECORD 5
#define TITLE_ITEM_COUNT 6

/* Call time choices (menu): 3 s, 5 s, 8 s, 12 s, or wait for the player. */
#define TITLE_CALL_TIME_COUNT   5
#define TITLE_CALL_TIME_DEFAULT 1

/* theme_choice: 0 .. GFX_THEME_COUNT-1 is one theme; TITLE_SHUFFLE picks a
   different theme at random for every hand. */
#define TITLE_SHUFFLE GFX_THEME_COUNT

/* Bottom-screen text rows (render.c draws them, title.c maps touches with
   the same numbers). */
#define TITLE_ROW_START 2
#define TITLE_ROW_THEME 4     /* label; the theme name is on the next row */
#define TITLE_ROW_BLIND 7     /* each of these takes its row and the blank row below */
#define TITLE_ROW_CALLS 9
#define TITLE_ROW_MUSIC 11    /* label and the theme's song on one row */
#define TITLE_ROW_RECORD 13
#define TITLE_ROW_HINT 14     /* one line about the highlighted item */
#define TITLE_PREVIEW_ROW 15  /* big sample tiles rows 15-20, ledge row 21, help row 22 */
#define TITLE_RECORD_LINES 7  /* record screen: lines shown at once */
#define TITLE_PLAYERS_ROW0 3  /* players screen: options on rows 3, 6, 9, 12 */
#define TITLE_ICON_ROW0 4     /* icon picker: icons rows 4-6 and 10-12 */
#define TITLE_ICON_ROW1 10
#define TITLE_ICON_COL(i) (2 + ((i) % 7) * 4)

typedef struct {
    int screen;          /* TITLE_SCREEN_* */
    int item;            /* highlighted menu line */
    int theme_choice;    /* 0..GFX_THEME_COUNT-1 or TITLE_SHUFFLE */
    int blind_pass;      /* 1 = ask for blind passes (house rule; default off) */
    int call_time;       /* 0-4: 3 s, 5 s (default), 8 s, 12 s, wait for me */
    int music;           /* 1 = play music (default on) */
    unsigned frame;      /* counts frames for the blinking prompt and previews */
    int players;         /* 1-4 people; the computer fills the other seats */
    int picking;         /* which person is choosing an icon (0-based) */
    int icon_cursor;     /* highlighted icon, 0-13 */
    int icons[4];        /* icon chosen by each person */
    struct Record *record;   /* the saved results (may be NULL in tests) */
    int record_view;     /* 0 = hands won, 1 = recent results */
    int record_scroll;   /* first line shown */
    int record_armed;    /* SELECT pressed once: press again to erase */
} TitleMenu;

/* Frames to call a tile for this setting; 0 = no timer. */
int title_call_frames(const TitleMenu *m);
const char *title_call_time_name(int call_time);
/* Lines in the Record list shown (hands won, or recent results). */
int title_record_list_count(const TitleMenu *m);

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
