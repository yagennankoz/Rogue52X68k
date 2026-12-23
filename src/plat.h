/* Copyright (c) 2026 YagenNankoz
 * BSD 3-clause; see LICENSE. */
/* plat.h - X68000 platform layer (display + input) for Rogue 5.2 port.
 *
 * Display model:
 *   - Hybrid rendering: map rows (1..22 of stdscr) are drawn by direct
 *     text-VRAM writes with per-cell 16 colours + reverse; text rows
 *     (message row 0, status row 23, and the whole hw scratch window)
 *     are drawn with IOCS B_PUTMES (4 colours + bold + reverse,
 *     Shift_JIS capable).
 *   - Every window is a cell buffer (character + colour category +
 *     attributes).  refresh() diffs against a physical-screen shadow
 *     and redraws only changed cells / runs.
 *   - Colour categories map to palette indices (plus optional
 *     reverse/bold attributes) through replaceable tables
 *     (plat_set_cat_color / plat_set_cat_attr /
 *     plat_set_palette_rgb); the colour-definition file loader
 *     (color.c) fills these tables.
 *     UI categories are restricted to palette 0..3 (B_PUTMES limit);
 *     map categories may use 0..15, and so may the pane/log
 *     categories, whose runs are recoloured across all four
 *     text planes after B_PUTMES draws the glyphs.
 *   - No printf-family formatting in this layer; plat_format() is a
 *     small self-contained formatter (sprintf is ~8x slower).
 *
 * Input model:
 *   - Command keys: _B_KEYSNS peek + _B_KEYINP, returning raw scan
 *     code + character code + modifier state.  Key assignment policy
 *     is left to the upper layer.
 *   - Held-key / edge detection: _B_BITSNS all-16-group polling with
 *     previous-state diff (tenkey / cursor / simultaneous keys).
 */
#ifndef PLAT_H
#define PLAT_H

#include <stdarg.h>
#include <stddef.h>

typedef unsigned char bool;	/* 4BSD curses provided this */
extern bool _endwin;		/* main.c/save.c reference it */

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

/* Cell buffers are allocated for the wide geometry;
 * the effective geometry is LINES x COLS: normal 80x24 and
 * wide 96x31, both at the top-left origin (0,0) of the
 * 96x32 text screen.  Map rows are 1..LINES-2 in
 * both geometries. */
#define PLAT_COLS 96		/* buffer capacity (wide width) */
#define PLAT_ROWS 31		/* buffer capacity (wide height) */
#define PLAT_MAP_TOP 1		/* stdscr map rows start at 1 */

/* cell attributes */
#define PLAT_ATTR_REVERSE 0x01
#define PLAT_ATTR_BOLD    0x02
#define PLAT_ATTR_MAPFACE 0x04	/* draw this one cell on the ANK
				   map face (TVRAM) even when its
				   row is a text row (the tombstone
				   right slope, whose
				   halfwidth backslash glyph the
				   text face lacks -- ANK 0x5c is
				   a yen sign there).  Cell-only;
				   not a category attribute. */

/* colour categories.  UI categories (drawn via B_PUTMES) must map to
 * palette 0..3; map categories may map to 0..15.  The pane/log
 * categories are text too, but their runs are recoloured over
 * all four text planes (see text_run_cells in plat.c), so they
 * may also map to 0..15. */
#define PLAT_CAT_IS_UI(cat) ((cat) < PLAT_CAT_UI_MAX)
#define PLAT_CAT_IS_PANE(cat) ((cat) >= PLAT_CAT_LOG)

enum plat_cat {
    PLAT_CAT_MSG = 0,		/* message row */
    PLAT_CAT_STATUS,		/* status row */
    PLAT_CAT_LIST,		/* inventory / help / options text */
    PLAT_CAT_PROMPT,		/* prompts, --More--, headings */
    PLAT_CAT_UI_MAX,		/* categories < this are UI (palette 0..3) */

