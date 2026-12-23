/* Copyright (c) 2026 YagenNankoz
 * BSD 3-clause; see LICENSE. */
/* plat.c - X68000 platform layer (display + input) for Rogue 5.2.
 * See plat.h for the model.
 *
 * The geometries (normal 80x24, wide 96x31, and pane:
 * logical 80x24 on a physical 96x31 screen) sit at the
 * top-left origin (0,0) of the 96x32 text screen.
 */
#include <string.h>
#include <stdlib.h>
#include <x68k/iocs.h>
#include <x68k/dos.h>
#include "plat.h"

bool _endwin = 1;
int LINES = 24;			/* logical geometry */
int COLS = 80;
static int plat_geom = PLAT_GEOM_NORMAL;
static int phys_cols = 80;   /* physical console region */
static int phys_rows = 24;

/* Physical origin of the game area in the 96x32 screen:
 * both normal 80x24 and wide 96x31 sit at (0,0), with the
 * function-key row hidden.  Map rows are
 * 1..LINES-2.  The origin variables are kept so the TVRAM
 * and B_PUTMES paths share one definition. */
static int plat_origin_x = 0;
static int plat_origin_y = 0;
#define PLAT_ORIGIN_X plat_origin_x
#define PLAT_ORIGIN_Y plat_origin_y
#define PLAT_MAP_BOT (LINES - 2)

/* ---------------- colour tables ---------------- */

/* palette RGB (GRB555, intensity bit 0).  0..3 keep the IOCS default
 * meaning (black/cyan/yellow/white) so B_PUTMES text looks sane. */
static const int default_palette_rgb[16] = {
    PLAT_RGB(0, 0, 0),		/* 0 black */
    PLAT_RGB(0, 31, 31),	/* 1 cyan */
    PLAT_RGB(31, 31, 0),	/* 2 yellow */
    PLAT_RGB(31, 31, 31),	/* 3 white */
    PLAT_RGB(31, 0, 0),		/* 4 red */
    PLAT_RGB(0, 31, 0),		/* 5 green */
    PLAT_RGB(8, 8, 31),		/* 6 blue */
    PLAT_RGB(31, 0, 31),	/* 7 magenta */
    PLAT_RGB(31, 16, 0),	/* 8 orange */
    PLAT_RGB(16, 31, 16),	/* 9 light green */
    PLAT_RGB(16, 16, 31),	/* 10 light blue */
    PLAT_RGB(31, 16, 24),	/* 11 pink */
    PLAT_RGB(10, 10, 10),	/* 12 dark grey */
    PLAT_RGB(24, 24, 24),	/* 13 grey */
    PLAT_RGB(31, 28, 16),	/* 14 pale yellow */
    PLAT_RGB(24, 24, 31)	/* 15 pale blue-white */
};

/* category -> palette.  UI categories stay within 0..3;
 * pane/log categories may use 0..15.
 * The built-in default scheme matches the bundled
 * COLOR.TXT. */
static const unsigned char default_cat_color[PLAT_CAT_MAX] = {
    3,				/* MSG white */
    3,				/* STATUS white */
    3,				/* LIST white */
    1,				/* PROMPT cyan */
    3,				/* WALL white */
    12,				/* FLOOR dark grey */
    13,				/* PASSAGE grey */
    1,				/* DOOR cyan */
    14,				/* STAIRS pale yellow */
    4,				/* TRAP red */
    9,				/* PLAYER light green */
    10,				/* MONSTER light blue */
    7,				/* DETECTED magenta */
    14,				/* GOLD pale yellow */
    14,				/* WEAPON pale yellow */
    14,				/* ARMOR pale yellow */
    14,				/* POTION pale yellow */
    14,				/* SCROLL pale yellow */
    14,				/* RING pale yellow */
    14,				/* STICK pale yellow */
    14,				/* FOOD pale yellow */
    10,				/* AMULET light blue */
    7,				/* MAGIC magenta */
    3,				/* LOG white */
    13,				/* PANE_LABEL grey */
    3,				/* PANE_VALUE white */
    13,				/* PANE_SEP grey */
    2				/* PANE_WARN yellow */
};

static int palette_rgb[16];
static unsigned char cat_color[PLAT_CAT_MAX];
static unsigned char cat_attr[PLAT_CAT_MAX];	/* PLAT_ATTR_* per category */
static int colors_ready;
static int monochrome;

/* Hardware value for a palette entry, honouring monochrome. */
static int hw_palette_rgb(int palette)
{
    if (monochrome)
	return palette == 0 ? PLAT_RGB(0, 0, 0) : PLAT_RGB(31, 31, 31);
    return palette_rgb[palette];
}

static void ensure_colors(void)
{
    if (!colors_ready) {
	memcpy(palette_rgb, default_palette_rgb, sizeof(palette_rgb));
	memcpy(cat_color, default_cat_color, sizeof(cat_color));
	memset(cat_attr, 0, sizeof(cat_attr));
	colors_ready = 1;
    }
}

static int initialised;
static void bg_sync(void);
void plat_strlcpy(char *dst, int size, const char *src);
static int saved_consol_x2 = 95, saved_consol_y2 = 30;
static int saved_palette[16];
static int saved_fnkmod = -1;

int plat_set_cat_color(int cat, int palette)
{
    ensure_colors();
    if (cat < 0 || cat >= PLAT_CAT_MAX || palette < 0 || palette > 15)
	return -1;
    if (PLAT_CAT_IS_UI(cat) && palette > 3)
	return -1;		/* B_PUTMES reaches palette 0..3 only;
				   pane/log runs are recoloured
				   over all four planes instead */
    cat_color[cat] = (unsigned char)palette;
    plat_invalidate();
    return 0;
}

int plat_cat_color(int cat)
{
    ensure_colors();
    if (cat < 0 || cat >= PLAT_CAT_MAX)
	return 3;
    return cat_color[cat];
}

void plat_set_palette_rgb(int palette, int rgb)
{
    ensure_colors();
    if (palette < 0 || palette > 15)
	return;
    palette_rgb[palette] = rgb;
    if (initialised)
	_iocs_tpalet2(palette, hw_palette_rgb(palette));
}

int plat_palette_rgb(int palette)
{
    ensure_colors();
    if (palette < 0 || palette > 15)
	return 0;
    return palette_rgb[palette];
}

void plat_apply_palette(void)
{
    int i;
    ensure_colors();
    for (i = 0; i < 16; i++)
	_iocs_tpalet2(i, hw_palette_rgb(i));
}

int plat_set_cat_attr(int cat, int attr)
{
    ensure_colors();
    if (cat < 0 || cat >= PLAT_CAT_MAX)
	return -1;
    if (attr & ~(PLAT_ATTR_REVERSE | PLAT_ATTR_BOLD))
	return -1;
    cat_attr[cat] = (unsigned char)attr;
    plat_invalidate();
    return 0;
}

int plat_cat_attr(int cat)
{
    ensure_colors();
    if (cat < 0 || cat >= PLAT_CAT_MAX)
	return 0;
    return cat_attr[cat];
}

void plat_reset_colors(void)
{
    colors_ready = 0;
    ensure_colors();
    if (initialised)
	plat_apply_palette();
    plat_invalidate();
}

int plat_default_palette_rgb(int palette)
{
    if (palette < 0 || palette > 15)
	return 0;
    return default_palette_rgb[palette];
}

int plat_default_cat_color(int cat)
{
    if (cat < 0 || cat >= PLAT_CAT_MAX)
	return 3;
    return default_cat_color[cat];
}

int plat_default_cat_attr(int cat)
{
    /* the danger warning is bold yellow by default */
    return cat == PLAT_CAT_PANE_WARN ? PLAT_ATTR_BOLD : 0;
}

void plat_set_monochrome(int on)
{
    on = on ? 1 : 0;
    if (monochrome == on)
	return;
    monochrome = on;
    if (initialised)
	plat_apply_palette();
    bg_sync();          /* monochrome hides the background */
    /* no plat_invalidate() -- wrefresh notices the
     * monochrome change via phys_mono and redraws every cell
     * (colour resolution changed), but skips the TVRAM plane
     * clear when the same window stays on screen. */
    plat_redraw_current();
}

int plat_monochrome(void)
{
    return monochrome;
}

/* ---------------- windows ---------------- */

static WINDOW stdscr_win;
static WINDOW scratch_win;
static int scratch_used;
WINDOW *stdscr = &stdscr_win;
WINDOW *curscr = &stdscr_win;

/* physical screen shadow for diffing */
static struct plat_cell phys[PLAT_ROWS][PLAT_COLS];
static int phys_valid;
static WINDOW *phys_win;
static int phys_hybrid;		/* face layout phys was drawn with */
static unsigned long phys_text_rows;
static int phys_mono = -1;	/* monochrome state phys was drawn in */
static int last_diff;

/* Pane overlay (PLAT_GEOM_PANE): cells for the physical
 * area outside the logical 80x24 window -- right pane
 * columns 80..95 rows 0..30, log separator row 22 and
 * log rows 23..29 columns 0..79.  There is no message
 * row at the top in pane geometry: while the pane is
 * shown, the logical window is drawn shifted up one row
 * (map rows 1..22 at physical rows 0..21) and the
 * logical message row 0 at physical row 30, below the
 * log, as the prompt line (real messages go straight
 * to the bottom of the log; see io.c); the logical
 * status row 23 is not drawn (the right pane carries
 * the status).  Full-screen text (pane hidden: name
 * prompt, tombstone, ranking) draws unshifted.  The
 * scratch window (inventory, options, help, discovery
 * and detection lists) keeps its rows 0..22 in place
 * while the pane is shown, but its last row -- the
 * key guide every such screen puts there ("--Press
 * space to continue--" and friends) -- moves to the
 * prompt line at physical row 30, and the log
 * separator is not overlaid on its row 22; otherwise
 * the overlay, drawn after the logical window, would
 * paint the log over the guide and the separator over
 * the list's last row.  The overlay is drawn by
 * wrefresh() after the logical window, diffed against
 * pane_phys. */
static struct plat_cell pane_cell[PLAT_ROWS][PLAT_COLS];
static struct plat_cell pane_phys[PLAT_ROWS][PLAT_COLS];
static int pane_phys_valid;
static int pane_shown = 1;

int plat_pane_active(void) { return plat_geom == PLAT_GEOM_PANE; }
int plat_pane_shown(void) { return plat_pane_active() && pane_shown; }

/* Physical row for a logical row of win under the pane
 * shift described above; identity outside it. */
static int pane_shifted(WINDOW *win)
{
    return plat_pane_active() && pane_shown &&
	win == &stdscr_win && win->hybrid;
}
static int phys_row(WINDOW *win, int y)
{
    if (pane_shifted(win))
	return y == 0 ? 30 : y - 1;
    if (plat_pane_active() && pane_shown &&
	win == &scratch_win && y == LINES - 1)
	return 30;	/* scratch key guide: prompt line */
    return y;
}
static int is_sjis_lead(int c);

static void pane_blank_cell(struct plat_cell *c, int cat)
{
    c->ch = ' ';
    c->cat = (unsigned char)cat;
    c->attr = 0;
}

/* Write str into pane cells starting at (y,x), at most
 * width columns, Shift_JIS aware; the rest is blanked. */
static void pane_write(int y, int x, int width,
		       const char *str, int cat)
{
    int cx = x;
    const unsigned char *p = (const unsigned char *)str;
    while (*p && cx < x + width) {
	int ch;
	if (is_sjis_lead(*p) && p[1]) {
	    if (cx >= x + width - 1)
		break;      /* no room for a wide char */
	    ch = (*p << 8) | p[1];
	    p += 2;
	    pane_cell[y][cx].ch = (unsigned short)ch;
	    pane_cell[y][cx].cat = (unsigned char)cat;
	    pane_cell[y][cx].attr = 0;
	    cx++;
	    pane_cell[y][cx].ch = 0;    /* continuation */
	    pane_cell[y][cx].cat = (unsigned char)cat;
	    pane_cell[y][cx].attr = 0;
	    cx++;
	} else {
	    ch = *p++;
	    if (ch < 0x20 || ch == 0x7f)
		ch = '?';
	    pane_cell[y][cx].ch = (unsigned short)ch;
	    pane_cell[y][cx].cat = (unsigned char)cat;
	    pane_cell[y][cx].attr = 0;
	    cx++;
	}
    }
    while (cx < x + width)
	pane_blank_cell(&pane_cell[y][cx++], cat);
}

void plat_pane_line(int row, const char *str, int cat)
{
    if (row < 0 || row >= PLAT_ROWS)
	return;
    pane_write(row, 80, 16, str, cat);
}

