/* Copyright (c) 2026 YagenNankoz
 * BSD 3-clause; see LICENSE. */
/* optfile.c - persistent options.  See optfile.h.
 *
 * File format:
 *
 *   # comment            (';' also starts a comment)
 *   terse = false        bool: true/false (yes/no, on/off, 1/0,
 *   mono  = true         t/f also accepted, case-insensitive)
 *   name  = rogue        strings: rest of line, trimmed; a
 *   mesg  = MESG_E.TXT   trailing " ; comment" is not part of
 *   color = COLOR.TXT    the value.  Keys are case-insensitive.
 *
 * Saving streams the old file to a temporary file, replacing only
 * the value part of known-key lines (the part up to '=' and any
 * trailing comment are kept), copying every other line verbatim,
 * and appending any known keys the file did not have.  The
 * temporary file then replaces the original.  If anything fails
 * the temporary file is removed and the original kept.
 *
 * The five string options are special (see optfile.h): a
 * line is written only when the user set the value
 * explicitly; otherwise saving drops any such line the
 * file already had and the built-in default applies.  An
 * empty value in the file counts as unset.
 *
 * File I/O is Human68k DOS directly; no stdio/printf is pulled in.
 */
#include <string.h>
#include <x68k/dos.h>
#include "rogue.h"
#include "optfile.h"

/* option item table: key, kind, storage */
#define OPT_BOOL 0
#define OPT_STR  1

struct opt_item {
    const char *key;
    int kind;
    bool *bval;		/* OPT_BOOL */
    char *sval;		/* OPT_STR, MAXSTR bytes */
};

static struct opt_item opt_items[] = {
    { "terse",  OPT_BOOL, &terse,       0 },
    { "slime",  OPT_BOOL, &slime_opt, 0 },
    { "jump",   OPT_BOOL, &jump,        0 },
    { "step",   OPT_BOOL, &slow_invent, 0 },
    { "askme",  OPT_BOOL, &askme,       0 },
    { "passgo", OPT_BOOL, &passgo,      0 },
    { "mono",   OPT_BOOL, &mono,        0 },
    { "name",   OPT_STR,  0, whoami },
    { "fruit",  OPT_STR,  0, fruit },
    { "file",   OPT_STR,  0, file_name },
    { "mesg",   OPT_STR,  0, mesg_file_name },
    { "color",  OPT_STR,  0, color_file_name },
    { "wide",   OPT_BOOL, &wide,        0 },
};
#define OPT_ITEM_COUNT (sizeof opt_items / sizeof opt_items[0])

/* Set when a string value came from the option file or was
 * changed on the options screen; while clear, the built-in
 * default applies and no line is written back.  The fruit
 * default is taken from the message definition (MESG(2));
 * an unset player name leaves the startup prompt without a
 * stored default to offer; unset file / mesg / color use
 * the default file names. */
static int fruit_explicit;
static int name_explicit;
static int file_explicit;
static int mesg_explicit;
static int color_explicit;

int optfile_fruit_explicit(void)
{
    return fruit_explicit;
}

void optfile_fruit_mark_explicit(void)
{
    fruit_explicit = 1;
}

void optfile_fruit_clear_explicit(void)
{
    fruit_explicit = 0;
}

int optfile_name_explicit(void)
{
    return name_explicit;
}

void optfile_name_mark_explicit(void)
{
    name_explicit = 1;
}

void optfile_name_clear_explicit(void)
{
    name_explicit = 0;
}

int optfile_file_explicit(void)
{
    return file_explicit;
}

void optfile_file_set_explicit(int explicit)
{
    file_explicit = explicit != 0;
}

int optfile_mesg_explicit(void)
{
    return mesg_explicit;
}

void optfile_mesg_set_explicit(int explicit)
{
    mesg_explicit = explicit != 0;
}

int optfile_color_explicit(void)
{
    return color_explicit;
}

void optfile_color_set_explicit(int explicit)
{
    color_explicit = explicit != 0;
}

static int is_fruit_item(int idx)
{
    return opt_items[idx].sval == fruit;
}

static int is_name_item(int idx)
{
    return opt_items[idx].sval == whoami;
}

static int is_file_item(int idx)
{
    return opt_items[idx].sval == file_name;
}

static int is_mesg_item(int idx)
{
    return opt_items[idx].sval == mesg_file_name;
}

static int is_color_item(int idx)
{
    return opt_items[idx].sval == color_file_name;
}