    PLAT_CAT_WALL = PLAT_CAT_UI_MAX,
    PLAT_CAT_FLOOR,
    PLAT_CAT_PASSAGE,
    PLAT_CAT_DOOR,
    PLAT_CAT_STAIRS,
    PLAT_CAT_TRAP,
    PLAT_CAT_PLAYER,
    PLAT_CAT_MONSTER,
    PLAT_CAT_DETECTED,		/* SEEMONST / magic detection */
    PLAT_CAT_GOLD,
    PLAT_CAT_WEAPON,
    PLAT_CAT_ARMOR,
    PLAT_CAT_POTION,
    PLAT_CAT_SCROLL,
    PLAT_CAT_RING,
    PLAT_CAT_STICK,
    PLAT_CAT_FOOD,
    PLAT_CAT_AMULET,
    PLAT_CAT_MAGIC,		/* magic detection '*' */
    /* Pane text categories.  Appended after the map
     * categories so existing category numbers (stored
     * in save canvases) do not shift.  Unlike the UI
     * categories above they may use palette 0..15. */
    PLAT_CAT_LOG,		/* pane message log */
    PLAT_CAT_PANE_LABEL,    /* pane status item names */
    PLAT_CAT_PANE_VALUE,    /* pane status values / other text */
    PLAT_CAT_PANE_SEP,		/* pane separator lines */
    PLAT_CAT_PANE_WARN,     /* HP / hunger in danger: right pane
				   and the normal / wide status line */
    PLAT_CAT_MAX
};

struct plat_cell {
    unsigned short ch;		/* ANK code, or Shift_JIS code (>0xff);
				   0 = continuation cell of a wide char,
				   or blank when cat/attr also blank */
    unsigned char cat;
    unsigned char attr;
};

typedef struct plat_win {
    struct plat_cell cell[PLAT_ROWS][PLAT_COLS];
    int _cury, _curx;		/* curses field names: the game touches
				   curscr->_curx/_cury directly (main.c) */
    int cat;			/* current category for addch/addstr */
    int attr;			/* current attributes (standout etc.) */
    int clearok;		/* next refresh is a full redraw */
    int hybrid;			/* 1 = stdscr (map rows via TVRAM),
				   0 = text window (all rows B_PUTMES) */
    unsigned long text_rows;	/* hybrid window only: bit y set =
				   row y is drawn on the text face
				   (B_PUTMES, Shift_JIS capable)
				   instead of the ANK map face
				   (tombstone name/killer
				   rows, victory screen, etc.).
				   wclear() resets it to 0. */
} WINDOW;

extern WINDOW *stdscr;
extern WINDOW *curscr;		/* alias of stdscr in this layer */
extern int LINES, COLS;

/* lifecycle */
int plat_init(void);		/* 0 on success */
void plat_shutdown(void);	/* restore console size/palette/cursor */
/* Select the display geometry, all at (0,0):
 *   0 = normal: logical and physical 80x24
 *   1 = wide:   logical and physical 96x31 (4x4 dungeon)
 *   2 = pane:   logical 80x24 (3x3 dungeon) on a
 *               physical 96x31 screen, with no message
 *               row at the top: while the pane is shown
 *               the map rows 1..22 draw at physical rows
 *               0..21, row 22 is the log separator, rows
 *               23..29 the log lines (the latest
 *               message at the bottom) and row 30 the
 *               prompt line (logical row 0); the right 16 columns (rows
 *               0..30) are the status pane.  The logical
 *               row 23 (status line) is not drawn;
 *               status lives in the right pane.  Hidden
 *               pane (full-screen text) and the scratch
 *               window draw unshifted.
 * Sets LINES/COLS to the logical geometry; if the display
 * is already up, reconfigures the console region, clears
 * the whole visible text area and invalidates the shadow
 * (next refresh is a full redraw).  Window cell buffers
 * keep their contents; callers clear/redraw as needed. */
#define PLAT_GEOM_NORMAL 0
#define PLAT_GEOM_WIDE   1
#define PLAT_GEOM_PANE   2
void plat_set_geometry(int mode);
int plat_pane_active(void);   /* pane geometry selected */
int plat_pane_shown(void);    /* pane overlay visible now */
/* Pane content: written by the game layer, drawn by
 * wrefresh() over the physical area outside the logical
 * 80x24 window.  plat_pane_line() writes one right-pane
 * row (0..30, 16 columns, Shift_JIS aware, truncated);
 * plat_pane_log_line() writes one log row (0..6) and
 * plat_pane_log_sep() the row-22 separator.  The pane is
 * hidden (blanked) while plat_pane_show(0) is in force,
 * for full-screen text such as the tombstone/ranking. */
void plat_pane_line(int row, const char *str, int cat);
/* Right-pane "label:value" row: up to and including the
 * first ':' in label_cat, the rest in value_cat,
 * padded so the value starts at column align when
 * the label is shorter.  No
 * colon: the whole row is label_cat. */
void plat_pane_kv(int row, const char *str,
		  int label_cat, int value_cat, int align);
