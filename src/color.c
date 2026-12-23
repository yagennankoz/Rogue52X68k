/* Copyright (c) 2026 YagenNankoz
 * BSD 3-clause; see LICENSE. */
/* color.c - externalised colour definitions.  See color.h.
 *
 * Fallback policy (same shape as mesg.c): the built-in
 * defaults are seeded first, each valid definition is applied, and
 * a missing / malformed / out-of-range entry leaves that one item
 * at its built-in default.  A file that cannot be opened keeps the
 * current colours.  Failures are silent; counts are
 * available via color_last_status().
 *
 * File I/O is Human68k DOS directly; no stdio/printf is pulled in.
 */
#include <string.h>
#include <x68k/dos.h>
#include "color.h"

static struct color_status last_status;

/* category names, in plat_cat order */
static const char *cat_names[PLAT_CAT_MAX] = {
    "msg", "status", "list", "prompt",
    "wall", "floor", "passage", "door", "stairs", "trap",
    "player", "monster", "detected", "gold",
    "weapon", "armor", "potion", "scroll", "ring", "stick",
    "food", "amulet", "magic",
    "log", "pane_label", "pane_value", "pane_sep", "pane_warn"
};

/* tables being built by color_load(), seeded with the defaults */
static int new_palette[16];
static unsigned char new_cat_color[PLAT_CAT_MAX];
static unsigned char new_cat_attr[PLAT_CAT_MAX];
static unsigned char seen_palette[16];
static unsigned char seen_cat[PLAT_CAT_MAX];

void color_init(void)
{
    memset(&last_status, 0, sizeof(last_status));
    plat_reset_colors();
}

const struct color_status *color_last_status(void)
{
    return &last_status;
}

/* ---------------- parsing helpers ---------------- */

static const char *skip_space(const char *p)
{
    while (*p == ' ' || *p == '\t')
	p++;
    return p;
}

static int lower(int c)
{
    if (c >= 'A' && c <= 'Z')
	return c + ('a' - 'A');
    return c;
}

/* Case-insensitive compare of a token [p, p+len) with a word. */
static int token_eq(const char *p, int len, const char *word)
{
    int i;
    for (i = 0; i < len; i++) {
	if (word[i] == '\0' || lower((unsigned char)p[i]) != word[i])
	    return 0;
    }
    return word[len] == '\0';
}

/* Parse an unsigned decimal number.  Returns the value and sets
 * *next past it, or -1 if there is no number / it is absurd. */
static long parse_uint(const char *p, const char **next)
{
    long v = 0;
    int any = 0;
    while (*p >= '0' && *p <= '9') {
	any = 1;
	v = v * 10 + (*p - '0');
	if (v > 100000L)
	    return -1;
	p++;
    }
    if (!any)
	return -1;
    *next = p;
    return v;
}

static int hexval(int c)
{
    if (c >= '0' && c <= '9')
	return c - '0';
    c = lower(c);
    if (c >= 'a' && c <= 'f')
	return c - 'a' + 10;
    return -1;
}

/* 8-bit component -> 5-bit palette component, rounded. */
static int quantise(int v)
{
    return (v * 31 + 127) / 255;
}

/* After a value: only spaces, an optional ';' comment, or end. */
static int at_line_end(const char *p)
{
    p = skip_space(p);
    return *p == '\0' || *p == ';';
}

/* ---------------- definition lines ---------------- */