/* Items whose line is written only when set explicitly. */
static int item_unset(int idx)
{
    return (is_fruit_item(idx) && !fruit_explicit)
	|| (is_name_item(idx) && !name_explicit)
	|| (is_file_item(idx) && !file_explicit)
	|| (is_mesg_item(idx) && !mesg_explicit)
	|| (is_color_item(idx) && !color_explicit);
}

/* ---------------- snapshot ---------------- */

void opt_snapshot_take(struct opt_snapshot *snap)
{
    snap->terse = terse;
    snap->slime = slime_opt;
    snap->jump = jump;
    snap->step = slow_invent;
    snap->askme = askme;
    snap->passgo = passgo;
    snap->mono = mono;
    snap->wide = wide;
    snap->fruit_explicit = fruit_explicit;
    snap->name_explicit = name_explicit;
    snap->file_explicit = file_explicit;
    snap->mesg_explicit = mesg_explicit;
    snap->color_explicit = color_explicit;
    strcpy(snap->name, whoami);
    strcpy(snap->fruit, fruit);
    strcpy(snap->file, file_name);
    strcpy(snap->mesg, mesg_file_name);
    strcpy(snap->color, color_file_name);
}

int opt_snapshot_changed(const struct opt_snapshot *snap)
{
    return snap->terse != terse || snap->slime != slime_opt
	|| snap->jump != jump || snap->step != slow_invent
	|| snap->askme != askme || snap->passgo != passgo
	|| snap->mono != mono || snap->wide != wide
	|| snap->fruit_explicit != fruit_explicit
	|| snap->name_explicit != name_explicit
	|| snap->file_explicit != file_explicit
	|| snap->mesg_explicit != mesg_explicit
	|| snap->color_explicit != color_explicit
	|| strcmp(snap->name, whoami) != 0
	|| strcmp(snap->fruit, fruit) != 0
	|| strcmp(snap->file, file_name) != 0
	|| strcmp(snap->mesg, mesg_file_name) != 0
	|| strcmp(snap->color, color_file_name) != 0;
}

/* ---------------- parsing helpers ---------------- */

static int lower(int c)
{
    if (c >= 'A' && c <= 'Z')
	return c + ('a' - 'A');
    return c;
}

static const char *skip_space(const char *p)
{
    while (*p == ' ' || *p == '\t')
	p++;
    return p;
}

/* case-insensitive compare of a token of length len with a word */
static int word_eq(const char *tok, int len, const char *word)
{
    int i;
    if ((int)strlen(word) != len)
	return 0;
    for (i = 0; i < len; i++)
	if (lower((unsigned char)tok[i]) != word[i])
	    return 0;
    return 1;
}

/* Parse one line.  If it is a known-key "key = value" line,
 * returns the item index and sets *eqpos to the offset just past
 * '=' and *value to the trimmed value (in a scratch copy the
 * caller provides via vbuf, with any trailing " ; comment"
 * removed and *comment pointing at that comment in the original
 * line, or NULL).  Returns -1 for blank/comment/unknown/malformed
 * lines.  The line itself is not modified. */