void plat_pane_log_line(int row, const char *str, int cat);
void plat_pane_log_sep(const char *str, int cat);
void plat_pane_sep(int row, const char *str, int cat);
void plat_pane_show(int on);
/* Background image: a 16-colour MAG or Pi image (up to
 * the 1024x1024 real screen; the 768x512 visible part
 * shows), judged by the file contents and drawn
 * on the graphics plane behind the text plane.  Whenever
 * the auto-load option is on and a file loaded
 * successfully it is shown in every geometry (normal,
 * wide, pane and full-screen text); monochrome hides it.
 * plat_bg_configure() records the option and file name
 * and (re)loads when they change, retrying a failed load;
 * call it after options are known and whenever they
 * change.  Returns 1 when a background is loaded, 0 when
 * disabled, -1 when enabled but the file is missing or
 * malformed (the game then runs with no background). */
#define PLAT_BG_DEFAULT_FILE "PANEBG.MAG"
int plat_bg_configure(int enabled, const char *filename);
void plat_invalidate(void);	/* force full redraw on next refresh */
int plat_last_diff(void);	/* cells redrawn by last refresh (debug) */
/* Auto colour category for map-row cells written through the plain
 * curses calls (waddch/addch/addstr): the category is derived from
 * the glyph (wall/floor/monster/item/...), with standout monsters
 * mapped to PLAT_CAT_DETECTED.  Explicit plat_*_cat calls bypass it.
 * Turn it off for full-screen text drawn on stdscr (tombstone etc.). */
void plat_set_auto_map_cat(int on);
int plat_auto_map_cat(void);
/* Select which rows of a hybrid window are drawn on
 * the text face (B_PUTMES) instead of the ANK map face, so
 * full-screen text on stdscr (tombstone, victory, quit,
 * damaged-save prompt) can show Shift_JIS while ASCII art
 * rows stay on the map face (whose mirrored backslash glyph
 * the text face lacks: ANK 0x5c is a yen sign there).
 * Mask bit y corresponds to row y; ~0UL = every row.
 * Call after clear()/wclear() (which resets the mask);
 * the next refresh is a full redraw with the text rows'
 * planes cleared first, so no map-colour residue remains. */
void plat_set_text_rows(WINDOW *win, unsigned long mask);
/* Mark one already-written cell for map-face (TVRAM
 * ANK) rendering inside a text row, so a halfwidth backslash
 * keeps its 8-dot mirrored glyph next to Shift_JIS text
 * instead of becoming a yen sign (text face) or a 16-dot
 * fullwidth backslash (which doubles the slope steps).
 * Colour category and bold/reverse of the cell are honoured
 * exactly as on a map row. */
void plat_cell_mapface(WINDOW *win, int y, int x);
/* Insertion caret for line editing: a vertical bar drawn
 * on the boundary between column x-1 and column x of row
 * y (x may be 0 or COLS for the line ends), overlaid
 * directly on the text VRAM planes so the string itself
 * does not shift.  Call plat_caret_show() after the
 * refresh that drew the line, and plat_caret_hide()
 * before the next refresh or input handling; hide
 * restores the overlaid pixels exactly.  Any wrefresh()
 * also hides a shown caret first, so it can never leave
 * residue behind a redraw. */
void plat_caret_show(WINDOW *win, int y, int x);
void plat_caret_hide(void);
/* Move the DOS/IOCS console cursor to a cell of the game
 * screen.  The game draws with B_PUTMES / TVRAM and never
 * moves the console cursor, so it stays wherever startup
 * left it (the home position); a resident FEP echoes its
 * unconfirmed (preedit) string at the console cursor, not
 * at the game's caret, so string editing must park the
 * console cursor on the insertion point before waiting for
 * input or the preedit overwrites the prompt.  The cursor
 * itself stays hidden; the FEP draws its own block. */
void plat_text_cursor(WINDOW *win, int y, int x);
/* Forget the physical shadow of rows y0..y1 so the next
 * refresh repaints them whole.  Used after string-editing
 * input: a FEP's preedit / conversion display is drawn
 * outside the cell buffers, and the differential redraw
 * would otherwise leave its residue on cells the game
 * thinks are unchanged. */
void plat_invalidate_rows(int y0, int y1);
long plat_ticks(void);		/* centiseconds since boot (ONTIME) */
/* Held-key repeat timing from the OS (SWITCH.X) settings in
 * SRAM: repeat delay at $ED003A, repeat interval at $ED003B,
 * each 0..15 (IOCS _KEYDLY/_KEYREP values).  Delay is
 * 200+100*n ms, interval is 30+5*n*n ms; both are returned
 * in centiseconds, rounded to the nearest centisecond.
 * Out-of-range SRAM values fall back to 0.38s / 0.02s. */