/* [palette] line: "index = #RRGGBB" or "index = r,g,b" (0..31). */
static void palette_line(const char *p, int truncated)
{
    const char *next;
    long idx;
    int r, g, b, ok = 1;

    idx = parse_uint(p, &next);
    if (idx < 0) {
	last_status.rejected++;
	return;
    }
    p = skip_space(next);
    if (*p != '=') {
	last_status.rejected++;
	return;
    }
    p = skip_space(p + 1);
    r = g = b = 0;
    if (*p == '#') {
	int i, v[6];
	p++;
	for (i = 0; i < 6; i++) {
	    v[i] = hexval((unsigned char)p[i]);
	    if (v[i] < 0)
		ok = 0;
	}
	if (ok) {
	    r = quantise(v[0] * 16 + v[1]);
	    g = quantise(v[2] * 16 + v[3]);
	    b = quantise(v[4] * 16 + v[5]);
	    p += 6;
	}
    } else {
	long comp[3];
	int i;
	for (i = 0; i < 3 && ok; i++) {
	    comp[i] = parse_uint(p, &next);
	    if (comp[i] < 0 || comp[i] > 31)
		ok = 0;
	    else {
		p = skip_space(next);
		if (i < 2) {
		    if (*p != ',')
			ok = 0;
		    else
			p = skip_space(p + 1);
		}
	    }
	}
	if (ok) {
	    r = (int)comp[0];
	    g = (int)comp[1];
	    b = (int)comp[2];
	}
    }
    if (ok && !at_line_end(p))
	ok = 0;
    if (truncated)
	ok = 0;

    if (idx > 15) {		/* out-of-range palette index */
	last_status.rejected++;
	return;
    }
    if (seen_palette[idx])
	last_status.duplicate++;
    seen_palette[idx] = 1;
    if (!ok) {
	/* this item falls back to its built-in default */
	new_palette[idx] = plat_default_palette_rgb((int)idx);
	last_status.rejected++;
	return;
    }
    new_palette[idx] = PLAT_RGB(r, g, b);
    last_status.applied++;
}

/* [category] line: "name = palette [bold] [reverse] [none]". */
static void category_line(const char *p, int truncated)
{
    const char *name = p;
    const char *next;
    long pal;
    int len = 0, cat = -1, attr = 0, ok = 1, i;

    while ((p[len] >= 'a' && p[len] <= 'z') ||
	   (p[len] >= 'A' && p[len] <= 'Z') ||
	   (p[len] >= '0' && p[len] <= '9') || p[len] == '_')
	len++;
    if (len == 0) {
	last_status.rejected++;
	return;
    }
    for (i = 0; i < PLAT_CAT_MAX; i++)
	if (token_eq(name, len, cat_names[i]))
	    cat = i;
    p = skip_space(p + len);
    if (*p != '=') {
	last_status.rejected++;
	return;
    }
    p = skip_space(p + 1);
    pal = parse_uint(p, &next);
    if (pal < 0)
	ok = 0;
    else
	p = next;

    /* optional attribute words, space/comma separated */
    while (ok) {
	int wlen = 0;
	p = skip_space(p);
	if (*p == ',')
	    p = skip_space(p + 1);
	if (*p == '\0' || *p == ';')
	    break;
	while ((p[wlen] >= 'a' && p[wlen] <= 'z') ||
	       (p[wlen] >= 'A' && p[wlen] <= 'Z'))
	    wlen++;
	if (wlen == 0) {
	    ok = 0;
	    break;
	}
	if (token_eq(p, wlen, "bold"))
	    attr |= PLAT_ATTR_BOLD;
	else if (token_eq(p, wlen, "reverse"))
	    attr |= PLAT_ATTR_REVERSE;
	else if (token_eq(p, wlen, "none"))
	    attr = 0;
	else
	    ok = 0;
	p += wlen;
    }
    if (truncated)
	ok = 0;
    if (ok && pal > 15)
	ok = 0;
    if (ok && cat >= 0 && PLAT_CAT_IS_UI(cat) && pal > 3)
	ok = 0;			/* B_PUTMES reaches palette 0..3 only;
				   log/pane_* may use 0..15 (their
				   runs are recoloured over all
				   four text planes) */

    if (cat < 0) {
	last_status.unknown++;
	return;
    }
    if (seen_cat[cat])
	last_status.duplicate++;
    seen_cat[cat] = 1;
    if (!ok) {
	new_cat_color[cat] = (unsigned char)plat_default_cat_color(cat);
	new_cat_attr[cat] = (unsigned char)plat_default_cat_attr(cat);
	last_status.rejected++;
	return;
    }
    new_cat_color[cat] = (unsigned char)pal;
    new_cat_attr[cat] = (unsigned char)attr;
    last_status.applied++;
}

