#include <stddef.h>
#include "title.h"
#include "render.h"
#include "tile_art.h"
#include "music.h"
#include "record.h"
#include "game.h"

#define SHUFFLE_PREVIEW_FRAMES 120   /* Shuffle preview: next theme every 2 s */

void title_init(TitleMenu *m) {
    int p;
    m->screen = TITLE_SCREEN_MENU;
    m->item = TITLE_ITEM_START;
    m->theme_choice = 0;             /* Midnight Brass */
    m->blind_pass = 0;               /* house rule: skip the blind-pass question */
    m->call_time = TITLE_CALL_TIME_DEFAULT;
    m->music = 1;
    m->frame = 0;
    m->players = 1;
    m->picking = 0;
    m->icon_cursor = 0;
    for (p = 0; p < 4; ++p) m->icons[p] = p;
    m->record = NULL;
    m->record_view = m->record_scroll = m->record_armed = 0;
}

static const int call_time_frames[TITLE_CALL_TIME_COUNT] = {180, 300, 480, 720, 0};
int title_call_frames(const TitleMenu *m) {
    int k = m->call_time;
    if (k < 0 || k >= TITLE_CALL_TIME_COUNT) k = TITLE_CALL_TIME_DEFAULT;
    return call_time_frames[k];
}
const char *title_call_time_name(int call_time) {
    static const char *const names[TITLE_CALL_TIME_COUNT] = {"3 sec", "5 sec", "8 sec", "12 sec", "Wait for me"};
    return names[(call_time >= 0 && call_time < TITLE_CALL_TIME_COUNT) ? call_time : TITLE_CALL_TIME_DEFAULT];
}

static void change_theme(TitleMenu *m, int step) {
    m->theme_choice = (m->theme_choice + step + TITLE_SHUFFLE + 1) % (TITLE_SHUFFLE + 1);
    /* Live preview: both screens switch at once. */
    gfx_set_theme(m->theme_choice == TITLE_SHUFFLE ? (gfx_theme() + 1) % GFX_THEME_COUNT
                                                   : m->theme_choice);
}

static void change_value(TitleMenu *m, int step) {
    if (m->item == TITLE_ITEM_THEME) change_theme(m, step);
    else if (m->item == TITLE_ITEM_BLIND) m->blind_pass = !m->blind_pass;
    else if (m->item == TITLE_ITEM_CALLS)
        m->call_time = (m->call_time + step + TITLE_CALL_TIME_COUNT) % TITLE_CALL_TIME_COUNT;
    else if (m->item == TITLE_ITEM_MUSIC) m->music = !m->music;
}

int title_song(const TitleMenu *m) {
    return m->theme_choice == TITLE_SHUFFLE ? MUSIC_SONG_PARLOR : music_song_for_theme(m->theme_choice);
}

/* Returns the number (1-4) of the person who took `icon` before `player`, or 0. */
int title_icon_taken(const TitleMenu *m, int icon, int player) {
    int p;
    for (p = 0; p < player && p < 4; ++p) if (m->icons[p] == icon) return p + 1;
    return 0;
}

/* Move the icon cursor, skipping icons other people already took. */
static void move_icon(TitleMenu *m, int step) {
    int k, i = m->icon_cursor;
    for (k = 0; k < TILEART_ICON_COUNT; ++k) {
        i = (i + step + TILEART_ICON_COUNT * 4) % TILEART_ICON_COUNT;
        if (!title_icon_taken(m, i, m->picking)) { m->icon_cursor = i; return; }
    }
}

static void start_picking(TitleMenu *m, int player) {
    m->picking = player;
    m->screen = TITLE_SCREEN_ICONS;
    m->icon_cursor = m->icons[player] % TILEART_ICON_COUNT;
    if (title_icon_taken(m, m->icon_cursor, player)) move_icon(m, 1);
}