int plat_repeat_delay_cs(void);
int plat_repeat_interval_cs(void);

/* colour definition tables (filled by color.c from a definition file) */
#define PLAT_RGB(r, g, b) \
    ((((g) & 31) << 11) | (((r) & 31) << 6) | (((b) & 31) << 1))
int plat_set_cat_color(int cat, int palette); /* -1 if UI cat > 3 */
int plat_cat_color(int cat);
/* Per-category attributes (PLAT_ATTR_*), ORed with the cell's own
 * attributes at render time.  Defaults are all zero. */
int plat_set_cat_attr(int cat, int attr);	/* -1 on bad cat/attr */
int plat_cat_attr(int cat);
void plat_set_palette_rgb(int palette, int rgb); /* applies immediately
						    if initialised */
int plat_palette_rgb(int palette);
void plat_apply_palette(void);
/* Restore palette + category tables to the built-in defaults. */
void plat_reset_colors(void);
/* Built-in default values (for definition-file fallback). */
int plat_default_palette_rgb(int palette);
int plat_default_cat_color(int cat);
int plat_default_cat_attr(int cat);
/* Full redraw of whichever window is currently on screen (no-op
 * before the first refresh); used for immediate colour reload. */
void plat_redraw_current(void);
/* Monochrome mode: ignore the colour definition and draw every
 * category in white on black.  Implemented by crushing the
 * category->palette resolution to palette 3 at render time and
 * forcing palette 0=black / 3=white in hardware, so even a
 * category defined as palette 0 stays visible and a redefined
 * palette 3 cannot tint the result.  Reverse/bold attributes
 * (cell and category) are preserved, so detected monsters stay
 * distinguishable by reversal.  The logical colour tables are
 * untouched; turning it off restores the defined scheme.
 * Takes effect immediately (palette + full redraw). */
void plat_set_monochrome(int on);
int plat_monochrome(void);

/* window basics */
WINDOW *newwin(int lines, int cols, int y, int x); /* one scratch win */
int delwin(WINDOW *win);
int wmove(WINDOW *win, int y, int x);
int move(int y, int x);
int getcury(WINDOW *win);
int getcurx(WINDOW *win);
#define getyx(win, y, x) ((y) = (win)->_cury, (x) = (win)->_curx)

/* output into cell buffers */
void plat_wset_cat(WINDOW *win, int cat);
int waddch(WINDOW *win, int ch);
int addch(int ch);
int mvwaddch(WINDOW *win, int y, int x, int ch);
int mvaddch(int y, int x, int ch);
int waddstr(WINDOW *win, const char *str);	/* Shift_JIS aware */
int addstr(const char *str);
int mvwaddstr(WINDOW *win, int y, int x, const char *str);
int mvaddstr(int y, int x, const char *str);
/* category-explicit variants for colourised map drawing */
int plat_waddch_cat(WINDOW *win, int ch, int cat);
int plat_mvaddch_cat(int y, int x, int ch, int cat);

/* attributes */
int wstandout(WINDOW *win);
int wstandend(WINDOW *win);
int standout(void);
int standend(void);

/* clearing / refresh */
int wclear(WINDOW *win);
int clear(void);
int wclrtoeol(WINDOW *win);
int clrtoeol(void);
int clearok(WINDOW *win, int flag);
int touchwin(WINDOW *win);
int leaveok(WINDOW *win, int flag);
int wrefresh(WINDOW *win);
int refresh(void);

/* reading back the canvas (game logic depends on this: look/chase) */
int winch(WINDOW *win);
int inch(void);
int mvinch(int y, int x);

/* curses lifecycle names used by the game */
WINDOW *initscr(void);
int endwin(void);
int noecho(void);
int echo(void);

/* formatted output without printf (supports %d %i %u %ld %lu %x %X
 * %c %s %%, flags '-' '0', width number or '*', precision '.n',
 * and positional placeholders %1$s / %2$*1$d so a
 * message definition can choose the argument order) */
int plat_vformat(char *buf, int size, const char *fmt, va_list ap);
int plat_format(char *buf, int size, const char *fmt, ...);
/* bounded copy/append for definition-file strings: truncation
 * never leaves a dangling Shift_JIS lead byte */
