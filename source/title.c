#include "title.h"

#define SHUFFLE_PREVIEW_FRAMES 120   /* Shuffle preview: next theme every 2 s */

void title_init(TitleMenu *m) {
    m->item = TITLE_ITEM_START;
    m->theme_choice = 0;             /* Midnight Brass */
    m->blind_pass = 0;               /* house rule: skip the blind-pass question */
    m->frame = 0;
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
}

int title_update(TitleMenu *m) {
    u32 down;
    scanKeys();
    down = keysDown();
    ++m->frame;
    if (m->theme_choice == TITLE_SHUFFLE && m->frame % SHUFFLE_PREVIEW_FRAMES == 0)
        gfx_set_theme((gfx_theme() + 1) % GFX_THEME_COUNT);

    if (down & KEY_START) return 1;
    if (down & KEY_UP)   m->item = (m->item + TITLE_ITEM_COUNT - 1) % TITLE_ITEM_COUNT;
    if (down & KEY_DOWN) m->item = (m->item + 1) % TITLE_ITEM_COUNT;
    if (down & (KEY_LEFT | KEY_L))  change_value(m, -1);
    if (down & (KEY_RIGHT | KEY_R)) change_value(m, 1);
    if (down & KEY_A) {
        if (m->item == TITLE_ITEM_START) return 1;
        change_value(m, 1);
    }
    if (down & KEY_TOUCH) {
        touchPosition touch;
        int row;
        touchRead(&touch);
        row = touch.py / 8;
        if (row >= TITLE_ROW_START - 1 && row <= TITLE_ROW_START + 1) {
            m->item = TITLE_ITEM_START;
            return 1;
        }
        if (row >= TITLE_ROW_THEME - 1 && row <= TITLE_ROW_THEME + 2) {
            m->item = TITLE_ITEM_THEME;
            change_theme(m, touch.px < 128 ? -1 : 1);   /* left half: back */
        } else if (row >= TITLE_ROW_BLIND - 1 && row <= TITLE_ROW_BLIND + 2) {
            m->item = TITLE_ITEM_BLIND;
            m->blind_pass = !m->blind_pass;
        }
    }
    return 0;
}

int title_theme_for_hand(const TitleMenu *m, u32 rng) {
    int t;
    if (m->theme_choice != TITLE_SHUFFLE) return m->theme_choice;
    /* Any theme but the one showing, so every hand looks different. */
    t = (int)(rng % (GFX_THEME_COUNT - 1));
    if (t >= gfx_theme()) ++t;
    return t;
}