/* An icon was chosen: next person, or done (returns 1). */
static int choose_icon(TitleMenu *m) {
    m->icons[m->picking] = m->icon_cursor;
    if (m->picking + 1 < m->players) { start_picking(m, m->picking + 1); return 0; }
    m->screen = TITLE_SCREEN_MENU;
    return 1;
}

static void open_record(TitleMenu *m) {
    m->screen = TITLE_SCREEN_RECORD;
    m->record_view = 0; m->record_scroll = 0; m->record_armed = 0;
}

static int update_menu(TitleMenu *m, u32 down, int touching, int tx, int ty) {
    if (m->theme_choice == TITLE_SHUFFLE && m->frame % SHUFFLE_PREVIEW_FRAMES == 0)
        gfx_set_theme((gfx_theme() + 1) % GFX_THEME_COUNT);
    if (down & KEY_START) { m->screen = TITLE_SCREEN_PLAYERS; return 0; }
    if (down & KEY_UP)   m->item = (m->item + TITLE_ITEM_COUNT - 1) % TITLE_ITEM_COUNT;
    if (down & KEY_DOWN) m->item = (m->item + 1) % TITLE_ITEM_COUNT;
    if (down & (KEY_LEFT | KEY_L))  change_value(m, -1);
    if (down & (KEY_RIGHT | KEY_R)) change_value(m, 1);
    if (down & KEY_A) {
        if (m->item == TITLE_ITEM_START) { m->screen = TITLE_SCREEN_PLAYERS; return 0; }
        if (m->item == TITLE_ITEM_RECORD) { open_record(m); return 0; }
        change_value(m, 1);
    }
    if (touching) {
        int row = ty / 8;
        if (row >= TITLE_ROW_START - 1 && row <= TITLE_ROW_START + 1) {
            m->item = TITLE_ITEM_START;
            m->screen = TITLE_SCREEN_PLAYERS;
        } else if (row >= TITLE_ROW_THEME && row <= TITLE_ROW_THEME + 1) {
            m->item = TITLE_ITEM_THEME;
            change_theme(m, tx < 128 ? -1 : 1);   /* left half: back */
        } else if (row >= TITLE_ROW_BLIND && row <= TITLE_ROW_BLIND + 1) {
            m->item = TITLE_ITEM_BLIND;
            m->blind_pass = !m->blind_pass;
        } else if (row >= TITLE_ROW_CALLS && row <= TITLE_ROW_CALLS + 1) {
            m->item = TITLE_ITEM_CALLS;
            change_value(m, tx < 128 ? -1 : 1);   /* left half: shorter */
        } else if (row >= TITLE_ROW_MUSIC && row <= TITLE_ROW_MUSIC + 1) {
            m->item = TITLE_ITEM_MUSIC;
            m->music = !m->music;
        } else if (row >= TITLE_ROW_RECORD && row <= TITLE_ROW_HINT) {
            m->item = TITLE_ITEM_RECORD;
            open_record(m);
        }
    }
    return 0;
}

static int update_players(TitleMenu *m, u32 down, int touching, int ty) {
    if (down & KEY_B) { m->screen = TITLE_SCREEN_MENU; return 0; }
    if (down & KEY_UP) m->players = m->players > 1 ? m->players - 1 : 4;
    if (down & KEY_DOWN) m->players = m->players < 4 ? m->players + 1 : 1;
    if (touching) {
        int row = ty / 8, k;
        for (k = 0; k < 4; ++k)
            if (row >= TITLE_PLAYERS_ROW0 + k * 3 - 1 && row <= TITLE_PLAYERS_ROW0 + k * 3 + 1) {
                m->players = k + 1;
                down |= KEY_A;
            }
    }
    if (down & (KEY_A | KEY_START)) start_picking(m, 0);
    return 0;
}