void plat_pane_kv(int row, const char *str,
		  int label_cat, int value_cat, int align)
{
    char buf[96];
    int i, width = 0;
    if (row < 0 || row >= PLAT_ROWS)
	return;
    /* find the first ':' (0x3a cannot be a Shift_JIS
     * second byte, so a byte scan is safe) or the
     * fullwidth colon; label includes the colon */
    for (i = 0; str[i]; ) {
	unsigned char c = (unsigned char)str[i];
	if (c == ':') {
	    i++;
	    width++;
	    break;
	}
	if (is_sjis_lead(c) && str[i + 1]) {
	    if (c == 0x81 && (unsigned char)str[i + 1] == 0x46) {
		i += 2;
		width += 2;
		break;
	    }
	    i += 2;
	    width += 2;
	} else {
	    i++;
	    width++;
	}
    }
    if (!str[i] && width > 0 && str[i - 1] != ':' &&
	!(i >= 2 && (unsigned char)str[i - 2] == 0x81 &&
	  (unsigned char)str[i - 1] == 0x46)) {
	/* no colon: whole row is the label */
	pane_write(row, 80, 16, str, label_cat);
	return;
    }
    if (width >= 16) {
	pane_write(row, 80, 16, str, label_cat);
	return;
    }
    if (i >= (int)sizeof(buf))
	i = sizeof(buf) - 1;
    memcpy(buf, str, i);
    buf[i] = '\0';
    pane_write(row, 80, 16, buf, label_cat);
    if (width < align)
	width = align;
    if (width >= 16)
	return;
    pane_write(row, 80 + width, 16 - width, str + i, value_cat);
}

void plat_pane_log_line(int row, const char *str, int cat)
{
    if (row < 0 || row > 6)
	return;
    pane_write(23 + row, 0, 80, str, cat);
}

static void pane_sep_at(int y, int x, int width,
			const char *str, int cat)
{
    /* "--label----..." across width columns */
    char buf[96];
    int n = 0, i;
    const char *p;
    buf[n++] = '-'; buf[n++] = '-';
    for (p = str; *p && n < width - 2; p++)
	buf[n++] = *p;
    for (i = n; i < width; i++)
	buf[i] = '-';
    buf[width] = 0;
    pane_write(y, x, width, buf, cat);
}

void plat_pane_log_sep(const char *str, int cat)
{
    pane_sep_at(22, 0, 80, str, cat);
}

void plat_pane_sep(int row, const char *str, int cat)
{
    if (row < 0 || row >= PLAT_ROWS)
	return;
    pane_sep_at(row, 80, 16, str, cat);
}

void plat_pane_show(int on)
{
    on = on ? 1 : 0;
    if (pane_shown != on) {
	pane_shown = on;
	pane_phys_valid = 0;    /* repaint / blank the pane */
	phys_valid = 0; /* logical rows move physically
			   with the pane shift (map up one,
			   message row to the bottom), so the
			   shadow diff cannot be trusted */
    }
    bg_sync();
}

/* ---------------- background image (MAG / Pi) ----------------
 *
 * A 16-colour background image decoded onto the graphics
 * plane, which the hardware composites behind the text
 * plane (text palette 0 is transparent).  Whenever the
 * auto-load option is on and a file loaded successfully
 * the image is shown in every geometry -- normal, wide,
 * pane and the full-screen text (name prompt, tombstone,
 * ranking) alike; the bundled image's frames are placed
 * for the pane boundaries and simply show as decoration
 * in the other geometries.  Monochrome hides it.
 *
 * The graphics plane is driven through the video
 * registers directly, in supervisor mode: CRTC R20 bits
 * 8-10 and video-controller R0 select the 1024x1024
 * 16-colour real screen (the screen resolution bits are
 * left alone), video-controller R2 bit 4 turns the
 * 1024-dot graphics display on or off (the text and
 * sprite bits are kept), and the 16 palette entries are
 * written to $E82000.  GVRAM is then one linear
 * 1024x1024 surface at $C00000, one pixel in the low
 * nibble of each word, rows 2048 bytes apart.  The
 * registers are written only when the image is shown or
 * hidden, never on every redraw; the values found at the
 * first load are put back by plat_shutdown().
 *
 * Both decoders write straight into GVRAM and read back
 * from it for their copy references (a 16-colour index
 * survives the 4-bit GVRAM word intact), so no image
 * buffer is needed.  The area of the visible 768x512
 * screen outside a smaller image shows palette entry 0 of
 * the image.  The format is judged by the file contents:
 * "MAKI02  " is read as MAG, "Pi" as Pi, so bgfile may
 * point at either under any name.  A missing or malformed
 * file is not an error; it simply leaves no background.
 *
 * MAG (MAKIchan Graphics, MAKI02) is implemented from the
 * format specification by Woody RINN (MAKIchanNET,
 * MAGBIBLE.DOC, 1991) and its errata: the signature, a
 * 4-byte machine name, user name and memo ended by 0x1A,
 * the header at the first 0x00 after it (little-endian
 * words and longs, offsets counted from the header), a
 * 16-colour GRB palette, then the flag-A bit stream (most
 * significant bit first), the flag-B bytes and the pixel
 * words.  A pixel is one word, four dots, the left dot in
 * the high nibble; each flag nibble either takes the next
 * pixel word (0) or copies the pixel at one of fifteen
 * fixed relative positions.  A set flag-A bit XORs the
 * next flag-B byte into the flag line, which otherwise
 * repeats the line above.  The x range is stored in
 * 8-dot units (start rounded down, end rounded up); the
 * image is placed at its header position, which must lie
 * inside the 1024x1024 real screen.  Palette components
 * have their unused low bits filled with ones, so the
 * top five bits are taken whatever the saving machine.
 * 256-colour images are refused; the 200-line aspect flag
 * is ignored (one stored line, one screen line).  The
 * header stream sizes are not trusted: flag A runs to
 * flag B, flag B to the pixel words, the pixel words to
 * end of file.  Every copy is checked to stay inside the
 * image.
 *
 * Pi is implemented from the format description by
 * Yanagisawa (PITECH.TXT, 2nd edition, 1991): "Pi", a
 * comment ended by 0x1A, dummy bytes ended by 0x00, a mode
 * byte (bit 7: default palette, no palette data), the
 * aspect ratio, the plane count (only 4, 16 colours, is
 * accepted), a 4-byte machine name, a machine-specific
 * block with a 2-byte size, then big-endian width and
 * height (any size up to 1024x1024, drawn at the top-left)
 * and a 16-colour RGB palette.  The compressed data is a
 * bit stream, most significant bit first, over the image
 * as one continuous run of dots, two dots at a time.  Two
 * colours are read first; they fill two virtual lines
 * above the image, and decoding starts at the top-left.
 * Then a position code (00 two or four dots to the left,
 * the latter when the two previous dots differ; 01 one
 * line up; 10 two lines up; 110 one line up, one dot to
 * the right; 111 one line up, one dot to the left) is
 * followed by a length (0 = 1, 10x = 2-3, 110xx = 4-7,
 * ...) of two-dot units copied from there -- unless the
 * position repeats the previous one, which instead starts
 * a run of literal dot pairs, each pair followed by a
 * continue bit; after such a run any position may follow.
 * A literal colour is coded as its rank (1x = 0-1, 00x =
 * 2-3, 010xx = 4-7, 011xxx = 8-15) in a most-recently-used
 * list kept for each colour of the dot to its left.  The
 * description leaves some points open; they were settled
 * against real Pi files: the two first colours only fill
 * the virtual lines, the previous position is forgotten
 * after a literal run, and position 0 copies from two dots
 * left when the two previous dots are equal. */
#define BG_GV_W 1024		/* 16-colour real screen */
#define BG_GV_H 1024
#define BG_VIS_W 768		/* visible part */
#define BG_VIS_H 512
#define BG_GVRAM ((volatile unsigned short *)0xC00000)
#define BG_CRTC_R20H ((volatile unsigned char *)0xE80028)
#define BG_VC_R0L ((volatile unsigned char *)0xE82401)
#define BG_VC_R2 ((volatile unsigned short *)0xE82600)
#define BG_GPAL ((volatile unsigned short *)0xE82000)
static int bg_enabled;
static int bg_loaded;
static int bg_load_tried;
static int bg_visible;
static int bg_graphics_started;
static unsigned char bg_saved_r20h;
static unsigned char bg_saved_vc0;
static unsigned short bg_saved_vc2;
static unsigned short bg_saved_gpal[16];
static int bg_palette[16];
static char bg_filename[80];

/* Buffered sequential readers: MAG reads its three streams
 * through three of them at once, Pi uses the first. */
struct bg_stream {
    int fd;
    int pos;
    int len;
    unsigned char buf[2048];
};
static struct bg_stream bg_streams[3];

static void bg_stream_open(struct bg_stream *s)
{
    s->fd = -1;
    s->pos = s->len = 0;
}

static void bg_stream_close(struct bg_stream *s)
{
    if (s->fd >= 0)
	_dos_close(s->fd);
    s->fd = -1;
}

static int bg_stream_get(struct bg_stream *s)
{
    if (s->pos >= s->len) {
	s->len = _dos_read(s->fd, (char *)s->buf, sizeof(s->buf));
	s->pos = 0;
	if (s->len <= 0) {
	    s->len = 0;
	    return -1;
	}
    }
    return s->buf[s->pos++];
}

/* Show or hide the image: the palette and the graphics
 * display bit, with the 1024x1024 16-colour mode asserted
 * again when showing.  Called only on a change. */
static void bg_apply(int show)
{
    int i, old;
    if (!bg_graphics_started)
	return;
    old = _iocs_b_super(0);
    if (show) {
	*BG_CRTC_R20H = 4;
	*BG_VC_R0L = 4;
	for (i = 0; i < 16; i++)
	    BG_GPAL[i] = (unsigned short)bg_palette[i];
	*BG_VC_R2 = (unsigned short)((*BG_VC_R2 & ~0x001f) | 0x0010);
    } else
	*BG_VC_R2 = (unsigned short)(*BG_VC_R2 & ~0x001f);
    if (old > 0)
	_iocs_b_super(old);
    bg_visible = show;
}

static int bg_load(const char *filename);

static void bg_sync(void)
{
    int want;
    if (!initialised)
	return;
    /* Load as soon as the background is enabled (startup
     * configuration, or leaving the options screen), in
     * whatever geometry is in force.  A failed load is
     * retried on the next configuration, so placing the
     * file and re-entering the options screen is enough to
     * pick it up.  The registers are touched only when the
     * wanted visibility changes: this runs on every status
     * line update. */
    if (bg_enabled && !bg_loaded && !bg_load_tried &&
	!monochrome) {
	bg_load_tried = 1;
	bg_loaded = bg_load(bg_filename);
    }
    if (!bg_graphics_started)
	return;
    want = bg_enabled && bg_loaded && !monochrome;
    if (want != bg_visible)
	bg_apply(want);
}

/* Restore the graphics registers saved when the background
 * first started, and forget the image: the next enable
 * decodes it again.  Called from plat_shutdown(). */
static void bg_shutdown(void)
{
    int i, old;
    if (!bg_graphics_started)
	return;
    old = _iocs_b_super(0);
    *BG_VC_R2 = bg_saved_vc2;
    *BG_CRTC_R20H = bg_saved_r20h;
    *BG_VC_R0L = bg_saved_vc0;
    for (i = 0; i < 16; i++)
	BG_GPAL[i] = bg_saved_gpal[i];
    if (old > 0)
	_iocs_b_super(old);
    bg_graphics_started = 0;
    bg_visible = 0;
    bg_loaded = 0;
    bg_load_tried = 0;
}

/* Take over the graphics plane once, saving what
 * plat_shutdown() restores, and keep the graphics display
 * off while an image decodes.  The caller holds supervisor
 * mode. */
static void bg_graphics_start(void)
{
    int i;
    if (!bg_graphics_started) {
	bg_saved_r20h = *BG_CRTC_R20H;
	bg_saved_vc0 = *BG_VC_R0L;
	bg_saved_vc2 = *BG_VC_R2;
	for (i = 0; i < 16; i++)
	    bg_saved_gpal[i] = BG_GPAL[i];
	bg_graphics_started = 1;
    }
    *BG_VC_R2 = (unsigned short)(*BG_VC_R2 & ~0x001f);
    *BG_CRTC_R20H = 4;
    *BG_VC_R0L = 4;
    bg_visible = 0;
}

/* Clear the visible 768x512 area to entry 0 unless the
 * image at (x0,y0)-(x1,y1) covers it.  Supervisor mode. */
static void bg_clear_visible(int x0, int y0, int x1, int y1)
{
    int y, i;
    if (x0 <= 0 && y0 <= 0 && x1 >= BG_VIS_W - 1 && y1 >= BG_VIS_H - 1)
	return;
    for (y = 0; y < BG_VIS_H; y++) {
	volatile unsigned long *p =
	    (volatile unsigned long *)(BG_GVRAM + y * BG_GV_W);
	for (i = 0; i < BG_VIS_W / 2; i++)
	    *p++ = 0;
    }
}

static unsigned int bg_u16le(const unsigned char *p)
{
    return p[0] | ((unsigned int)p[1] << 8);
}