/* Buffered line reader over _dos_read (same shape as mesg.c). */
struct color_reader {
    int fd;
    int pos;
    int len;
    char buf[512];
};

static int color_getc(struct color_reader *r)
{
    if (r->pos >= r->len) {
	r->len = _dos_read(r->fd, r->buf, sizeof(r->buf));
	r->pos = 0;
	if (r->len <= 0)
	    return -1;
    }
    return (unsigned char)r->buf[r->pos++];
}

static int color_getline(struct color_reader *r, char *line, int size,
			 int *truncated)
{
    int n = 0, c, any = 0;
    *truncated = 0;
    while ((c = color_getc(r)) >= 0) {
	any = 1;
	if (c == '\n')
	    break;
	if (c == '\r')
	    continue;
	if (n < size - 1)
	    line[n++] = (char)c;
	else
	    *truncated = 1;
    }
    if (!any)
	return -1;
    line[n] = '\0';
    return n;
}

#define SECTION_NONE 0
#define SECTION_PALETTE 1
#define SECTION_CATEGORY 2
#define SECTION_UNKNOWN 3

int color_load(const char *path)
{
    struct color_reader r;
    char line[256];
    int truncated, i, defined = 0, section = SECTION_NONE;

    memset(&last_status, 0, sizeof(last_status));
    r.fd = _dos_open(path, 0);	/* 0 = read */
    if (r.fd < 0) {
	last_status.missing = COLOR_ITEM_COUNT;
	return -1;		/* keep the current colours */
    }
    r.pos = r.len = 0;

    /* seed with the built-in defaults: undefined or refused items
     * stay at their default (same fallback as mesg.c) */
    for (i = 0; i < 16; i++) {
	new_palette[i] = plat_default_palette_rgb(i);
	seen_palette[i] = 0;
    }
    for (i = 0; i < PLAT_CAT_MAX; i++) {
	new_cat_color[i] = (unsigned char)plat_default_cat_color(i);
	new_cat_attr[i] = (unsigned char)plat_default_cat_attr(i);
	seen_cat[i] = 0;
    }

    while (color_getline(&r, line, sizeof(line), &truncated) >= 0) {
	const char *p = skip_space(line);
	if (*p == '\0' || *p == '#' || *p == ';')
	    continue;		/* blank / comment */
	if (*p == '[') {
	    const char *close = strchr(p, ']');
	    const char *name = skip_space(p + 1);
	    const char *end = close;
	    if (end != NULL)
		while (end > name && (end[-1] == ' ' || end[-1] == '\t'))
		    end--;
	    if (close == NULL || !at_line_end(close + 1)) {
		last_status.rejected++;
		section = SECTION_UNKNOWN;
	    } else if (token_eq(name, (int)(end - name), "palette")) {
		section = SECTION_PALETTE;
	    } else if (token_eq(name, (int)(end - name), "category")) {
		section = SECTION_CATEGORY;
	    } else {
		last_status.rejected++;
		section = SECTION_UNKNOWN;
	    }
	    continue;
	}
	if (section == SECTION_PALETTE)
	    palette_line(p, truncated);
	else if (section == SECTION_CATEGORY)
	    category_line(p, truncated);
	else
	    last_status.rejected++;
    }
    _dos_close(r.fd);

    for (i = 0; i < 16; i++)
	if (seen_palette[i])
	    defined++;
    for (i = 0; i < PLAT_CAT_MAX; i++)
	if (seen_cat[i])
	    defined++;
    last_status.missing = COLOR_ITEM_COUNT - defined;

    /* commit at once, then redraw so a reload is visible now */
    for (i = 0; i < 16; i++)
	plat_set_palette_rgb(i, new_palette[i]);
    for (i = 0; i < PLAT_CAT_MAX; i++) {
	plat_set_cat_color(i, new_cat_color[i]);
	plat_set_cat_attr(i, new_cat_attr[i]);
    }
    plat_invalidate();
    plat_redraw_current();
    return 0;
}
