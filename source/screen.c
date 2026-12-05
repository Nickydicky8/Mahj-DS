#include "screen.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

unsigned long scr_overflow_count = 0;

void scr_clear(TextScreen *s) {
    memset(s->cell, ' ', sizeof s->cell);
}

static void put_chars(TextScreen *s, int row, int col, const char *text, int limit, int count_overflow) {
    int i;
    if (row < 0 || row >= SCR_ROWS || col < 0) { if (count_overflow) ++scr_overflow_count; return; }
    for (i = 0; text[i] && i < limit; ++i) {
        unsigned char ch = (unsigned char)text[i];
        if (col + i >= SCR_COLS) { if (count_overflow) ++scr_overflow_count; return; }
        s->cell[row][col + i] = (ch >= 32 && ch < 127) ? (char)ch : '?';
    }
}

void scr_text(TextScreen *s, int row, int col, const char *fmt, ...) {
    char buf[96];
    va_list ap;
    va_start(ap, fmt); vsnprintf(buf, sizeof buf, fmt, ap); va_end(ap);
    put_chars(s, row, col, buf, (int)sizeof buf, 1);
}

void scr_center(TextScreen *s, int row, const char *fmt, ...) {
    char buf[96]; int len;
    va_list ap;
    va_start(ap, fmt); vsnprintf(buf, sizeof buf, fmt, ap); va_end(ap);
    len = (int)strlen(buf);
    put_chars(s, row, len >= SCR_COLS ? 0 : (SCR_COLS - len) / 2, buf, (int)sizeof buf, 1);
}

void scr_fit(TextScreen *s, int row, int col, int width, const char *text) {
    if (!text) return;
    if (col + width > SCR_COLS) width = SCR_COLS - col;
    if (width > 0) put_chars(s, row, col, text, width, 0);
}

void scr_wrap(TextScreen *s, int row, int col, int width, int lines, const char *text) {
    int line = 0;
    if (!text) return;
    if (col + width > SCR_COLS) width = SCR_COLS - col;
    while (*text && line < lines && width > 0) {
        int len = 0, cut = -1;
        while (*text == ' ') ++text;
        while (text[len] && len < width) { if (text[len] == ' ') cut = len; ++len; }
        if (text[len] && text[len] != ' ' && cut > 0) len = cut;   /* break at a space */
        put_chars(s, row + line, col, text, len, 0);
        text += len;
        ++line;
    }
}

void scr_rule(TextScreen *s, int row, char ch) {
    if (row >= 0 && row < SCR_ROWS) memset(s->cell[row], ch, SCR_COLS);
}

void scr_present(const TextScreen *want, TextScreen *shown, ScrEmitFn emit, void *ctx) {
    int row, col;
    char run[SCR_COLS + 1];
    for (row = 0; row < SCR_ROWS; ++row) {
        col = 0;
        while (col < SCR_COLS) {
            int start, len;
            if (want->cell[row][col] == shown->cell[row][col]) { ++col; continue; }
            start = col;
            while (col < SCR_COLS && want->cell[row][col] != shown->cell[row][col]) ++col;
            len = col - start;
            memcpy(run, &want->cell[row][start], (size_t)len);
            run[len] = '\0';
            emit(ctx, row, start, run);
            memcpy(&shown->cell[row][start], &want->cell[row][start], (size_t)len);
        }
    }
}
