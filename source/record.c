#include "record.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fat.h>

#define RECORD_MAGIC0 'M'
#define RECORD_MAGIC1 'J'
#define RECORD_MAGIC2 'D'
#define RECORD_MAGIC3 'R'
#define RECORD_FORMAT 1

static char record_path[96] = "MahjDS-record.dat";
static int fat_ready;

void record_set_path(const char *path) {
    snprintf(record_path, sizeof record_path, "%s", path);
    fat_ready = 0;                     /* (tests) ask the filesystem again */
}

void record_init(Record *r) {
    memset(r, 0, sizeof *r);
    r->storage = RECORD_STORAGE_OFF;
}

/* ---------------------------------------------------------- serialisation */

static u32 crc32_of(const u8 *p, int n) {
    u32 crc = 0xFFFFFFFFu;
    int i, k;
    for (i = 0; i < n; ++i) {
        crc ^= p[i];
        for (k = 0; k < 8; ++k) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}
static int put8(u8 *o, int cap, int n, u32 v) { if (n < 0 || n >= cap) return -1; o[n] = (u8)v; return n + 1; }
static int put16(u8 *o, int cap, int n, u32 v) { n = put8(o, cap, n, v); return n < 0 ? n : put8(o, cap, n, v >> 8); }
static int put32(u8 *o, int cap, int n, u32 v) { n = put16(o, cap, n, v); return n < 0 ? n : put16(o, cap, n, v >> 16); }

int record_encode(const Record *r, u8 *out, int capacity) {
    int n = 0, i;
    u32 crc;
    n = put8(out, capacity, n, RECORD_MAGIC0); n = put8(out, capacity, n, RECORD_MAGIC1);
    n = put8(out, capacity, n, RECORD_MAGIC2); n = put8(out, capacity, n, RECORD_MAGIC3);
    n = put8(out, capacity, n, RECORD_FORMAT);
    n = put8(out, capacity, n, CARD_LINE_COUNT);
    n = put8(out, capacity, n, RECORD_HISTORY);
    n = put32(out, capacity, n, r->hands);       n = put32(out, capacity, n, r->wins);
    n = put32(out, capacity, n, r->wins_self);   n = put32(out, capacity, n, r->wins_discard);
    n = put32(out, capacity, n, r->lost);        n = put32(out, capacity, n, r->wall);
    n = put32(out, capacity, n, r->points_total); n = put16(out, capacity, n, r->best_points);
    for (i = 0; i < CARD_LINE_COUNT && n >= 0; ++i) n = put16(out, capacity, n, r->line_wins[i]);
    for (i = 0; i < RECORD_HISTORY && n >= 0; ++i) {
        n = put8(out, capacity, n, r->hist_result[i]);
        n = put8(out, capacity, n, r->hist_line[i]);
        n = put8(out, capacity, n, r->hist_points[i]);
    }
    n = put8(out, capacity, n, r->hist_count); n = put8(out, capacity, n, r->hist_next);
    if (n < 0) return 0;
    crc = crc32_of(out, n);
    n = put32(out, capacity, n, crc);
    return n < 0 ? 0 : n;
}

typedef struct { const u8 *p; int n, pos, bad; } Reader;
static u32 get8(Reader *rd) { if (rd->pos >= rd->n) { rd->bad = 1; return 0; } return rd->p[rd->pos++]; }
static u32 get16(Reader *rd) { u32 a = get8(rd); return a | (get8(rd) << 8); }
static u32 get32(Reader *rd) { u32 a = get16(rd); return a | (get16(rd) << 16); }

int record_decode(Record *r, const u8 *data, int size) {
    Reader rd;
    Record t;
    int i;
    u32 crc;
    if (size < 12 || size > RECORD_FILE_MAX) return 0;
    crc = (u32)data[size - 4] | ((u32)data[size - 3] << 8) | ((u32)data[size - 2] << 16) | ((u32)data[size - 1] << 24);
    if (crc32_of(data, size - 4) != crc) return 0;
    rd.p = data; rd.n = size - 4; rd.pos = 0; rd.bad = 0;
    if (get8(&rd) != RECORD_MAGIC0 || get8(&rd) != RECORD_MAGIC1 || get8(&rd) != RECORD_MAGIC2 ||
        get8(&rd) != RECORD_MAGIC3) return 0;
    if (get8(&rd) != RECORD_FORMAT || get8(&rd) != CARD_LINE_COUNT || get8(&rd) != RECORD_HISTORY) return 0;
    record_init(&t);
    t.hands = get32(&rd); t.wins = get32(&rd); t.wins_self = get32(&rd); t.wins_discard = get32(&rd);
    t.lost = get32(&rd); t.wall = get32(&rd); t.points_total = get32(&rd);
    t.best_points = (u16)get16(&rd);
    for (i = 0; i < CARD_LINE_COUNT; ++i) t.line_wins[i] = (u16)get16(&rd);
    for (i = 0; i < RECORD_HISTORY; ++i) {
        t.hist_result[i] = (u8)get8(&rd); t.hist_line[i] = (u8)get8(&rd); t.hist_points[i] = (u8)get8(&rd);
    }
    t.hist_count = (u8)get8(&rd); t.hist_next = (u8)get8(&rd);
    if (rd.bad || rd.pos != rd.n) return 0;
    /* Values must make sense (a file edited by hand must not crash the game). */
    if (t.hist_count > RECORD_HISTORY || t.hist_next >= RECORD_HISTORY) return 0;
    if (t.wins != t.wins_self + t.wins_discard || t.hands != t.wins + t.lost + t.wall) return 0;
    for (i = 0; i < RECORD_HISTORY; ++i)
        if (t.hist_result[i] > RECORD_RESULT_WALL ||
            (t.hist_line[i] != 255 && t.hist_line[i] >= CARD_LINE_COUNT)) return 0;
    *r = t;
    return 1;
}

/* ------------------------------------------------------------------- file */

int record_set_saving(Record *r, int on) {
    FILE *f;
    u8 buf[RECORD_FILE_MAX + 1];
    size_t got;
    Record loaded;
    if (!on) { r->saving = 0; r->storage = RECORD_STORAGE_OFF; return 0; }
    if (!fat_ready) fat_ready = fatInitDefault() ? 1 : 0;
    if (!fat_ready) { r->saving = 0; r->storage = RECORD_STORAGE_NONE; return 0; }
    r->saving = 1;
    f = fopen(record_path, "rb");
    if (!f) {
        /* No file yet: keep this session's hands and write them now. */
        r->storage = RECORD_STORAGE_NEW;
        if (r->hands) record_save(r);
        return 1;
    }
    got = fread(buf, 1, sizeof buf, f);
    fclose(f);
    if (got > 0 && got <= RECORD_FILE_MAX && record_decode(&loaded, buf, (int)got)) {
        *r = loaded;                    /* the saved record replaces this session's */
        r->saving = 1;
        r->storage = RECORD_STORAGE_LOADED;
    } else {
        r->storage = RECORD_STORAGE_DAMAGED;
    }
    return 1;
}

void record_open(Record *r) {
    record_init(r);
    record_set_saving(r, 1);
}

int record_save(Record *r) {
    u8 buf[RECORD_FILE_MAX];
    char tmp[sizeof record_path + 8];
    int n;
    FILE *f;
    if (!r->saving) return 0;           /* saving is OFF: never touch the card */
    if (!fat_ready) { r->storage = RECORD_STORAGE_NONE; return 0; }
    n = record_encode(r, buf, (int)sizeof buf);
    if (n <= 0) { r->storage = RECORD_STORAGE_FAILED; return 0; }
    /* Write a temporary file first, so a power cut mid-save keeps the old one. */
    snprintf(tmp, sizeof tmp, "%s.tmp", record_path);
    f = fopen(tmp, "wb");
    if (f) {
        int ok = fwrite(buf, 1, (size_t)n, f) == (size_t)n;
        ok = (fclose(f) == 0) && ok;
        if (ok) {
            remove(record_path);
            if (rename(tmp, record_path) == 0) { r->storage = RECORD_STORAGE_SAVED; return 1; }
        }
        remove(tmp);
    }
    /* Some storage cannot rename: write the file directly. */
    f = fopen(record_path, "wb");
    if (f) {
        int ok = fwrite(buf, 1, (size_t)n, f) == (size_t)n;
        ok = (fclose(f) == 0) && ok;
        if (ok) { r->storage = RECORD_STORAGE_SAVED; return 1; }
    }
    r->storage = RECORD_STORAGE_FAILED;
    return 0;
}

/* ------------------------------------------------------------- the numbers */

void record_add_hand(Record *r, int result, int line, int points) {
    if (result < RECORD_RESULT_SELF || result > RECORD_RESULT_WALL) return;
    if (points < 0) points = 0;
    if (points > 255) points = 255;
    ++r->hands;
    if (result == RECORD_RESULT_SELF || result == RECORD_RESULT_DISCARD) {
        ++r->wins;
        if (result == RECORD_RESULT_SELF) ++r->wins_self; else ++r->wins_discard;
        r->points_total += (u32)points;
        if (points > r->best_points) r->best_points = (u16)points;
        if (line >= 0 && line < CARD_LINE_COUNT && r->line_wins[line] < 65535) ++r->line_wins[line];
    } else if (result == RECORD_RESULT_LOST) {
        ++r->lost;
    } else {
        ++r->wall;
    }
    r->hist_result[r->hist_next] = (u8)result;
    r->hist_line[r->hist_next] = (u8)((line >= 0 && line < CARD_LINE_COUNT && result <= RECORD_RESULT_DISCARD) ? line : 255);
    r->hist_points[r->hist_next] = (u8)((result <= RECORD_RESULT_DISCARD) ? points : 0);
    r->hist_next = (u8)((r->hist_next + 1) % RECORD_HISTORY);
    if (r->hist_count < RECORD_HISTORY) ++r->hist_count;
}

/* "2026-07" -> catalogue row 6, then the printed line (5a/5b style). */
static int winning_line(const GameState *g) {
    const char *dash = strchr(g->winning_hand_id, '-');
    int row;
    if (!dash) return -1;
    row = atoi(dash + 1) - 1;
    if (row < 0 || row >= CARD_CATALOG_COUNT) return -1;
    return card_line_find(row, g->winning_alt);
}

int record_note_game(Record *r, GameState *g) {
    int result, line = -1, points = 0;
    if (!r || !g || g->hand_recorded) return 0;
    if (g->phase != PHASE_HAND_WON && g->phase != PHASE_HAND_OVER) return 0;
    g->hand_recorded = 1;                    /* once per hand, whatever happens */
    if (game_human_count(g) != 1) return 0;  /* pass and play is not counted */
    if (g->phase == PHASE_HAND_OVER) result = RECORD_RESULT_WALL;
    else if (g->winner_seat == GAME_VIEWER(g)) {
        result = g->win_by_discard ? RECORD_RESULT_DISCARD : RECORD_RESULT_SELF;
        line = winning_line(g);
        points = g->winning_points;
    } else result = RECORD_RESULT_LOST;
    record_add_hand(r, result, line, points);
    record_save(r);
    return 1;
}

int record_recent(const Record *r, int k, int *result, int *line, int *points) {
    int idx;
    if (k < 0 || k >= r->hist_count) return 0;
    idx = ((int)r->hist_next - 1 - k + RECORD_HISTORY * 2) % RECORD_HISTORY;
    if (result) *result = r->hist_result[idx];
    if (line) *line = r->hist_line[idx] == 255 ? -1 : r->hist_line[idx];
    if (points) *points = r->hist_points[idx];
    return 1;
}

int record_top_lines(const Record *r, int *lines, int capacity) {
    int i, j, n = 0, tmp;
    int all[CARD_LINE_COUNT];
    for (i = 0; i < CARD_LINE_COUNT; ++i) if (r->line_wins[i]) all[n++] = i;
    /* insertion sort (stable): most wins first, card order on ties */
    for (i = 1; i < n; ++i)
        for (j = i; j > 0 && r->line_wins[all[j - 1]] < r->line_wins[all[j]]; --j) {
            tmp = all[j]; all[j] = all[j - 1]; all[j - 1] = tmp;
        }
    if (n > capacity) n = capacity;
    for (i = 0; i < n; ++i) lines[i] = all[i];
    return n;
}

void record_erase(Record *r) {
    u8 storage = r->storage, saving = r->saving;
    record_init(r);
    r->storage = storage;
    r->saving = saving;
    record_save(r);
}