void plat_strlcpy(char *dst, int size, const char *src);
void plat_strlcat(char *dst, int size, const char *src);
int wprintw(WINDOW *win, const char *fmt, ...);
int printw(const char *fmt, ...);
int mvwprintw(WINDOW *win, int y, int x, const char *fmt, ...);
int mvprintw(int y, int x, const char *fmt, ...);

/* ---------------- input ---------------- */

#define PLAT_MOD_SHIFT 0x01
#define PLAT_MOD_CTRL  0x02

struct plat_key {
    int scan;			/* X68000 scan code */
    int code;			/* character code (0 for special keys) */
    int mods;			/* PLAT_MOD_* at the time of the event */
};

/* scan codes of interest (measured, and from the ix68k
 * source table for the tenkey digits) */
#define PLAT_SCAN_ESC    0x01
#define PLAT_SCAN_DEL    0x37	/* DEL key (CTRL+OPT.1+DEL is reset) */
#define PLAT_SCAN_HOME   0x36	/* HOME key */
#define PLAT_SCAN_LEFT   0x3b
#define PLAT_SCAN_UP     0x3c
#define PLAT_SCAN_RIGHT  0x3d
#define PLAT_SCAN_DOWN   0x3e
#define PLAT_SCAN_KP_CLR 0x3f
#define PLAT_SCAN_KP_DIV 0x40
#define PLAT_SCAN_KP_MUL 0x41
#define PLAT_SCAN_KP_SUB 0x42
#define PLAT_SCAN_KP_7   0x43
#define PLAT_SCAN_KP_8   0x44
#define PLAT_SCAN_KP_9   0x45
#define PLAT_SCAN_KP_ADD 0x46
#define PLAT_SCAN_KP_4   0x47
#define PLAT_SCAN_KP_5   0x48
#define PLAT_SCAN_KP_6   0x49
#define PLAT_SCAN_KP_EQU 0x4a
#define PLAT_SCAN_KP_1   0x4b
#define PLAT_SCAN_KP_2   0x4c
#define PLAT_SCAN_KP_3   0x4d
#define PLAT_SCAN_KP_ENTER 0x4e
#define PLAT_SCAN_KP_0   0x4f
#define PLAT_SCAN_KP_COMMA 0x50
#define PLAT_SCAN_KP_DOT 0x51
#define PLAT_SCAN_ROLLUP 0x38
#define PLAT_SCAN_ROLLDOWN 0x39
#define PLAT_SCAN_F10    0x6c	/* function key F10 (char code 0) */
#define PLAT_SCAN_SHIFT  0x70
#define PLAT_SCAN_CTRL   0x71

/* Non-blocking: returns 1 and fills *key if an event is queued
 * (modifier press/release events included), else 0. */
int plat_key_poll(struct plat_key *key);
/* Blocking command-key read: skips modifier-only events. */
void plat_key_wait(struct plat_key *key);
/* Blocking DOS console read for string editing only:
 * the path a FEP (ASK68K) sits on, so Ctrl+XF1 reaches it
 * and confirmed Shift_JIS bytes come back as key codes.
 * Reading the IOCS queue directly would steal the events
 * from the FEP.  Skips releases and modifier-only events,
 * and keys held at the last plat_key_flush() until they
 * are released. */
void plat_key_queue_wait(struct plat_key *key);
/* String editing on/off: while on, the function-key row
 * (hidden for the game screen) is restored so a FEP's
 * conversion line is visible. */
void plat_fep_mode(int on);
/* Before string editing: drain the queue and wait briefly
 * (bounded) for held keys to release, so ROM repeats do
 * not type into the editor and a stuck BITSNS bit cannot
 * block a key for the whole edit. */
void plat_key_settle(void);
int plat_mods(void);		/* current PLAT_MOD_* state */
void plat_key_flush(void);	/* drop queued key events */
/* --More-- acknowledgement mode: while on, plat_key_poll()
 * also reports a fresh queued press event even when no
 * BITSNS down-edge accompanies it (a missed key-off can
 * leave the level bit set, so a re-press produces no edge;
 * the queued press/release events still arrive).  Presses
 * of keys already held at the last plat_key_flush() are
 * ignored (held-key repeat must not acknowledge) until a
 * queued release for that key is seen. */
void plat_key_ack_mode(int on);

/* Held-key polling (BITSNS): call plat_key_scan() repeatedly;
 * pressed/released report edges since the previous scan. */
void plat_key_scan_init(void);
void plat_key_scan(void);
int plat_key_down(int scan);
int plat_key_pressed(int scan);
int plat_key_released(int scan);

#endif /* PLAT_H */