static int parse_line(const char *line, int *eqpos,
		      char *vbuf, int vbufsize, const char **comment)
{
    const char *p = skip_space(line);
    const char *kstart;
    int klen, i;
    const char *v, *vend, *c;

    *comment = 0;
    if (*p == '\0' || *p == '#' || *p == ';' || *p == '\r' || *p == '\n')
	return -1;
    kstart = p;
    while ((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z')
	   || (*p >= '0' && *p <= '9') || *p == '_')
	p++;
    klen = p - kstart;
    if (klen == 0)
	return -1;
    p = skip_space(p);
    if (*p != '=')
	return -1;
    p++;
    *eqpos = p - line;
    for (i = 0; i < (int)OPT_ITEM_COUNT; i++)
	if (word_eq(kstart, klen, opt_items[i].key))
	    break;
    if (i >= (int)OPT_ITEM_COUNT)
	return -1;
    /* value: skip spaces, cut at end of line or " ;" / " #" */
    v = skip_space(p);
    vend = v;
    c = 0;
    while (*vend && *vend != '\r' && *vend != '\n') {
	if ((*vend == ';' || *vend == '#') && vend > v
	    && (vend[-1] == ' ' || vend[-1] == '\t')) {
	    c = vend;
	    break;
	}
	vend++;
    }
    *comment = c;
    while (vend > v && (vend[-1] == ' ' || vend[-1] == '\t'))
	vend--;
    if (vend - v >= vbufsize)
	vend = v + vbufsize - 1;
    memcpy(vbuf, v, vend - v);
    vbuf[vend - v] = '\0';
    return i;
}

/* Apply a parsed value to its item.  Returns 1 if accepted. */
static int apply_value(int idx, const char *value)
{
    struct opt_item *it = &opt_items[idx];
    int len = strlen(value);

    if (it->kind == OPT_BOOL) {
	if (word_eq(value, len, "true") || word_eq(value, len, "yes")
	    || word_eq(value, len, "on") || word_eq(value, len, "t")
	    || word_eq(value, len, "1")) {
	    *it->bval = TRUE;
	    return 1;
	}
	if (word_eq(value, len, "false") || word_eq(value, len, "no")
	    || word_eq(value, len, "off") || word_eq(value, len, "f")
	    || word_eq(value, len, "0")) {
	    *it->bval = FALSE;
	    return 1;
	}
	return 0;	/* unparsable: keep current value */
    }
    if (len == 0) {
	/* an empty line means unset: the fruit caller takes
	 * the default from the message definition, the name
	 * prompt is left without a stored default, and the
	 * file names return to their defaults */
	if (is_fruit_item(idx)) {
	    fruit_explicit = 0;
	    it->sval[0] = '\0';
	} else if (is_name_item(idx)) {
	    name_explicit = 0;
	    it->sval[0] = '\0';
	} else if (is_file_item(idx)) {
	    file_explicit = 0;
	    strcpy(it->sval, OPTFILE_DEFAULT_SAVE);
	} else if (is_mesg_item(idx)) {
	    mesg_explicit = 0;
	    strcpy(it->sval, MESG_DEFAULT_FILE);
	} else if (is_color_item(idx)) {
	    color_explicit = 0;
	    strcpy(it->sval, COLOR_DEFAULT_FILE);
	}
	return 1;
    }
    if (len >= MAXSTR)
	len = MAXSTR - 1;
    memcpy(it->sval, value, len);
    it->sval[len] = '\0';
    if (is_fruit_item(idx))
	fruit_explicit = 1;
    if (is_name_item(idx))
	name_explicit = 1;
    if (is_file_item(idx))
	file_explicit = 1;
    if (is_mesg_item(idx))
	mesg_explicit = 1;
    if (is_color_item(idx))
	color_explicit = 1;
    return 1;
}

/* ---------------- buffered line reader (as mesg.c) ---------------- */

struct opt_reader {
    int fd;
    int pos, len;
    char buf[512];
};

/* Read one raw line including its terminator into buf.
 * Returns length, or -1 at end of file.  Overlong lines are
 * returned in pieces (the caller treats a piece without a
 * terminator as a verbatim/unknown line). */
static int opt_getline(struct opt_reader *r, char *buf, int bufsize)
{
    int n = 0;
    while (n < bufsize - 1) {
	int c;
	if (r->pos >= r->len) {
	    r->len = _dos_read(r->fd, r->buf, sizeof(r->buf));
	    r->pos = 0;
	    if (r->len <= 0)
		break;
	}
	c = (unsigned char)r->buf[r->pos++];
	buf[n++] = c;
	if (c == '\n')
	    break;
    }
    if (n == 0)
	return -1;
    buf[n] = '\0';
    return n;
}

static int write_all(int fd, const char *buf, int len)
{
    return _dos_write(fd, buf, len) == len ? 0 : -1;
}

static int write_str(int fd, const char *s)
{
    return write_all(fd, s, strlen(s));
}

/* "key = value\r\n" for one item */
static int write_item(int fd, int idx)
{
    struct opt_item *it = &opt_items[idx];
    if (write_str(fd, it->key) < 0 || write_str(fd, " = ") < 0)
	return -1;
    if (write_str(fd, it->kind == OPT_BOOL
		  ? (*it->bval ? "true" : "false") : it->sval) < 0)
	return -1;
    return write_str(fd, "\r\n");
}

static int write_header(int fd)
{
    return write_str(fd,
	"# Rogue 5.2 (X68000) option file\r\n"
	"# key = value ; comment.  Booleans: true/false.\r\n"
	"# mesg/color select the message / colour definition files.\r\n");
}

/* Create a fresh option file holding every item. */
static int optfile_create(void)
{
    int fd, i, rc = 0;

    fd = _dos_create(OPTFILE_NAME, 0x20);
    if (fd < 0)
	return -1;
    if (write_header(fd) < 0)
	rc = -1;
    for (i = 0; rc == 0 && i < (int)OPT_ITEM_COUNT; i++) {
	if (item_unset(i))
	    continue;	/* unset string: not persisted */
	if (write_item(fd, i) < 0)
	    rc = -1;
    }
    if (_dos_close(fd) < 0)
	rc = -1;
    return rc;
}

/* ---------------- load / save ---------------- */

int optfile_load(void)
{
    struct opt_reader r;
    char line[512], value[256];
    int eqpos;
    const char *comment;

    r.fd = _dos_open(OPTFILE_NAME, 0);	/* 0 = read */
    if (r.fd < 0)
	return optfile_create() == 0 ? 1 : -1;
    r.pos = r.len = 0;
    while (opt_getline(&r, line, sizeof(line)) >= 0) {
	int idx = parse_line(line, &eqpos, value, sizeof(value), &comment);
	if (idx >= 0)
	    apply_value(idx, value);
    }
    _dos_close(r.fd);
    return 0;
}

int optfile_save(void)
{
    struct opt_reader r;
    char line[512], value[256];
    unsigned char seen[OPT_ITEM_COUNT];
    int out, i, rc = 0, last_had_newline = 1;

    memset(seen, 0, sizeof(seen));
    r.fd = _dos_open(OPTFILE_NAME, 0);
    if (r.fd < 0)
	return optfile_create();
    out = _dos_create(OPTFILE_TMP, 0x20);
    if (out < 0) {
	_dos_close(r.fd);
	return -1;
    }
    r.pos = r.len = 0;
    while (rc == 0 && opt_getline(&r, line, sizeof(line)) >= 0) {
	int len = strlen(line);
	int eqpos, idx;
	const char *comment;
	last_had_newline = len > 0 && line[len - 1] == '\n';
	idx = parse_line(line, &eqpos, value, sizeof(value), &comment);
	if (idx < 0) {
	    /* comment / unknown / malformed: verbatim, but the
	     * line terminator is normalised to CR,LF (the
	     * Human68k convention) so a file that arrived with
	     * LF endings does not end up mixed.  A piece of an
	     * overlong line has no terminator and is copied
	     * as-is. */
	    int body = len;
	    while (body > 0 && (line[body - 1] == '\n'
				|| line[body - 1] == '\r'))
		body--;
	    if (write_all(out, line, body) < 0)
		rc = -1;
	    else if (body < len && write_str(out, "\r\n") < 0)
		rc = -1;
	} else if (item_unset(idx)) {
	    /* unset string: drop the line entirely */
	    seen[idx] = 1;
	    last_had_newline = 1;
	} else {
	    struct opt_item *it = &opt_items[idx];
	    seen[idx] = 1;
	    /* keep everything up to and including '=', replace value */
	    if (write_all(out, line, eqpos) < 0
		|| write_str(out, " ") < 0
		|| write_str(out, it->kind == OPT_BOOL
			     ? (*it->bval ? "true" : "false")
			     : it->sval) < 0)
		rc = -1;
	    if (rc == 0 && comment) {
		/* preserve the trailing comment, without its
		 * line terminator */
		int clen = strlen(comment);
		while (clen > 0 && (comment[clen - 1] == '\n'
				    || comment[clen - 1] == '\r'))
		    clen--;
		if (write_str(out, " ") < 0
		    || write_all(out, comment, clen) < 0)
		    rc = -1;
	    }
	    if (rc == 0 && write_str(out, "\r\n") < 0)
		rc = -1;
	}
    }
    /* append keys the file did not have */
    if (rc == 0 && !last_had_newline)
	if (write_str(out, "\r\n") < 0)
	    rc = -1;
    for (i = 0; rc == 0 && i < (int)OPT_ITEM_COUNT; i++) {
	if (seen[i])
	    continue;
	if (item_unset(i))
	    continue;	/* unset string: not persisted */
	if (write_item(out, i) < 0)
	    rc = -1;
    }
    _dos_close(r.fd);
    if (_dos_close(out) < 0)
	rc = -1;
    if (rc < 0) {
	_dos_delete(OPTFILE_TMP);
	return -1;
    }
    if (_dos_delete(OPTFILE_NAME) < 0
	|| _dos_rename(OPTFILE_TMP, OPTFILE_NAME) < 0) {
	_dos_delete(OPTFILE_TMP);
	return -1;
    }
    return 0;
}