static unsigned long bg_u32le(const unsigned char *p)
{
    return (unsigned long)p[0] | ((unsigned long)p[1] << 8) |
	((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}

/* ---- MAG ---- */

static int bg_load_mag(const char *filename)
{
    /* Copy sources in pixels (four dots) and lines. */
    static const signed char copy_dx[16] = {
	0, -1, -2, -4, 0, -1, 0, -1, -2, 0, -1, -2, 0, -1, -2, 0
    };
    static const signed char copy_dy[16] = {
	0, 0, 0, 0, -1, -1, -2, -2, -2, -4, -4, -4, -8, -8, -8, -16
    };
    static unsigned char flags[BG_GV_W / 8];	/* one flag line */
    long copy_off[16];
    unsigned char head[80];	/* 32-byte header + 48-byte palette */
    const unsigned char *h = head;
    struct bg_stream *sa = &bg_streams[0];
    struct bg_stream *sb = &bg_streams[1];
    struct bg_stream *sp = &bg_streams[2];
    int fd, ok = 0, i, n, phase, old;
    int x0, y0, x1, y1, left, nflag, height;
    long header, pos;
    unsigned long flag_a_off, flag_b_off, pixel_off;
    unsigned long flag_a_left, flag_b_left;

    for (i = 0; i < 3; i++)
	bg_stream_open(&bg_streams[i]);
    fd = _dos_open(filename, 0);
    if (fd < 0)
	return 0;
    /* The header starts at the first 0x00 after the 0x1A
     * that ends the comment.  The scan is chunked and
     * capped so a malformed file cannot scan forever. */
    header = -1;
    phase = 0;
    pos = 0;
    while (header < 0 && pos < 65536L) {
	unsigned char chunk[512];
	n = _dos_read(fd, (char *)chunk, sizeof(chunk));
	if (n <= 0)
	    break;
	if (pos == 0 && (n < 12 || memcmp(chunk, "MAKI02  ", 8) != 0))
	    break;
	for (i = 0; i < n; i++) {
	    if (phase == 0) {
		if (pos + i >= 8 && chunk[i] == 0x1a)
		    phase = 1;
	    } else if (chunk[i] == 0) {
		header = pos + i;
		break;
	    }
	}
	pos += n;
    }
    if (header < 0 || _dos_seek(fd, (int)header, 0) < 0 ||
	_dos_read(fd, (char *)head, sizeof(head)) != (int)sizeof(head)) {
	_dos_close(fd);
	return 0;
    }
    _dos_close(fd);
    if (h[3] & 0x80)
	return 0;		/* 256 colours */
    x0 = (int)bg_u16le(h + 4);
    y0 = (int)bg_u16le(h + 6);
    x1 = (int)bg_u16le(h + 8);
    y1 = (int)bg_u16le(h + 10);
    if (x1 < x0 || y1 < y0 || x1 >= BG_GV_W || y1 >= BG_GV_H)
	return 0;
    left = x0 & ~7;
    nflag = (x1 >> 3) - (x0 >> 3) + 1;	/* flag bytes per line */
    height = y1 - y0 + 1;
    flag_a_off = bg_u32le(h + 12);
    flag_b_off = bg_u32le(h + 16);
    pixel_off = bg_u32le(h + 24);
    if (flag_a_off < 80 || flag_b_off < flag_a_off ||
	pixel_off < flag_b_off || pixel_off > 8UL * 1024 * 1024)
	return 0;
    flag_a_left = flag_b_off - flag_a_off;
    flag_b_left = pixel_off - flag_b_off;
    for (i = 0; i < 16; i++) {
	const unsigned char *p = h + 32 + i * 3;
	bg_palette[i] = PLAT_RGB(p[1] >> 3, p[0] >> 3, p[2] >> 3);
	copy_off[i] = (long)copy_dx[i] * 4 + (long)copy_dy[i] * BG_GV_W;
    }
    {
	unsigned long offs[3];
	offs[0] = flag_a_off;
	offs[1] = flag_b_off;
	offs[2] = pixel_off;
	for (i = 0; i < 3; i++) {
	    bg_streams[i].fd = _dos_open(filename, 0);
	    if (bg_streams[i].fd < 0 ||
		_dos_seek(bg_streams[i].fd,
			  (int)(header + (long)offs[i]), 0) < 0)
		goto done;
	}
    }
    memset(flags, 0, sizeof(flags));
    /* GVRAM is reached in supervisor mode; the file reads
     * in between go through DOS either way. */
    old = _iocs_b_super(0);
    bg_graphics_start();
    bg_clear_visible(left, y0, (x1 & ~7) + 7, y1);
    {
	volatile unsigned short *row = BG_GVRAM + (long)y0 * BG_GV_W + left;
	int y, fa = 0, fbits = 0;
	for (y = 0; y < height; y++, row += BG_GV_W) {
	    volatile unsigned short *dst = row;
	    int px = 0;		/* pixel (four-dot) column */
	    for (i = 0; i < nflag; i++) {
		int f, half;
		if (fbits == 0) {
		    if (flag_a_left == 0 || (fa = bg_stream_get(sa)) < 0)
			goto fail;
		    flag_a_left--;
		    fbits = 8;
		}
		fbits--;
		if (fa & (1 << fbits)) {
		    int b;
		    if (flag_b_left == 0 || (b = bg_stream_get(sb)) < 0)
			goto fail;
		    flag_b_left--;
		    flags[i] ^= (unsigned char)b;
		}
		f = flags[i];
		for (half = 0; half < 2; half++, px++, dst += 4) {
		    int a = half ? f & 15 : f >> 4;
		    if (a == 0) {
			int hi = bg_stream_get(sp);
			int lo = bg_stream_get(sp);
			if (lo < 0 || hi < 0)
			    goto fail;
			dst[0] = (unsigned short)(hi >> 4);
			dst[1] = (unsigned short)(hi & 15);
			dst[2] = (unsigned short)(lo >> 4);
			dst[3] = (unsigned short)(lo & 15);
		    } else {
			volatile unsigned short *src;
			if (px + copy_dx[a] < 0 || y + copy_dy[a] < 0)
			    goto fail;
			src = dst + copy_off[a];
			dst[0] = src[0];
			dst[1] = src[1];
			dst[2] = src[2];
			dst[3] = src[3];
		    }
		}
	    }
	}
    }
    ok = 1;
fail:
    if (old > 0)
	_iocs_b_super(old);
done:
    for (i = 0; i < 3; i++)
	bg_stream_close(&bg_streams[i]);
    return ok;
}

/* ---- Pi ---- */

static struct {
    struct bg_stream *s;
    unsigned long bits;
    int nbits;
    int over;		/* zero bytes supplied past end of file */
} pi_rd;

/* n bits (1..24), most significant first.  Past the end
 * of the file zeros are supplied for a few bytes (the data
 * should end with 32 zero bits anyway); -1 after that. */
static long pi_bits(int n)
{
    while (pi_rd.nbits < n) {
	int b = bg_stream_get(pi_rd.s);
	if (b < 0) {
	    if (++pi_rd.over > 8)
		return -1;
	    b = 0;
	}
	pi_rd.bits = (pi_rd.bits << 8) | (unsigned long)b;
	pi_rd.nbits += 8;
    }
    pi_rd.nbits -= n;
    return (long)((pi_rd.bits >> pi_rd.nbits) & ((1UL << n) - 1));
}

/* One bit; the common case stays inline. */
static __inline__ int pi_bit(void)
{
    if (pi_rd.nbits == 0)
	return (int)pi_bits(1);
    pi_rd.nbits--;
    return (int)((pi_rd.bits >> pi_rd.nbits) & 1);
}

/* Most-recently-used colour lists, one for each colour of
 * the dot to the left; entry 0 is the most recent. */
static unsigned char pi_mru[16][16];

static int pi_color(int left)
{
    long b;
    int idx, c, j;
    unsigned char *t = pi_mru[left & 15];
    if ((c = pi_bit()) < 0)
	return -1;
    if (c) {			/* 1x: 0-1 */
	if ((c = pi_bit()) < 0)
	    return -1;
	idx = c;
    } else {
	if ((c = pi_bit()) < 0)
	    return -1;
	if (!c) {		/* 00x: 2-3 */
	    if ((c = pi_bit()) < 0)
		return -1;
	    idx = 2 + c;
	} else {
	    if ((c = pi_bit()) < 0)
		return -1;
	    if (!c) {		/* 010xx: 4-7 */
		if ((b = pi_bits(2)) < 0)
		    return -1;
		idx = 4 + (int)b;
	    } else {		/* 011xxx: 8-15 */
		if ((b = pi_bits(3)) < 0)
		    return -1;
		idx = 8 + (int)b;
	    }
	}
    }
    c = t[idx];
    for (j = idx; j > 0; j--)
	t[j] = t[j - 1];
    t[0] = (unsigned char)c;
    return c;
}

/* Position code 0-4, -1 at end of data. */
static int pi_position(void)
{
    long b = pi_bits(2);
    if (b < 0)
	return -1;
    if (b < 3)
	return (int)b;		/* 00, 01, 10 */
    b = pi_bits(1);
    return b < 0 ? -1 : 3 + (int)b;	/* 110, 111 */
}

/* Length in two-dot units, -1 on bad data. */
static long pi_length(void)
{
    int k = 0;
    long b;
    for (;;) {
	int bit = pi_bit();
	if (bit < 0)
	    return -1;
	if (!bit)
	    break;
	if (++k > 20)
	    return -1;
    }
    if (k == 0)
	return 1;
    if ((b = pi_bits(k)) < 0)
	return -1;
    return (1L << k) + b;
}

static int bg_load_pi(const char *filename)
{
    /* 16-colour default palette (mode bit 7), R/G/B. */
    static const unsigned char def_r[16] = {
	0, 0, 0x70, 0x70, 0, 0, 0x70, 0x70,
	0, 0, 0xf0, 0xf0, 0, 0, 0xf0, 0xf0
    };
    static const unsigned char def_g[16] = {
	0, 0, 0, 0, 0x70, 0x70, 0x70, 0x70,
	0, 0, 0, 0, 0xf0, 0xf0, 0xf0, 0xf0
    };
    static const unsigned char def_b[16] = {
	0, 0x70, 0, 0x70, 0, 0x70, 0, 0x70,
	0, 0xf0, 0, 0xf0, 0, 0xf0, 0, 0xf0
    };
    struct bg_stream *s = &bg_streams[0];
    int c, i, j, mode, w, hgt, ok = 0, old;
    long count, skip;

    bg_stream_open(s);
    s->fd = _dos_open(filename, 0);
    if (s->fd < 0)
	return 0;
    if (bg_stream_get(s) != 'P' || bg_stream_get(s) != 'i')
	goto done;
    count = 0;
    do {			/* comment */
	c = bg_stream_get(s);
	if (c < 0 || ++count > 65536L)
	    goto done;
    } while (c != 0x1a);
    do {			/* dummy bytes */
	c = bg_stream_get(s);
	if (c < 0 || ++count > 65536L)
	    goto done;
    } while (c != 0);
    mode = bg_stream_get(s);
    if (mode < 0 || bg_stream_get(s) < 0 || bg_stream_get(s) < 0)
	goto done;		/* mode, aspect n/m */
    if (bg_stream_get(s) != 4)
	goto done;		/* planes: 16 colours only */
    for (i = 0; i < 4; i++)	/* machine name */
	if (bg_stream_get(s) < 0)
	    goto done;
    c = bg_stream_get(s);
    i = bg_stream_get(s);
    if (c < 0 || i < 0)
	goto done;
    for (skip = ((long)c << 8) | i; skip > 0; skip--)
	if (bg_stream_get(s) < 0)
	    goto done;		/* machine-specific block */
    c = bg_stream_get(s);
    i = bg_stream_get(s);
    j = bg_stream_get(s);
    w = bg_stream_get(s);
    if (c < 0 || i < 0 || j < 0 || w < 0)
	goto done;
    hgt = (j << 8) | w;
    w = (c << 8) | i;
    if (w < 4 || w > BG_GV_W || hgt < 1 || hgt > BG_GV_H)
	goto done;
    for (i = 0; i < 16; i++) {
	int r, g, b;
	if (mode & 0x80) {
	    r = def_r[i];
	    g = def_g[i];
	    b = def_b[i];
	} else {
	    r = bg_stream_get(s);
	    g = bg_stream_get(s);
	    b = bg_stream_get(s);
	    if (r < 0 || g < 0 || b < 0)
		goto done;
	}
	bg_palette[i] = PLAT_RGB(r >> 3, g >> 3, b >> 3);
    }
    for (i = 0; i < 16; i++)
	for (j = 0; j < 16; j++)
	    pi_mru[i][j] = (unsigned char)((i - j) & 15);
    pi_rd.s = s;
    pi_rd.bits = 0;
    pi_rd.nbits = 0;
    pi_rd.over = 0;

    old = _iocs_b_super(0);
    bg_graphics_start();
    bg_clear_visible(0, 0, w - 1, hgt - 1);
    {
	volatile unsigned short *d = BG_GVRAM;
	int x = 0, y = 0;	/* next dot */
	int c0, c1, last, last2, prev = -1;
	long left = (long)w * hgt;
	if ((c0 = pi_color(0)) < 0 || (c1 = pi_color(c0)) < 0)
	    goto fail;
	last2 = c0;		/* the virtual lines end ...c0 c1 */
	last = c1;
#define PI_PUT(col) do {						\
	    *d++ = (unsigned short)(col);				\
	    last2 = last;						\
	    last = (col);						\
	    if (++x == w) {						\
		x = 0;							\
		y++;							\
		d = BG_GVRAM + (long)y * BG_GV_W;			\
	    }								\
	    left--;							\
	} while (0)
	while (left > 0) {
	    int q = pi_position();
	    if (q < 0)
		goto fail;
	    if (q == prev) {
		/* literal dot pairs */
		for (;;) {
		    long more;
		    if ((c = pi_color(last)) < 0)
			goto fail;
		    PI_PUT(c);
		    if (left == 0)
			break;
		    if ((c = pi_color(last)) < 0)
			goto fail;
		    PI_PUT(c);
		    if (left == 0)
			break;
		    if ((more = pi_bit()) < 0)
			goto fail;
		    if (!more)
			break;
		}
		prev = -1;
	    } else {
		long len = pi_length();
		int sx, sy;
		volatile unsigned short *sp;
		if (len < 0)
		    goto fail;
		len *= 2;
		if (len > left)
		    len = left;
		/* Source dot; the image is one continuous run,
		 * so it may wrap to the line before or after
		 * (w >= 4, so one wrap at most).  Lines -1 and
		 * -2 are the virtual lines. */
		switch (q) {
		case 0:  sx = x - (last == last2 ? 2 : 4); sy = y; break;
		case 1:  sx = x;     sy = y - 1; break;
		case 2:  sx = x;     sy = y - 2; break;
		case 3:  sx = x + 1; sy = y - 1; break;
		default: sx = x - 1; sy = y - 1; break;
		}
		if (sx < 0) {
		    sx += w;
		    sy--;
		} else if (sx >= w) {
		    sx -= w;
		    sy++;
		}
		sp = BG_GVRAM + (long)(sy < 0 ? 0 : sy) * BG_GV_W + sx;
		prev = q;
		while (len-- > 0) {
		    if (sy < 0)		/* virtual: c0 c1 c0 c1 ...;
					   line -2 starts even, line
					   -1 at an offset of w */
			c = ((sx + (sy == -1 ? w : 0)) & 1) ? c1 : c0;
		    else
			c = *sp & 15;
		    PI_PUT(c);
		    sp++;
		    if (++sx == w) {
			sx = 0;
			sy++;
			sp = BG_GVRAM + (long)(sy < 0 ? 0 : sy) * BG_GV_W;
		    }
		}
	    }
	}
#undef PI_PUT
    }
    ok = 1;
fail:
    if (old > 0)
	_iocs_b_super(old);
done:
    bg_stream_close(s);
    return ok;
}

/* The format is judged by the contents, not the name. */
static int bg_load(const char *filename)
{
    unsigned char sig[8];
    int fd, n;
    fd = _dos_open(filename, 0);
    if (fd < 0)
	return 0;
    n = _dos_read(fd, (char *)sig, sizeof(sig));
    _dos_close(fd);
    if (n == 8 && memcmp(sig, "MAKI02  ", 8) == 0)
	return bg_load_mag(filename);
    if (n >= 2 && sig[0] == 'P' && sig[1] == 'i')
	return bg_load_pi(filename);
    return 0;
}

int plat_bg_configure(int enabled, const char *filename)
{
    if (!filename || !filename[0])
	filename = PLAT_BG_DEFAULT_FILE;
    enabled = enabled ? 1 : 0;
    /* Reconfiguring with the same option and file (the
     * options screen does this on every exit) keeps the
     * image already in GVRAM; replacing the file under
     * the same name takes effect on the next start, or
     * after toggling the option off and on.  A load that
     * failed (missing or malformed file) is retried, so
     * placing the file and re-entering the options screen
     * picks it up without a restart. */
    if (enabled == bg_enabled && bg_loaded &&
	strcmp(bg_filename, filename) == 0) {
	bg_sync();
	return 1;
    }
    if (enabled != bg_enabled ||
	strcmp(bg_filename, filename) != 0)
	bg_loaded = 0;
    bg_load_tried = 0;		/* (re)load, or retry a failed load */
    bg_enabled = enabled;
    plat_strlcpy(bg_filename, sizeof(bg_filename), filename);
    if (bg_visible)
	bg_apply(0);
    bg_sync();
    if (!enabled)
	return 0;
    return bg_loaded ? 1 : -1;
}

static void win_blank(WINDOW *win)
{
    int y, x;
    for (y = 0; y < PLAT_ROWS; y++)
	for (x = 0; x < PLAT_COLS; x++) {
	    win->cell[y][x].ch = ' ';
	    win->cell[y][x].cat = PLAT_CAT_MSG;
	    win->cell[y][x].attr = 0;
	}
    win->_cury = 0;
    win->_curx = 0;
    win->attr = 0;
    win->text_rows = 0;
}

WINDOW *newwin(int lines, int cols, int y, int x)
{
    (void)lines; (void)cols; (void)y; (void)x;
    /* the game creates exactly one scratch window (hw), full screen */
    if (!scratch_used) {
	scratch_used = 1;
	win_blank(&scratch_win);
	scratch_win.cat = PLAT_CAT_LIST;
	scratch_win.hybrid = 0;
	scratch_win.clearok = 1;
    }
    return &scratch_win;
}

int delwin(WINDOW *win)
{
    (void)win;
    return 0;
}

int wmove(WINDOW *win, int y, int x)
{
    if (y < 0) y = 0;
    if (y >= LINES) y = LINES - 1;
    if (x < 0) x = 0;
    if (x >= COLS) x = COLS - 1;
    win->_cury = y;
    win->_curx = x;
    return 0;
}

int move(int y, int x) { return wmove(stdscr, y, x); }
int getcury(WINDOW *win) { return win->_cury; }
int getcurx(WINDOW *win) { return win->_curx; }
void plat_wset_cat(WINDOW *win, int cat) { win->cat = cat; }

static int is_sjis_lead(int c)
{
    return (c >= 0x81 && c <= 0x9f) || (c >= 0xe0 && c <= 0xfc);
}

static void put_cell(WINDOW *win, int ch, int cat)
{
    int y = win->_cury, x = win->_curx;
    int wide = (ch > 0xff);
    if (wide && x >= COLS - 1) {
	/* no room for a wide char: pad and wrap */
	win->cell[y][x].ch = ' ';
	win->cell[y][x].cat = (unsigned char)cat;
	win->cell[y][x].attr = (unsigned char)win->attr;
	x = 0;
	if (y < LINES - 1) y++;
	win->_cury = y;
    }
    win->cell[y][x].ch = (unsigned short)ch;
    win->cell[y][x].cat = (unsigned char)cat;
    win->cell[y][x].attr = (unsigned char)win->attr;
    x++;
    if (wide) {
	win->cell[y][x].ch = 0;	/* continuation */
	win->cell[y][x].cat = (unsigned char)cat;
	win->cell[y][x].attr = (unsigned char)win->attr;
	x++;
    }
    if (x >= COLS) {
	x = 0;
	if (y < LINES - 1)
	    y++;
	else
	    x = COLS - 1;	/* clamp at bottom-right, no scroll */
    }
    win->_cury = y;
    win->_curx = x;
}

int plat_waddch_cat(WINDOW *win, int ch, int cat)
{
    if (ch == '\n') {
	win->_curx = 0;
	if (win->_cury < LINES - 1)
	    win->_cury++;
	return 0;
    }
    if (ch == '\r') { win->_curx = 0; return 0; }
    if (ch == '\t') {
	int nx = (win->_curx + 8) & ~7;
	win->_curx = nx >= COLS ? COLS - 1 : nx;
	return 0;
    }
    if (ch == '\b') {
	if (win->_curx > 0) win->_curx--;
	return 0;
    }
    if (ch < 0x20 || ch == 0x7f)
	ch = '?';
    put_cell(win, ch, cat);
    return 0;
}

static int auto_map_cat = 1;

void plat_set_auto_map_cat(int on) { auto_map_cat = on; }
int plat_auto_map_cat(void) { return auto_map_cat; }

void plat_set_text_rows(WINDOW *win, unsigned long mask)
{
    win->text_rows = mask;
}

void plat_cell_mapface(WINDOW *win, int y, int x)
{
    if (y < 0 || y >= LINES || x < 0 || x >= COLS)
	return;
    win->cell[y][x].attr |= PLAT_ATTR_MAPFACE;
}

long plat_ticks(void)
{
    struct iocs_time t = _iocs_ontime();
    return (long)t.day * 8640000L + (long)t.sec;
}

/* OS key-repeat settings (SWITCH.X) live in SRAM: the repeat
 * delay value at $ED003A and the repeat interval value at
 * $ED003B, each 0..15, the same values IOCS _KEYDLY/_KEYREP
 * take.  There is no IOCS call to read the settings back,
 * and SRAM is supervisor-only: reading it directly from
 * user mode causes a bus error.  The
 * bytes are therefore read through IOCS _B_BPEEK, whose
 * trap handler runs in supervisor mode.  Read on every use
 * so a changed setting is picked up without a restart; the
 * call happens only when a repeat is armed, so the cost is
 * negligible and no caching is needed. */
#define SRAM_KEYDLY_ADDR ((const void *)0x00ed003a)
#define SRAM_KEYREP_ADDR ((const void *)0x00ed003b)

int plat_repeat_delay_cs(void)
{
    int n = _iocs_b_bpeek(SRAM_KEYDLY_ADDR) & 0xff;
    if (n > 15)
	return 38;	/* fallback: 0.38s */
    return 20 + 10 * n;	/* 200+100*n ms */
}

int plat_repeat_interval_cs(void)
{
    int n = _iocs_b_bpeek(SRAM_KEYREP_ADDR) & 0xff;
    if (n > 15)
	return 2;	/* fallback: 0.02s */
    return (30 + 5 * n * n + 5) / 10;	/* 30+5*n*n ms, rounded */
}

/* Category from map glyph.  Only used for plain curses writes on
 * stdscr map rows; see plat.h. */
static int auto_cat_for(WINDOW *win, int ch)
{
    if (win->attr & PLAT_ATTR_REVERSE)
	return PLAT_CAT_DETECTED;	/* SEEMONST standout */
    if (ch >= 'A' && ch <= 'Z')
	return PLAT_CAT_MONSTER;
    switch (ch) {
    case '-': case '|': return PLAT_CAT_WALL;
    case '.': return PLAT_CAT_FLOOR;
    case '#': return PLAT_CAT_PASSAGE;
    case '+': return PLAT_CAT_DOOR;
    case '%': return PLAT_CAT_STAIRS;
    case '^': return PLAT_CAT_TRAP;
    case '@': return PLAT_CAT_PLAYER;
    case '*': return PLAT_CAT_GOLD;
    case ')': return PLAT_CAT_WEAPON;
    case ']': return PLAT_CAT_ARMOR;
    case '!': return PLAT_CAT_POTION;
    case '?': return PLAT_CAT_SCROLL;
    case '=': return PLAT_CAT_RING;
    case '/': return PLAT_CAT_STICK;
    case ':': return PLAT_CAT_FOOD;
    case ',': return PLAT_CAT_AMULET;
    case '$': return PLAT_CAT_MAGIC;
    default: return PLAT_CAT_MSG;
    }
}

int waddch(WINDOW *win, int ch)
{
    if (auto_map_cat && win->hybrid &&
	win->_cury >= PLAT_MAP_TOP && win->_cury <= PLAT_MAP_BOT &&
	ch >= 0x20 && ch < 0x7f)
	return plat_waddch_cat(win, ch, auto_cat_for(win, ch));
    return plat_waddch_cat(win, ch, win->cat);
}
int addch(int ch) { return waddch(stdscr, ch); }

int mvwaddch(WINDOW *win, int y, int x, int ch)
{
    wmove(win, y, x);
    return waddch(win, ch);
}

int mvaddch(int y, int x, int ch) { return mvwaddch(stdscr, y, x, ch); }

int plat_mvaddch_cat(int y, int x, int ch, int cat)
{
    wmove(stdscr, y, x);
    return plat_waddch_cat(stdscr, ch, cat);
}

int waddstr(WINDOW *win, const char *str)
{
    const unsigned char *s = (const unsigned char *)str;
    while (*s) {
	if (is_sjis_lead(*s) && s[1]) {
	    put_cell(win, (s[0] << 8) | s[1], win->cat);
	    s += 2;
	} else {
	    waddch(win, *s);
	    s++;
	}
    }
    return 0;
}

int addstr(const char *str) { return waddstr(stdscr, str); }

int mvwaddstr(WINDOW *win, int y, int x, const char *str)
{
    wmove(win, y, x);
    return waddstr(win, str);
}

int mvaddstr(int y, int x, const char *str)
{
    return mvwaddstr(stdscr, y, x, str);
}

int wstandout(WINDOW *win) { win->attr |= PLAT_ATTR_REVERSE; return 0; }
int wstandend(WINDOW *win) { win->attr &= ~PLAT_ATTR_REVERSE; return 0; }
int standout(void) { return wstandout(stdscr); }
int standend(void) { return wstandend(stdscr); }

int wclear(WINDOW *win)
{
    int keep_cat = win->cat, keep_hybrid = win->hybrid;
    win_blank(win);
    win->cat = keep_cat;
    win->hybrid = keep_hybrid;
    win->clearok = 1;
    return 0;
}

int clear(void) { return wclear(stdscr); }

int wclrtoeol(WINDOW *win)
{
    int x;
    for (x = win->_curx; x < COLS; x++) {
	win->cell[win->_cury][x].ch = ' ';
	win->cell[win->_cury][x].cat = (unsigned char)win->cat;
	win->cell[win->_cury][x].attr = 0;
    }
    return 0;
}

int clrtoeol(void) { return wclrtoeol(stdscr); }

int clearok(WINDOW *win, int flag)
{
    if (win == curscr)
	stdscr->clearok = flag;
    else
	win->clearok = flag;
    return 0;
}

int touchwin(WINDOW *win) { win->clearok = 1; return 0; }
int leaveok(WINDOW *win, int flag) { (void)win; (void)flag; return 0; }

int winch(WINDOW *win)
{
    return win->cell[win->_cury][win->_curx].ch;
}

int inch(void) { return winch(stdscr); }

int mvinch(int y, int x)
{
    /* curses semantics: mvinch is move(y, x) followed by inch(),
     * so the cursor ends up at (y, x).  leave_room() relies on
     * this: it switches on mvinch(y, x) and then addch()es the
     * replacement glyph at the same cell.  Without the move the
     * addch()es ran on sequentially from the previous cursor
     * position and overwrote wall cells after leaving a room. */
    if (y < 0 || y >= LINES || x < 0 || x >= COLS)
	return ' ';
    wmove(stdscr, y, x);
    return stdscr->cell[y][x].ch;
}

void plat_invalidate(void)
{
    phys_valid = 0;
    pane_phys_valid = 0;
}

void plat_invalidate_rows(int y0, int y1)
{
    int x, y;
    if (!phys_valid)
	return;
    if (y0 < 0) y0 = 0;
    if (y1 >= PLAT_ROWS) y1 = PLAT_ROWS - 1;
    for (y = y0; y <= y1; y++)
	for (x = 0; x < PLAT_COLS; x++) {
	    phys[y][x].ch = 0xffff;
	    phys[y][x].cat = 0xff;
	    phys[y][x].attr = 0xff;
	}
}

void plat_text_cursor(WINDOW *win, int y, int x)
{
    if (!initialised)
	return;
    if (y < 0) y = 0;
    if (y >= LINES) y = LINES - 1;
    y = phys_row(win, y);   /* pane: prompt line is row 30 */
    if (x < 0) x = 0;
    if (x >= COLS) x = COLS - 1;
    /* both cursors: the FEP sits on the DOS console path,
     * but its preedit position may be taken from either */
    _dos_c_locate(x + PLAT_ORIGIN_X, y + PLAT_ORIGIN_Y);
    _iocs_b_locate(x + PLAT_ORIGIN_X, y + PLAT_ORIGIN_Y);
}

int plat_last_diff(void) { return last_diff; }

/* ---------------- TVRAM rendering (map rows) ---------------- */

#define TVRAM_BASE ((volatile unsigned char *)0xE00000)
#define TVRAM_PLANE 0x20000
#define TVRAM_ROWBYTES 128

static unsigned char glyph[128][16];
static int glyph_ready;

static void glyph_init(void)
{
    int c;
    struct iocs_fntbuf fb;
    for (c = 0; c < 128; c++) {
	if (c >= 0x20 && c < 0x7f) {
	    _iocs_fntget(0, c, &fb);
	    memcpy(glyph[c], fb.buffer, 16);
	} else {
	    memset(glyph[c], 0, 16);
	}
    }
    memset(glyph[' '], 0, 16);
    /* ANK 0x5c is a yen sign on the X68000; the game wants a
     * backslash (tombstone art), so mirror the '/' glyph. */
    for (c = 0; c < 16; c++) {
	unsigned char b = glyph['/'][c], r = 0;
	int i;
	for (i = 0; i < 8; i++)
	    if (b & (1 << i))
		r |= 0x80 >> i;
	glyph['\\'][c] = r;
    }
    glyph_ready = 1;
}

/* Draw one ANK cell into the 4 text planes.  Reverse swaps fg/bg:
 * planes whose colour bit is set get the inverted glyph pattern. */
static void tv_cell(int x, int y, int ch, int color, int attr)
{
    const unsigned char *g;
    volatile unsigned char *base;
    int r, p;
    if (ch > 0xff || ch < 0)
	ch = '?';		/* map face is ANK by design */
    g = glyph[ch & 0x7f];
    if ((attr & PLAT_ATTR_REVERSE) && color == 0)
	color = 3;		/* black-on-black would be invisible */
    base = TVRAM_BASE + ((y + PLAT_ORIGIN_Y) * 16) * TVRAM_ROWBYTES +
	   x + PLAT_ORIGIN_X;
    for (p = 0; p < 4; p++) {
	volatile unsigned char *dst = base + p * TVRAM_PLANE;
	int bit = (color >> p) & 1;
	for (r = 0; r < 16; r++) {
	    unsigned char pat = g[r];
	    if (attr & PLAT_ATTR_BOLD)
		pat |= (unsigned char)(pat >> 1);
	    if (attr & PLAT_ATTR_REVERSE)
		dst[r * TVRAM_ROWBYTES] = bit ? (unsigned char)~pat : 0;
	    else
		dst[r * TVRAM_ROWBYTES] = bit ? pat : 0;
	}
    }
}

static void tv_clear_rows(int y0, int y1)
{
    int p, r;
    for (p = 0; p < 4; p++)
	for (r = (y0 + PLAT_ORIGIN_Y) * 16;
	     r < (y1 + 1 + PLAT_ORIGIN_Y) * 16; r++)
	    memset((void *)(TVRAM_BASE + p * TVRAM_PLANE +
			    r * TVRAM_ROWBYTES + PLAT_ORIGIN_X),
		   0, phys_cols);
}

/* ---------------- B_PUTMES rendering (text rows) ---------------- */

/* Recolour a run B_PUTMES has just drawn in colour 3
 * (glyph pattern, bold/reverse already applied, in
 * planes 0 and 1) to palette pal: copy the pattern
 * into the planes whose colour bit is set and clear
 * the others.  B_PUTMES itself only reaches palette
 * 0..3 and does not clear the upper planes, so this
 * is what lets the pane/log categories use all
 * sixteen colours -- and what keeps a run redrawn in
 * a low colour from keeping the upper-plane pattern
 * of the grey (say) glyph it replaced. */
static void tv_recolor_run(int y, int x0, int x1, int pal)
{
    int old = _iocs_b_super(0);
    int p, r, x;
    volatile unsigned char *base = TVRAM_BASE +
	((y + PLAT_ORIGIN_Y) * 16) * TVRAM_ROWBYTES +
	PLAT_ORIGIN_X;
    for (r = 0; r < 16; r++) {
	volatile unsigned char *rowp = base + r * TVRAM_ROWBYTES;
	for (x = x0; x < x1; x++) {
	    unsigned char pat = rowp[x];   /* plane 0 pattern */
	    for (p = 0; p < 4; p++)
		rowp[p * TVRAM_PLANE + x] =
		    (pal & (1 << p)) ? pat : 0;
	}
    }
    if (old > 0) _iocs_b_super(old);
}

/* Clear all four planes of a run (hidden-pane blanking:
 * B_PUTMES spaces would leave the upper planes, and
 * with them a grey glyph's residue, behind). */
static void tv_clear_run(int y, int x0, int x1)
{
    int old = _iocs_b_super(0);
    int p, r;
    for (p = 0; p < 4; p++)
	for (r = 0; r < 16; r++)
	    memset((void *)(TVRAM_BASE + p * TVRAM_PLANE +
			    ((y + PLAT_ORIGIN_Y) * 16 + r) *
			    TVRAM_ROWBYTES + PLAT_ORIGIN_X + x0),
		   0, x1 - x0);
    if (old > 0) _iocs_b_super(old);
}

/* Draw a run of cells [x0,x1) on row y via B_PUTMES.  All cells in
 * the run share cat/attr; wide chars occupy 2 columns.
 * fullcolor (pane/log runs): the category may use palette
 * 0..15, drawn as colour 3 and recoloured over all four
 * planes; otherwise the B_PUTMES 0..3 limit stands. */
static int cell_eq(const struct plat_cell *a,
		   const struct plat_cell *b);
static void text_run_cells(struct plat_cell *row, int y,
			   int x0, int x1, int fullcolor)
{
    char buf[PLAT_COLS * 2 + 1];
    int n = 0, x, attr, pal, rev;
    struct plat_cell *c0 = &row[x0];
    pal = monochrome ? 3 : plat_cat_color(c0->cat);
    rev = (c0->attr | plat_cat_attr(c0->cat)) & PLAT_ATTR_REVERSE;
    if (fullcolor && rev && pal == 0)
	pal = 3;	/* reversed black would be invisible,
			   as in tv_cell() */
    if (!fullcolor && pal > 3)
	pal = 3;		/* text face cannot reach palette 4..15 */
    attr = fullcolor ? 3 : pal;
    if ((c0->attr | plat_cat_attr(c0->cat)) & PLAT_ATTR_BOLD) attr |= 4;
    if (rev) attr |= 8;
    for (x = x0; x < x1; x++) {
	unsigned short ch = row[x].ch;
	if (ch == 0)
	    continue;		/* wide-char continuation */
	if (ch > 0xff) {
	    buf[n++] = (char)(ch >> 8);
	    buf[n++] = (char)(ch & 0xff);
	} else {
	    buf[n++] = (char)ch;
	}
    }
    buf[n] = 0;
    if (n > 0) {
	_iocs_b_putmes(attr, x0 + PLAT_ORIGIN_X, y + PLAT_ORIGIN_Y,
			       (x1 - x0) - 1, buf);
	if (fullcolor)
	    tv_recolor_run(y, x0, x1, pal);
    }
}

static void text_run(WINDOW *win, int y, int x0, int x1)
{
    /* A pane/log category can also appear in the logical
     * window: the status line's HP / hunger warning uses
     * PLAT_CAT_PANE_WARN in the normal and wide geometries
     * too, so such a run is recoloured over all four
     * planes like a pane run and may use palette 0..15.
     * A plain run that overwrites a cell last drawn in a
     * pane/log category is recoloured as well, so no
     * upper-plane pattern of the old glyph survives under
     * the new colour. */
    int full = PLAT_CAT_IS_PANE(win->cell[y][x0].cat);
    int x;

    if (!full && phys_valid)
	for (x = x0; x < x1; x++)
	    if (PLAT_CAT_IS_PANE(phys[y][x].cat)) {
		full = 1;
		break;
	    }
    text_run_cells(win->cell[y], phys_row(win, y), x0, x1, full);
}

/* Draw the pane overlay rows/columns outside the logical
 * window, diffed against pane_phys.  Hidden pane = blank
 * cells, so showing/hiding repaints through the diff. */
static int pane_refresh(int full, WINDOW *win)
{
    int y, x, diff = 0;
    if (!plat_pane_active())
	return 0;
    for (y = 0; y < PLAT_ROWS; y++) {
	/* Overlay area: separator + log rows on the left
	 * while shown (row 30 left is the logical prompt
	 * line).  While hidden, blank only the area outside
	 * the logical 80x24 window -- right columns, and
	 * rows 24..30 on the left (log / prompt residue).
	 * Rows 22..23 on the left belong to the logical
	 * window then (quit message, tombstone press-space
	 * line); blanking them here, after the logical
	 * redraw, would erase that text.  While the
	 * scratch window is on screen its row 22 is the
	 * list's last row, so the separator is not
	 * overlaid there either (the log rows below it
	 * still draw; the scratch key guide itself sits
	 * on the prompt line, row 30 -- see phys_row).
	 * Switching windows always forces a full redraw
	 * (phys_win changes), so the separator is
	 * repainted on return to the game window even
	 * though pane_phys records it as drawn here. */
	int x0 = (pane_shown ? (y >= 22 && y <= 29 &&
				!(win == &scratch_win && y == 22))
			     : (y >= 24)) ? 0 : 80;
	x = x0;
	while (x < PLAT_COLS) {
	    int run0, cat, attr;
	    while (x < PLAT_COLS && !full && pane_phys_valid &&
		   ((pane_shown &&
		     cell_eq(&pane_cell[y][x], &pane_phys[y][x])) ||
		    (!pane_shown && pane_phys[y][x].ch == ' ' &&
		     pane_phys[y][x].attr == 0)))
		x++;
	    if (x >= PLAT_COLS)
		break;
	    if (pane_shown && pane_cell[y][x].ch == 0 && x > x0)
		x--;
	    run0 = x;
	    cat = pane_shown ? pane_cell[y][x].cat : PLAT_CAT_MSG;
	    attr = pane_shown ? pane_cell[y][x].attr : 0;
	    while (x < PLAT_COLS &&
		   (full || !pane_phys_valid ||
		    (pane_shown &&
		     (!cell_eq(&pane_cell[y][x], &pane_phys[y][x]) ||
		      pane_cell[y][x].ch == 0)) ||
		    (!pane_shown && pane_phys[y][x].ch != ' ')) &&
		   (pane_shown ? (pane_cell[y][x].cat == cat &&
				  pane_cell[y][x].attr == attr)
			       : 1))
		x++;
	    if (pane_shown && x < PLAT_COLS &&
		pane_cell[y][x].ch == 0)
		x++;
	    if (pane_shown) {
		/* pane/log categories may use palette
		 * 0..15 (fullcolor recolour) */
		text_run_cells(pane_cell[y], y, run0, x, 1);
	    } else {
		/* blank run: clear all four planes, so
		 * no upper-plane residue of a full-colour
		 * pane glyph survives the hiding */
		tv_clear_run(y, run0, x);
	    }
	    diff += x - run0;
	}
    }
    if (pane_shown)
	memcpy(pane_phys, pane_cell, sizeof(pane_phys));
    else {
	int yy, xx;
	for (yy = 0; yy < PLAT_ROWS; yy++)
	    for (xx = 0; xx < PLAT_COLS; xx++)
		pane_blank_cell(&pane_phys[yy][xx], PLAT_CAT_MSG);
    }
    pane_phys_valid = 1;
    return diff;
}

/* ---------------- insertion caret overlay ----------------
 *
 * The text face is bitmap text VRAM: one byte per plane
 * per dot row, 8 dots per column, MSB leftmost.  A caret
 * on a column boundary is therefore just the rightmost
 * dot column of the cell left of the boundary plus the
 * leftmost dot column of the cell right of it.  XORing
 * those dots in planes 0 and 1 (the two planes B_PUTMES
 * addresses) inverts the low palette bits, so the bar
 * contrasts with both the background and any glyph stroke
 * it crosses, whatever colour the text uses; XORing again
 * restores the pixels exactly, with no redraw and no
 * dependence on what the glyphs underneath are (ANK or
 * Shift_JIS alike).  The cell buffers and the physical
 * shadow never see the caret, so the edited string does
 * not shift by a column. */
static WINDOW *caret_win;
static int caret_y, caret_x, caret_active;

static void caret_xor(void)
{
    int old = _iocs_b_super(0);
    int p, r;
    for (p = 0; p < 2; p++) {
	volatile unsigned char *plane =
	    TVRAM_BASE + p * TVRAM_PLANE;
	for (r = 1; r < 15; r++) {
	    volatile unsigned char *row = plane +
		((caret_y + PLAT_ORIGIN_Y) * 16 + r) *
		TVRAM_ROWBYTES + PLAT_ORIGIN_X;
	    if (caret_x > 0)
		row[caret_x - 1] ^= 0x01;
	    if (caret_x < COLS)
		row[caret_x] ^= 0x80;
	}
    }
    if (old > 0) _iocs_b_super(old);
}

void plat_caret_show(WINDOW *win, int y, int x)
{
    if (!initialised)
	return;
    plat_caret_hide();
    if (y < 0) y = 0;
    if (y >= LINES) y = LINES - 1;
    if (x < 0) x = 0;
    if (x > COLS) x = COLS;
    caret_win = win;
    caret_y = phys_row(win, y);
    caret_x = x;
    caret_active = 1;
    caret_xor();
}

void plat_caret_hide(void)
{
    if (!caret_active)
	return;
    caret_active = 0;
    caret_win = NULL;
    caret_xor();
}

static int cell_eq(const struct plat_cell *a, const struct plat_cell *b)
{
    return a->ch == b->ch && a->cat == b->cat && a->attr == b->attr;
}

static int row_is_map(WINDOW *win, int y)
{
    return win->hybrid && y >= PLAT_MAP_TOP && y <= PLAT_MAP_BOT &&
	!(win->text_rows & (1UL << y));
}

int wrefresh(WINDOW *win)
{
    int full, y, x, diff = 0;
    if (!initialised)
	plat_init();
    /* a redraw would overwrite the caret's overlaid dots
     * and desynchronise the XOR restore; take it down
     * first (the line editor re-shows it after refresh) */
    plat_caret_hide();
    full = win->clearok || !phys_valid || phys_win != win ||
	phys_mono != monochrome ||
	phys_hybrid != win->hybrid ||
	phys_text_rows != win->text_rows;
    if (full) {
	/* B_PUTMES only addresses palette bits 0..1, so clear
	 * all 4 planes of every text-face row first to guarantee
	 * no map-colour residue (B_PUTMES alone does not
	 * clear the upper planes).  This covers
	 * switching to a full-screen text window (hw) and the
	 * text rows of a hybrid window (tombstone name /
	 * killer rows, victory screen) alike; the full redraw
	 * below repaints every cell of those rows. */
	int old = _iocs_b_super(0);
	for (y = 0; y < LINES; y++)
	    if (!row_is_map(win, y))
		tv_clear_rows(phys_row(win, y), phys_row(win, y));
	if (old > 0) _iocs_b_super(old);
	pane_phys_valid = 0;
    }
    for (y = 0; y < LINES; y++) {
	if (pane_shifted(win) && y == LINES - 1)
	    continue;   /* status row: right pane carries it;
			   physical row 22 is the log separator */
	if (row_is_map(win, y)) {
	    int old = _iocs_b_super(0);
	    for (x = 0; x < COLS; x++) {
		struct plat_cell *c = &win->cell[y][x];
		if (full || !cell_eq(c, &phys[y][x])) {
		    tv_cell(x, phys_row(win, y),
			    c->ch ? c->ch : ' ',
			    monochrome ? 3 : plat_cat_color(c->cat),
			    c->attr | plat_cat_attr(c->cat));
		    diff++;
		}
	    }
	    if (old > 0) _iocs_b_super(old);
	} else {
	    x = 0;
	    while (x < COLS) {
		int x0, cat, attr;
		/* skip unchanged cells (never split a wide char:
		 * continuation cells compare equal with their lead) */
		while (x < COLS && !full &&
		       cell_eq(&win->cell[y][x], &phys[y][x]))
		    x++;
		if (x >= COLS)
		    break;
		/* A map-face cell inside a text row
		 * (tombstone right slope) is drawn by direct
		 * TVRAM write with the halfwidth ANK glyph;
		 * B_PUTMES would show 0x5c as a yen sign.  The
		 * text runs on either side stop before it
		 * because its attr differs, and the explicit
		 * check in the run loop below keeps that true
		 * even if a future caller combines flags. */
		if (win->cell[y][x].attr & PLAT_ATTR_MAPFACE) {
		    struct plat_cell *c = &win->cell[y][x];
		    int old = _iocs_b_super(0);
		    tv_cell(x, phys_row(win, y),
			    c->ch ? c->ch : ' ',
			    monochrome ? 3 : plat_cat_color(c->cat),
			    c->attr | plat_cat_attr(c->cat));
		    if (old > 0) _iocs_b_super(old);
		    diff++;
		    x++;
		    continue;
		}
		/* back up to a wide-char lead if we landed on its
		 * continuation cell */
		if (win->cell[y][x].ch == 0 && x > 0)
		    x--;
		x0 = x;
		cat = win->cell[y][x].cat;
		attr = win->cell[y][x].attr;
		while (x < COLS &&
		       !(win->cell[y][x].attr & PLAT_ATTR_MAPFACE) &&
		       win->cell[y][x].cat == cat &&
		       win->cell[y][x].attr == attr &&
		       (full || !cell_eq(&win->cell[y][x], &phys[y][x]) ||
			win->cell[y][x].ch == 0))
		    x++;
		/* do not end a run between lead and continuation */
		if (x < COLS && win->cell[y][x].ch == 0)
		    x++;
		text_run(win, y, x0, x);
		diff += x - x0;
	    }
	}
    }
    diff += pane_refresh(full, win);
    memcpy(phys, win->cell, sizeof(phys));
    phys_valid = 1;
    phys_win = win;
    phys_hybrid = win->hybrid;
    phys_text_rows = win->text_rows;
    phys_mono = monochrome;
    win->clearok = 0;
    last_diff = diff;
    return 0;
}

int refresh(void) { return wrefresh(stdscr); }

void plat_redraw_current(void)
{
    /* phys_valid is not required: color_load() invalidates
     * both shadows (logical and pane) before asking for
     * this redraw, and clearok makes wrefresh() repaint
     * every cell, pane overlay included, resolving each
     * cell's category against the new colours. */
    if (!initialised || !phys_win)
	return;
    phys_win->clearok = 1;	/* full redraw with the new colours */
    wrefresh(phys_win);
}

/* Clear the whole visible text area (96x32, all 4 planes) so
 * no residue of the other geometry survives a switch. */
static void tv_clear_visible(void)
{
    int old = _iocs_b_super(0);
    int p, r;
    for (p = 0; p < 4; p++)
	for (r = 0; r < 512; r++)
	    memset((void *)(TVRAM_BASE + p * TVRAM_PLANE +
			    r * TVRAM_ROWBYTES), 0, 96);
    if (old > 0) _iocs_b_super(old);
}

void plat_set_geometry(int mode)
{
    plat_caret_hide();	/* before COLS changes under it */
    plat_geom = mode;
    plat_origin_x = 0;
    plat_origin_y = 0;
    if (mode == PLAT_GEOM_WIDE) {
	LINES = 31;
	COLS = 96;
	phys_cols = 96;
	phys_rows = 31;
    } else if (mode == PLAT_GEOM_PANE) {
	LINES = 24;
	COLS = 80;
	phys_cols = 96;
	phys_rows = 31;
    } else {
	LINES = 24;
	COLS = 80;
	phys_cols = 80;
	phys_rows = 24;
    }
    pane_phys_valid = 0;
    if (!initialised)
	return;
    _iocs_b_consol(plat_origin_x, plat_origin_y,
		   plat_origin_x + phys_cols - 1,
		   plat_origin_y + phys_rows - 1);
    tv_clear_visible();
    phys_valid = 0;
    phys_win = 0;
    stdscr_win.text_rows = 0;	/* back to the game screen layout */
    scratch_win.text_rows = 0;
    stdscr_win.clearok = 1;
    scratch_win.clearok = 1;
    bg_sync();          /* background shows in every geometry */
}

/* ---------------- lifecycle ---------------- */

int plat_init(void)
{
    int r, i;
    if (initialised)
	return 0;
    r = _iocs_b_consol(-1, -1, -1, -1);
    if (r > 0) {
	saved_consol_x2 = (r >> 16) & 0xff;
	saved_consol_y2 = r & 0xff;
    }
    for (i = 0; i < 16; i++)
	saved_palette[i] = _iocs_tpalet(i, -1);
    /* _C_FNKMOD modes: 0 = function-key labels, 1 = shift
     * function-key labels, 2 = nothing shown, 3 = ordinary
     * row; -1 queries the current mode.  Only the low word
     * of the return value is meaningful, so mask and range
     * check it before trusting it as the mode to restore. */
    saved_fnkmod = _dos_c_fnkmod(-1) & 0xffff;
    if (saved_fnkmod > 3)
	saved_fnkmod = -1;
    _dos_c_fnkmod(2);		/* hide the function-key row */
    _iocs_b_consol(PLAT_ORIGIN_X, PLAT_ORIGIN_Y,
		       PLAT_ORIGIN_X + phys_cols - 1,
		       PLAT_ORIGIN_Y + phys_rows - 1);
    _iocs_b_curoff();
    _dos_c_curoff();
    if (!glyph_ready)
	glyph_init();
    win_blank(&stdscr_win);
    stdscr_win.cat = PLAT_CAT_MSG;
    stdscr_win.hybrid = 1;
    stdscr_win.clearok = 1;
    phys_valid = 0;
    phys_win = 0;
    plat_apply_palette();
    _iocs_b_clr_al();
    /* clear the whole visible text area (96x32) so console residue
     * outside the 80x24 game area does not show */
    {
	int old = _iocs_b_super(0);
	int p, r;
	for (p = 0; p < 4; p++)
	    for (r = 0; r < 512; r++)
		memset((void *)(TVRAM_BASE + p * TVRAM_PLANE +
				r * TVRAM_ROWBYTES), 0, 96);
	if (old > 0) _iocs_b_super(old);
    }
    initialised = 1;
    plat_key_scan_init();
    bg_sync();
    return 0;
}

void plat_shutdown(void)
{
    int i, old;
    if (!initialised)
	return;
    plat_caret_hide();
    bg_shutdown();      /* restore graphics mode/palette */
    old = _iocs_b_super(0);
    tv_clear_rows(0, phys_rows - 1);
    if (old > 0) _iocs_b_super(old);
    for (i = 0; i < 16; i++)
	_iocs_tpalet(i, saved_palette[i]);
    _iocs_b_consol(0, 0, saved_consol_x2, saved_consol_y2);
    _iocs_b_clr_al();
    _iocs_b_color(3);
    _iocs_b_curon();
    _dos_c_curon();
    /* Restore the function-key row last: setting the mode
     * redraws the labels and resets the scroll range, so
     * re-assert the saved console region afterwards and
     * clear nothing after this point. */
    if (saved_fnkmod >= 0)
	_dos_c_fnkmod(saved_fnkmod);
    _iocs_b_consol(0, 0, saved_consol_x2, saved_consol_y2);
    _iocs_b_locate(0, 0);
    initialised = 0;
    phys_valid = 0;
    phys_win = 0;
}

WINDOW *initscr(void)
{
    plat_init();
    _endwin = 0;
    return stdscr;
}

int endwin(void)
{
    plat_shutdown();
    _endwin = 1;
    return 0;
}

int noecho(void) { return 0; }	/* raw IOCS input never echoes */
int echo(void) { return 0; }

/* ---------------- small formatter (no printf) ---------------- */
/* Positional placeholders (%1$s, %2$d, %2$*1$d, ...)
 * let a message definition choose the order in which arguments
 * appear, so word order is not fixed by the call site.  The
 * formatter itself also accepts duplicate use of one argument
 * and (as an extension) mixing positional and sequential
 * placeholders, where sequential placeholders are numbered
 * independently from 1; message definitions are stricter (see
 * mesg.c: no mixing, no duplicates, no gaps).  At most
 * FMT_MAXARGS arguments are collected; a placeholder beyond
 * that, or a malformed one, is printed literally and consumes
 * no argument.  Supported conversions: d i u x X c s, length
 * l/h, flags - 0 + space (+ and space are parsed but, as
 * before, not rendered), numeric or star width/precision
 * (star may itself be positional: %2$*1$d, %1$.*2$s). */
/* FMT-EXTRACT-BEGIN (host unit test extracts this section) */
#define FMT_MAXARGS 16

struct fmt_arg {
    int type;			/* 0 unknown, 1 int, 2 long, 3 ulong, 4 ptr */
    long l;
    unsigned long ul;
    const char *s;
};

struct fmt_spec {
    int pos;			/* value position, 0 = sequential */
    int left, zero;
    int width;			/* numeric width (star: unused) */
    int width_pos;		/* -1 numeric, 0 sequential star, >0 positional */
    int prec;			/* numeric precision, -1 = none */
    int prec_pos;		/* -1 numeric/none, 0 sequential star, >0 positional */
    int islong;
    int conv;			/* conversion letter, 0 = malformed */
};

/* Parse one placeholder; *pp points just past '%'.  Returns 1
 * for a conversion, 0 for %% (literal), -1 for malformed. */
static int fmt_parse(const char **pp, struct fmt_spec *sp)
{
    const char *p = *pp;
    const char *q;
    int v, bad = 0;

    sp->pos = 0;
    sp->left = sp->zero = 0;
    sp->width = 0;
    sp->width_pos = -1;
    sp->prec = -1;
    sp->prec_pos = -1;
    sp->islong = 0;
    sp->conv = 0;
    if (*p == '%') {
	*pp = p + 1;
	return 0;
    }
    /* optional position: digits followed by '$' */
    q = p;
    v = 0;
    while (*q >= '0' && *q <= '9') {
	if (v < 1000)
	    v = v * 10 + (*q - '0');
	q++;
    }
    if (q > p && *q == '$') {
	sp->pos = v;
	if (v == 0)
	    bad = 1;
	p = q + 1;
    }
    while (*p == '-' || *p == '0' || *p == '+' || *p == ' ') {
	if (*p == '-') sp->left = 1;
	if (*p == '0') sp->zero = 1;
	p++;
    }
    if (*p == '*') {
	p++;
	q = p;
	v = 0;
	while (*q >= '0' && *q <= '9') {
	    if (v < 1000)
		v = v * 10 + (*q - '0');
	    q++;
	}
	if (q > p && *q == '$') {
	    sp->width_pos = v;
	    if (v == 0)
		bad = 1;
	    p = q + 1;
	} else {
	    sp->width_pos = 0;
	}
    } else {
	while (*p >= '0' && *p <= '9')
	    sp->width = sp->width * 10 + (*p++ - '0');
    }
    if (*p == '.') {
	p++;
	sp->prec = 0;
	if (*p == '*') {
	    p++;
	    q = p;
	    v = 0;
	    while (*q >= '0' && *q <= '9') {
		if (v < 1000)
		    v = v * 10 + (*q - '0');
		q++;
	    }
	    if (q > p && *q == '$') {
		sp->prec_pos = v;
		if (v == 0)
		    bad = 1;
		p = q + 1;
	    } else {
		sp->prec_pos = 0;
	    }
	} else {
	    while (*p >= '0' && *p <= '9')
		sp->prec = sp->prec * 10 + (*p++ - '0');
	}
    }
    if (*p == 'l' || *p == 'h') {
	sp->islong = (*p == 'l');
	p++;
    }
    if (*p == '\0') {
	*pp = p;
	return -1;
    }
    sp->conv = (unsigned char)*p++;
    *pp = p;
    if (!strchr("diuxXcs", sp->conv))
	return -1;
    if (bad || sp->pos > FMT_MAXARGS || sp->width_pos > FMT_MAXARGS
	|| sp->prec_pos > FMT_MAXARGS)
	return -1;
    return 1;
}

static int fmt_arg_type(const struct fmt_spec *sp)
{
    if (sp->conv == 's')
	return 4;
    if (sp->islong)
	return (sp->conv == 'd' || sp->conv == 'i') ? 2 : 3;
    return 1;
}

static void fmt_note_arg(struct fmt_arg *args, int *maxarg,
			 int idx, int type)
{
    if (idx < 1 || idx > FMT_MAXARGS)
	return;
    if (args[idx - 1].type == 0)
	args[idx - 1].type = type;
    if (idx > *maxarg)
	*maxarg = idx;
}

static int fmt_ulong(char *out, unsigned long v, int base, int upper)
{
    char tmp[16];
    int n = 0, i;
    if (v == 0)
	tmp[n++] = '0';
    while (v) {
	int d = (int)(v % (unsigned long)base);
	tmp[n++] = (char)(d < 10 ? '0' + d :
			   (upper ? 'A' : 'a') + d - 10);
	v /= (unsigned long)base;
    }
    for (i = 0; i < n; i++)
	out[i] = tmp[n - 1 - i];
    return n;
}

/* Length of the longest prefix of s[0..n) that does not end
 * between the two bytes of a Shift_JIS character. */
static int sjis_safe_len(const char *s, int n)
{
    int i = 0;
    while (i < n) {
	unsigned char c = (unsigned char)s[i];
	if ((c >= 0x81 && c <= 0x9f) || (c >= 0xe0 && c <= 0xfc)) {
	    if (i + 1 >= n)
		break;
	    i += 2;
	} else
	    i++;
    }
    return i;
}

int plat_vformat(char *buf, int size, const char *fmt, va_list ap)
{
    struct fmt_arg args[FMT_MAXARGS];
    const char *p;
    int n = 0, i, seq, maxarg = 0;

    for (i = 0; i < FMT_MAXARGS; i++) {
	args[i].type = 0;
	args[i].l = 0;
	args[i].ul = 0;
	args[i].s = NULL;
    }
    /* first pass: learn the type of each argument position */
    p = fmt;
    seq = 1;
    while (*p) {
	struct fmt_spec sp;
	int r;
	if (*p != '%') {
	    p++;
	    continue;
	}
	p++;
	r = fmt_parse(&p, &sp);
	if (r != 1)
	    continue;
	if (sp.width_pos >= 0)
	    fmt_note_arg(args, &maxarg,
			 sp.width_pos ? sp.width_pos : seq++, 1);
	if (sp.prec_pos >= 0)
	    fmt_note_arg(args, &maxarg,
			 sp.prec_pos ? sp.prec_pos : seq++, 1);
	fmt_note_arg(args, &maxarg, sp.pos ? sp.pos : seq++,
		     fmt_arg_type(&sp));
    }
    /* collect the arguments in position order */
    for (i = 0; i < maxarg; i++) {
	switch (args[i].type) {
	case 4:
	    args[i].s = va_arg(ap, const char *);
	    args[i].ul = (unsigned long)args[i].s;
	    args[i].l = (long)args[i].ul;
	    break;
	case 2:
	    args[i].l = va_arg(ap, long);
	    args[i].ul = (unsigned long)args[i].l;
	    break;
	case 3:
	    args[i].ul = va_arg(ap, unsigned long);
	    args[i].l = (long)args[i].ul;
	    break;
	case 1:
	    args[i].l = va_arg(ap, int);
	    args[i].ul = (unsigned long)args[i].l;
	    break;
	default:	/* gap: size unknown; best effort */
	    args[i].ul = va_arg(ap, unsigned long);
	    args[i].l = (long)args[i].ul;
	    break;
	}
    }
#define EMIT(c) do { if (n < size - 1) buf[n] = (char)(c); n++; } while (0)
    p = fmt;
    seq = 1;
    while (*p) {
	struct fmt_spec sp;
	const struct fmt_arg *a;
	char numbuf[20];
	const char *s;
	int slen, pad, width, prec, r, idx;

	if (*p != '%') {
	    EMIT(*p++);
	    continue;
	}
	p++;
	r = fmt_parse(&p, &sp);
	if (r == 0) {
	    EMIT('%');
	    continue;
	}
	if (r < 0) {
	    EMIT('%');
	    EMIT(sp.conv ? sp.conv : '?');
	    continue;
	}
	width = sp.width;
	if (sp.width_pos >= 0) {
	    idx = sp.width_pos ? sp.width_pos : seq++;
	    width = (idx >= 1 && idx <= FMT_MAXARGS)
		? (int)args[idx - 1].l : 0;
	    if (width < 0) {
		sp.left = 1;
		width = -width;
	    }
	}
	prec = sp.prec;
	if (sp.prec_pos >= 0) {
	    idx = sp.prec_pos ? sp.prec_pos : seq++;
	    prec = (idx >= 1 && idx <= FMT_MAXARGS)
		? (int)args[idx - 1].l : -1;
	}
	idx = sp.pos ? sp.pos : seq++;
	a = (idx >= 1 && idx <= FMT_MAXARGS) ? &args[idx - 1] : &args[0];
	s = numbuf;
	slen = 0;
	switch (sp.conv) {
	case 'd':
	case 'i': {
	    long v = a->l;
	    unsigned long uv;
	    if (v < 0) {
		numbuf[slen++] = '-';
		uv = (unsigned long)(-v);
	    } else {
		uv = (unsigned long)v;
	    }
	    slen += fmt_ulong(numbuf + slen, uv, 10, 0);
	    break;
	}
	case 'u':
	    slen = fmt_ulong(numbuf, a->ul, 10, 0);
	    break;
	case 'x':
	case 'X':
	    slen = fmt_ulong(numbuf, a->ul, 16, sp.conv == 'X');
	    break;
	case 'c':
	    numbuf[0] = (char)a->l;
	    slen = 1;
	    sp.zero = 0;
	    break;
	case 's': {
	    const char *str = a->s;
	    if (!str) str = "(null)";
	    s = str;
	    slen = 0;
	    while (str[slen] && (prec < 0 || slen < prec))
		slen++;
	    sp.zero = 0;
	    break;
	}
	}
	pad = width > slen ? width - slen : 0;
	if (!sp.left && !sp.zero)
	    for (i = 0; i < pad; i++) EMIT(' ');
	if (!sp.left && sp.zero) {
	    i = 0;
	    if (slen > 0 && s[0] == '-') { EMIT('-'); i = 1; }
	    for (; pad > 0; pad--) EMIT('0');
	    for (; i < slen; i++) EMIT(s[i]);
	} else {
	    for (i = 0; i < slen; i++) EMIT(s[i]);
	    if (sp.left)
		for (i = 0; i < pad; i++) EMIT(' ');
	}
    }
#undef EMIT
    if (size > 0) {
	int out = n < size ? n : size - 1;
	buf[sjis_safe_len(buf, out)] = 0;
    }
    return n;
}
/* FMT-EXTRACT-END */

void plat_strlcpy(char *dst, int size, const char *src)
{
    int n;
    if (size <= 0)
	return;
    n = (int)strlen(src);
    if (n > size - 1)
	n = size - 1;
    n = sjis_safe_len(src, n);
    memcpy(dst, src, n);
    dst[n] = '\0';
}

void plat_strlcat(char *dst, int size, const char *src)
{
    int len = 0;
    if (size <= 0)
	return;
    while (len < size - 1 && dst[len])
	len++;
    plat_strlcpy(dst + len, size - len, src);
}

int plat_format(char *buf, int size, const char *fmt, ...)
{
    va_list ap;
    int n;
    va_start(ap, fmt);
    n = plat_vformat(buf, size, fmt, ap);
    va_end(ap);
    return n;
}

int wprintw(WINDOW *win, const char *fmt, ...)
{
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    plat_vformat(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    return waddstr(win, buf);
}

int printw(const char *fmt, ...)
{
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    plat_vformat(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    return waddstr(stdscr, buf);
}

int mvwprintw(WINDOW *win, int y, int x, const char *fmt, ...)
{
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    plat_vformat(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    return mvwaddstr(win, y, x, buf);
}

int mvprintw(int y, int x, const char *fmt, ...)
{
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    plat_vformat(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    return mvwaddstr(stdscr, y, x, buf);
}

/* ---------------- input ---------------- */

/*
 * Polling input.  Key events are NOT
 * taken from the B_KEYINP queue as a typeahead stream:
 * plat_key_poll() scans all 16 BITSNS groups and reports
 * only down-edges seen at poll time.  A key tapped and
 * released while the game is busy (no poll in between) is
 * lost; a key still held
 * when polling resumes is reported once.  The queue is
 * drained on every poll and used only as a character-code
 * source for an edge seen in the same poll (Shift_JIS /
 * JIS symbol codes keep coming from the ROM table); stale
 * queued events with no matching edge are discarded.
 * Modifiers come from the BITSNS level of the Shift (0x70)
 * / Ctrl (0x71) scans plus B_SFTSNS, so Shift+cursor and
 * Shift+tenkey (which produce no usable queued event on
 * XM6) are synthesised from the edge
 * itself.  Simultaneous edges are captured into a small
 * pending list so a chord is not half-lost.
 */

static unsigned char bits_now[16], bits_prev[16];
static unsigned char flush_held[16];	/* held at last flush */
static int ack_mode;
static struct plat_key pending[8];
static int pending_head, pending_count;

static int bit_of(const unsigned char *bits, int scan)
{
    if (scan < 0 || scan >= 128)
	return 0;
    return (bits[scan >> 3] >> (scan & 7)) & 1;
}

static void bits_update(void)
{
    int g;
    for (g = 0; g < 16; g++)
	bits_now[g] = (unsigned char)_iocs_bitsns(g);
}

int plat_mods(void)
{
    int s = _iocs_b_sftsns();
    int grp = _iocs_bitsns(PLAT_SCAN_SHIFT >> 3);
    int m = 0;
    if (s & 1) m |= PLAT_MOD_SHIFT;
    if (s & 2) m |= PLAT_MOD_CTRL;
    if (grp & (1 << (PLAT_SCAN_SHIFT & 7))) m |= PLAT_MOD_SHIFT;
    if (grp & (1 << (PLAT_SCAN_CTRL & 7))) m |= PLAT_MOD_CTRL;
    return m;
}

/* Fallback scan->code map (JIS layout), used only when the
 * queue carries no code for an edge (Shift+direction etc.).
 * Index is the scan code; pairs are unshifted/shifted. */
static const char keymap[][2] = {
    {0,0}, {0x1b,0x1b}, {'1','!'}, {'2','"'}, {'3','#'}, {'4','$'},
    {'5','%'}, {'6','&'}, {'7','\''}, {'8','('}, {'9',')'}, {'0',0},
    {'-','='}, {'^','~'}, {'\\','|'}, {0x08,0x08},	/* 00-0f */
    {0x09,0x09}, {'q','Q'}, {'w','W'}, {'e','E'}, {'r','R'}, {'t','T'},
    {'y','Y'}, {'u','U'}, {'i','I'}, {'o','O'}, {'p','P'}, {'@','`'},
    {'[','{'}, {0x0d,0x0d}, {'a','A'}, {'s','S'},	/* 10-1f */
    {'d','D'}, {'f','F'}, {'g','G'}, {'h','H'}, {'j','J'}, {'k','K'},
    {'l','L'}, {';','+'}, {':','*'}, {']','}'}, {'z','Z'}, {'x','X'},
    {'c','C'}, {'v','V'}, {'b','B'}, {'n','N'},	/* 20-2f */
    {'m','M'}, {',','<'}, {'.','>'}, {'/','?'}, {'_',0}, {' ',' '},
    {0,0}, {0,0}, {0,0}, {0,0}, {0,0},			/* 36-3a */
    {0,0}, {0,0}, {0,0}, {0,0}, {0,0},			/* 3b-3f cursor/clr */
    {'/','/'}, {'*','*'}, {'-','-'}, {'7','7'}, {'8','8'}, {'9','9'},
    {'+','+'}, {'4','4'}, {'5','5'}, {'6','6'}, {'=','='}, {'1','1'},
    {'2','2'}, {'3','3'}, {0x0d,0x0d}, {'0','0'},	/* 40-4f tenkey */
    {',',','}, {'.','.'},				/* 50-51 */
};

static int fallback_code(int scan, int mods)
{
    int c;
    if (scan < 0 || scan >= (int)(sizeof(keymap) / sizeof(keymap[0])))
	return 0;
    c = keymap[scan][(mods & PLAT_MOD_SHIFT) ? 1 : 0];
    if ((mods & PLAT_MOD_CTRL) && c >= 'a' && c <= 'z')
	return c - 'a' + 1;
    if ((mods & PLAT_MOD_CTRL) && c >= 'A' && c <= 'Z')
	return c - 'A' + 1;
    return c;
}

int plat_key_poll(struct plat_key *key)
{
    /* Gameplay codes are ASCII: a queued code >= 0x80
     * (halfwidth kana under kana lock, a Shift_JIS byte)
     * must not reach the command layer, or movement keys
     * stop working while kana lock is on.  Such codes fall
     * back to the scan-code keymap below.  String editing
     * reads through DOS instead (plat_key_queue_wait),
     * where halfwidth kana and confirmed full-width text
     * are accepted. */
    static int qcode[128];
    static unsigned char qscan[32];
    static int qevcode[32];
    int scan, mods, k, nq = 0, i;

    if (pending_count > 0) {
	*key = pending[pending_head];
	pending_head = (pending_head + 1) & 7;
	pending_count--;
	return 1;
    }
    bits_update();
    /* drain the queue: codes only, no typeahead */
    memset(qcode, -1, sizeof(qcode));
    while (_iocs_b_keysns() != 0) {
	k = _iocs_b_keyinp();
	if (((k >> 8) & 0xff) < 0x80)
	    qcode[(k >> 8) & 0xff] = k & 0xff;
	if (nq < 32) {
	    qscan[nq] = (unsigned char)((k >> 8) & 0xff);
	    qevcode[nq] = k & 0xff;
	    nq++;
	}
    }
    mods = plat_mods();
    for (scan = 1; scan < 0x80; scan++) {
	if (!bit_of(bits_now, scan) || bit_of(bits_prev, scan))
	    continue;
	if (pending_count >= 8)
	    break;
	k = pending_count;
	pending[(pending_head + k) & 7].scan = scan;
	pending[(pending_head + k) & 7].code =
	    (qcode[scan] > 0 && qcode[scan] < 0x80)
		? qcode[scan] : fallback_code(scan, mods);
	pending[(pending_head + k) & 7].mods = mods;
	pending_count++;
    }
    memcpy(bits_prev, bits_now, sizeof(bits_now));
    if (pending_count == 0 && ack_mode) {
	/* No down-edge: a queued fresh press still counts.
	 * A queued release clears the held-at-flush mark for
	 * that key, so a re-press after a missed key-off
	 * (level bit stuck set, hence no edge) acknowledges,
	 * while repeat events of a key held since the flush
	 * do not. */
	for (i = 0; i < nq; i++) {
	    scan = qscan[i];
	    if (scan >= 0x80) {
		flush_held[(scan & 0x7f) >> 3] &=
		    ~(1 << (scan & 7));
		continue;
	    }
	    if (scan == PLAT_SCAN_SHIFT || scan == PLAT_SCAN_CTRL)
		continue;
	    if (bit_of(flush_held, scan))
		continue;
	    key->scan = scan;
	    key->code = (qevcode[i] > 0 && qevcode[i] < 0x80)
		? qevcode[i] : fallback_code(scan, mods);
	    key->mods = mods;
	    return 1;
	}
    }
    if (pending_count == 0)
	return 0;
    *key = pending[pending_head];
    pending_head = (pending_head + 1) & 7;
    pending_count--;
    return 1;
}

static int is_modifier_event(int scan)
{
    return scan == PLAT_SCAN_SHIFT || scan == PLAT_SCAN_CTRL;
}

void plat_key_wait(struct plat_key *key)
{
    for (;;) {
	if (plat_key_poll(key) && !is_modifier_event(key->scan))
	    return;
    }
}

/*
 * String editing reads keys through the DOS console
 * input calls (_INKEY to wait, _INPOUT to peek/drain),
 * not IOCS directly: a resident FEP (ASK68K) sits on the
 * DOS console-input path and itself consumes the IOCS
 * queue, tracking Shift/Ctrl from the queued events.  An
 * application reading _B_KEYINP itself steals those
 * events, so Ctrl+XF1 never reaches the FEP and it never
 * starts (and modifier state can lock up inside ASK68K).
 * Through DOS input the FEP sees the activation key,
 * holds the romaji/kana keys while converting, and
 * delivers the confirmed Shift_JIS bytes as ordinary
 * character codes.  The stream carries no scan codes:
 * cursor keys arrive as control codes and HOME as its
 * KEY.SYS string (see io.c translate()).
 *
 * Blocking input, used only while a string is being
 * edited.  Gameplay input polls BITSNS edges (no
 * typeahead, Shift+direction synthesis), but that path
 * cannot see Japanese input: a FEP delivers confirmed
 * Shift_JIS bytes with no matching physical key edge,
 * and the keyboard's own full-width mode likewise
 * queues two-byte codes.  Polling edges would insert
 * the romaji letters and drop the confirmed bytes.
 * ROM key repeat still applies to held BS/cursor keys.
 * The caller flushes the queue on entry and exit, so
 * no typeahead leaks either way.
 */
void plat_key_queue_wait(struct plat_key *key)
{
    key->scan = 0;
    key->code = _dos_inkey() & 0xff;
    key->mods = plat_mods();
    /* HOME arrives through the DOS stream as its
     * KEY.SYS string ESC 'E', queued together; a lone
     * ESC (cancel) has nothing queued behind it. */
    if (key->code == 0x1b && (_dos_inpout(0xfe) & 0xff) == 'E') {
	_dos_inpout(0xff);
	key->scan = PLAT_SCAN_HOME;
	key->code = 0;
    }
}

void plat_key_flush(void)
{
    /* Drain through DOS as well, so flushing around string
     * editing does not steal queued events from a FEP. */
    while (_dos_inpout(0xfe) != 0)
	_dos_inpout(0xff);
    bits_update();
    memcpy(bits_prev, bits_now, sizeof(bits_now));
    memcpy(flush_held, bits_now, sizeof(bits_now));
    pending_head = pending_count = 0;
}

void plat_key_ack_mode(int on)
{
    ack_mode = on;
}

/*
 * Settle before string editing: drain the queue and wait
 * briefly for keys held at entry to be released, so their
 * ROM repeats cannot type into the editor.  The wait is
 * bounded: a missed key-off can leave a BITSNS level bit
 * stuck set with no release event ever coming, and that
 * must not block the key for the whole edit (the held
 * mark alone would).  After the wait the queue is drained
 * again and the held marks are cleared; a key still held
 * past the timeout repeats into the editor, which the
 * player can see and erase.
 */
void plat_key_settle(void)
{
    long deadline = plat_ticks() + 30;	/* 0.3 s */
    int g, down;

    plat_key_flush();
    for (;;) {
	bits_update();
	down = 0;
	for (g = 0; g < 16; g++) {
	    unsigned char bits = bits_now[g];
	    if (g == (PLAT_SCAN_SHIFT >> 3))
		bits &= ~(1 << (PLAT_SCAN_SHIFT & 7));
	    if (g == (PLAT_SCAN_CTRL >> 3))
		bits &= ~(1 << (PLAT_SCAN_CTRL & 7));
	    if (bits)
		down = 1;
	}
	if (!down || plat_ticks() >= deadline)
	    break;
    }
    plat_key_flush();
    memset(flush_held, 0, sizeof(flush_held));
}

/*
 * While a string is being edited, give the function-key
 * row back: plat_init() hides it (mode 2) for the game
 * screen, but a FEP shows its conversion line in that row,
 * so with the row hidden the conversion state is invisible
 * even when the FEP does start.  Restore the mode that was
 * in force at startup (mode 3, ordinary row, if that could
 * not be determined) for the edit, and hide the row again
 * afterwards.  Changing the mode redraws the labels and
 * resets the scroll range, so re-assert the game console
 * region after each change.
 */
void plat_fep_mode(int on)
{
    if (!initialised)
	return;
    if (on)
	_dos_c_fnkmod(saved_fnkmod >= 0 ? saved_fnkmod : 3);
    else
	_dos_c_fnkmod(2);
    _iocs_b_consol(plat_origin_x, plat_origin_y,
		   plat_origin_x + phys_cols - 1,
		   plat_origin_y + phys_rows - 1);
}

void plat_key_scan_init(void)
{
    bits_update();
    memcpy(bits_prev, bits_now, sizeof(bits_now));
    pending_head = pending_count = 0;
}

void plat_key_scan(void)
{
    /* refresh the level only; edges stay pending for poll */
    bits_update();
}

int plat_key_down(int scan) { return bit_of(bits_now, scan); }

int plat_key_pressed(int scan)
{
    return bit_of(bits_now, scan) && !bit_of(bits_prev, scan);
}
int plat_key_released(int scan)
{
    return !bit_of(bits_now, scan) && bit_of(bits_prev, scan);
}
