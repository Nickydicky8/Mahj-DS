#ifndef MAHJDS_SCREEN_H
#define MAHJDS_SCREEN_H
/* Off-screen text buffers for the two 32 x 24 DS text consoles.
   Each frame the game draws into a TextScreen in RAM; scr_present() then
   sends only the characters that changed to the real console. Nothing is
   cleared or reprinted on screen, so there is no flicker or tearing, and text
   can never wrap onto the next line or scroll the screen. */

#define SCR_COLS 32
#define SCR_ROWS 23   /* row 23 is never used: printing there could scroll */

typedef struct TextScreen { char cell[SCR_ROWS][SCR_COLS]; } TextScreen;

void scr_clear(TextScreen *s);
/* Print at (row, col). Text that would run past the right edge is cut off
   and counted in scr_overflow_count (a layout bug; tests require 0). */
void scr_text(TextScreen *s, int row, int col, const char *fmt, ...)
    __attribute__((format(printf, 4, 5)));
/* Centre a line of text on a row (also counts overflow). */
void scr_center(TextScreen *s, int row, const char *fmt, ...)
    __attribute__((format(printf, 3, 4)));
/* Print at most `width` characters (silently shortened; for variable text). */
void scr_fit(TextScreen *s, int row, int col, int width, const char *text);
/* Word-wrap text into `width` columns over at most `lines` rows. */
void scr_wrap(TextScreen *s, int row, int col, int width, int lines, const char *text);
/* Fill a row from col to the right edge with one character. */
void scr_rule(TextScreen *s, int row, char ch);

extern unsigned long scr_overflow_count;

/* Send each run of characters that differs between `want` and `shown` to
   `emit` (row, column, text), then make shown == want. On the DS, emit
   positions the libnds console cursor and prints the run directly. */
typedef void (*ScrEmitFn)(void *ctx, int row, int col, const char *text);
void scr_present(const TextScreen *want, TextScreen *shown, ScrEmitFn emit, void *ctx);

#endif