static int update_icons(TitleMenu *m, u32 down, int touching, int tx, int ty) {
    if (down & KEY_B) {
        if (m->picking > 0) start_picking(m, m->picking - 1);
        else m->screen = TITLE_SCREEN_PLAYERS;
        return 0;
    }
    if (down & KEY_LEFT) move_icon(m, -1);
    if (down & KEY_RIGHT) move_icon(m, 1);
    if (down & (KEY_UP | KEY_DOWN)) {
        int i = (m->icon_cursor + 7) % TILEART_ICON_COUNT;
        if (!title_icon_taken(m, i, m->picking)) m->icon_cursor = i;
    }
    if (touching) {
        int i;
        for (i = 0; i < TILEART_ICON_COUNT; ++i) {
            int row = i < 7 ? TITLE_ICON_ROW0 : TITLE_ICON_ROW1, col = TITLE_ICON_COL(i);
            if (tx >= col * 8 - 4 && tx < col * 8 + 20 && ty >= row * 8 - 4 && ty < row * 8 + 28 &&
                !title_icon_taken(m, i, m->picking)) {
                m->icon_cursor = i;
                return choose_icon(m);           /* a tap picks it */
            }
        }
    }
    if (down & (KEY_A | KEY_START)) return choose_icon(m);
    return 0;
}

int title_record_list_count(const TitleMenu *m) {
    int lines[CARD_LINE_COUNT];
    if (!m->record) return 0;
    return m->record_view == 0 ? record_top_lines(m->record, lines, CARD_LINE_COUNT) : m->record->hist_count;
}

/* The Record screen: L/R switch the list, UP/DOWN scroll, SELECT twice erases. */
static int update_record(TitleMenu *m, u32 down) {
    int n, max_scroll;
    if (down & KEY_B) { m->screen = TITLE_SCREEN_MENU; m->record_armed = 0; return 0; }
    if ((down & KEY_START) && m->record) {
        record_set_saving(m->record, !m->record->saving);
        m->record_scroll = 0;
        m->record_armed = 0;
        return 0;
    }
    if (down & KEY_SELECT) {
        if (m->record_armed && m->record) {
            record_erase(m->record);
            m->record_scroll = 0;
            m->record_armed = 0;
        } else m->record_armed = 1;
        return 0;
    }
    if (down & ~KEY_TOUCH) m->record_armed = 0;
    if (down & (KEY_L | KEY_R | KEY_LEFT | KEY_RIGHT)) { m->record_view = !m->record_view; m->record_scroll = 0; }
    n = title_record_list_count(m);
    max_scroll = n > TITLE_RECORD_LINES ? n - TITLE_RECORD_LINES : 0;
    if (down & KEY_UP) m->record_scroll -= 1;
    if (down & KEY_DOWN) m->record_scroll += 1;
    if (m->record_scroll > max_scroll) m->record_scroll = max_scroll;
    if (m->record_scroll < 0) m->record_scroll = 0;
    return 0;
}

int title_update(TitleMenu *m) {
    u32 down, key;
    int touching = 0, tx = 0, ty = 0;
    scanKeys();
    down = keysDown();
    ++m->frame;
    if (down & KEY_TOUCH) {
        touchPosition touch;
        touchRead(&touch);
        tx = touch.px; ty = touch.py;
        /* Touch buttons press their key; other taps go to the screen. */
        if (render_button_at(tx, ty, &key)) down |= key;
        else touching = 1;
    }
    switch (m->screen) {
    case TITLE_SCREEN_PLAYERS: return update_players(m, down, touching, ty);
    case TITLE_SCREEN_ICONS:   return update_icons(m, down, touching, tx, ty);
    case TITLE_SCREEN_RECORD:  return update_record(m, down);
    default:                   return update_menu(m, down, touching, tx, ty);
    }
}

int title_theme_for_hand(const TitleMenu *m, u32 rng) {
    int t;
    if (m->theme_choice != TITLE_SHUFFLE) return m->theme_choice;
    /* Any theme but the one showing, so every hand looks different. */
    t = (int)(rng % (GFX_THEME_COUNT - 1));
    if (t >= gfx_theme()) ++t;
    return t;
}
