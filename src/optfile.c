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
 * The six string options are special (see optfile.h): a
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
    { "pane",   OPT_BOOL, &pane_opt,    0 },
    { "panebg", OPT_BOOL, &panebg_opt,  0 },
    { "bgfile", OPT_STR,  0, bg_file_name },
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
static int bgfile_explicit;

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

int optfile_bgfile_explicit(void)
{
    return bgfile_explicit;
}

void optfile_bgfile_set_explicit(int explicit)
{
    bgfile_explicit = explicit != 0;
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

static int is_bgfile_item(int idx)
{
    return opt_items[idx].sval == bg_file_name;
}

/* Items whose line is written only when set explicitly. */
static int item_unset(int idx)
{
    return (is_fruit_item(idx) && !fruit_explicit)
	|| (is_name_item(idx) && !name_explicit)
	|| (is_file_item(idx) && !file_explicit)
	|| (is_mesg_item(idx) && !mesg_explicit)
	|| (is_color_item(idx) && !color_explicit)
	|| (is_bgfile_item(idx) && !bgfile_explicit);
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
    snap->pane = pane_opt;
    snap->panebg = panebg_opt;
    snap->fruit_explicit = fruit_explicit;
    snap->name_explicit = name_explicit;
    snap->file_explicit = file_explicit;
    snap->mesg_explicit = mesg_explicit;
    snap->color_explicit = color_explicit;
    snap->bgfile_explicit = bgfile_explicit;
    strcpy(snap->name, whoami);
    strcpy(snap->fruit, fruit);
    strcpy(snap->file, file_name);
    strcpy(snap->mesg, mesg_file_name);
    strcpy(snap->color, color_file_name);
    strcpy(snap->bgfile, bg_file_name);
}

int opt_snapshot_changed(const struct opt_snapshot *snap)
{
    return snap->terse != terse || snap->slime != slime_opt
	|| snap->jump != jump || snap->step != slow_invent
	|| snap->askme != askme || snap->passgo != passgo
	|| snap->mono != mono || snap->wide != wide
	|| snap->pane != pane_opt || snap->panebg != panebg_opt
	|| snap->fruit_explicit != fruit_explicit
	|| snap->name_explicit != name_explicit
	|| snap->file_explicit != file_explicit
	|| snap->mesg_explicit != mesg_explicit
	|| snap->color_explicit != color_explicit
	|| snap->bgfile_explicit != bgfile_explicit
	|| strcmp(snap->name, whoami) != 0
	|| strcmp(snap->fruit, fruit) != 0
	|| strcmp(snap->file, file_name) != 0
	|| strcmp(snap->mesg, mesg_file_name) != 0
	|| strcmp(snap->color, color_file_name) != 0
	|| strcmp(snap->bgfile, bg_file_name) != 0;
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
	} else if (is_bgfile_item(idx)) {
	    bgfile_explicit = 0;
	    strcpy(it->sval, PLAT_BG_DEFAULT_FILE);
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
    if (is_bgfile_item(idx))
	bgfile_explicit = 1;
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

/* ---------------- command-line options ---------------- */

/*
 * Startup parameters override the option file for this
 * process only:
 *
 *   ROGUE52 [--]key=value ...   any of the sixteen options
 *   ROGUE52 --wide --no-slime   bare boolean = true,
 *                               no- prefix = false
 *   ROGUE52 12345               fixed seed (unscored), as
 *                               before
 *   ROGUE52 --score             show the ranking board
 *                               (for the wide/slime mode in
 *                               force) and exit; -s and
 *                               --ranking are aliases
 *   ROGUE52 -h                  usage
 *
 * Keys are the option-file keys, case-insensitive; the
 * leading dashes are optional (one or two).  Boolean values
 * are the option file's words (true/false, yes/no, on/off,
 * t/f, 1/0).  String options need =value; an empty value
 * (--name=) unsets the option for this run, like an empty
 * line in the option file.  Values are at most MAXSTR-1
 * bytes.  A repeated key keeps the last value.  An unknown
 * key, a malformed value, or a string option without
 * =value prints the usage and exits before the game starts.
 *
 * The overrides are applied after the option file is read
 * and are never written back to it: optfile_save() swaps
 * the option-file values back in for any override the
 * player has not since changed, so an options-screen
 * write-back triggered by some other change does not
 * persist them.  Changing an overridden option on the
 * options screen (or typing a different name at the prompt)
 * is a real change and does persist.  wide/slime given
 * here select the starting mode directly, with no restart
 * question; a restored save still returns to its recorded
 * mode, and the command-line mode applies again from the
 * next new game in the same process.
 */
/* Set by --score / -s / --ranking: main() shows the board
 * for the mode in force (option file plus overrides) and
 * exits without starting a game.  Combining it with a
 * fixed seed is rejected as meaningless. */
static int cmd_show_score;

int optfile_show_score(void)
{
    return cmd_show_score;
}

struct cmd_override {
    int present;	/* given on the command line */
    int active;		/* applied; still suppressing write-back */
    char value[MAXSTR];	/* raw value text ("" = unset) */
    char cmd_value[MAXSTR]; /* applied string value */
    int cmd_explicit;	/* applied explicit state (strings) */
    int cmd_bool;	/* applied value (booleans) */
    char opt_value[MAXSTR]; /* option-file string value */
    int opt_explicit;	/* option-file explicit state */
    int opt_bool;	/* option-file value (booleans) */
};
static struct cmd_override cmd_overrides[OPT_ITEM_COUNT];

static int *explicit_slot(int idx)
{
    if (is_fruit_item(idx)) return &fruit_explicit;
    if (is_name_item(idx)) return &name_explicit;
    if (is_file_item(idx)) return &file_explicit;
    if (is_mesg_item(idx)) return &mesg_explicit;
    if (is_color_item(idx)) return &color_explicit;
    if (is_bgfile_item(idx)) return &bgfile_explicit;
    return NULL;
}

static void print_usage(void)
{
    static const char usage[] =
	"usage: ROGUE52 [options] [seed]\r\n"
	"  --key=value   set an option for this run only\r\n"
	"                (dashes optional, keys as in ROGUE52.OPT)\r\n"
	"  --wide        bare boolean means true; --no-wide false\r\n"
	"  --score       show the ranking board and exit\r\n"
	"                (-s, --ranking likewise; the board is\r\n"
	"                the wide/slime division in force, so\r\n"
	"                --score --wide shows the wide board)\r\n"
	"  -h, --help    this usage\r\n"
	"booleans: terse slime jump step askme passgo mono wide pane\r\n"
	"          values true/false, yes/no, on/off, t/f, 1/0\r\n"
	"strings:  name fruit file mesg color\r\n"
	"          --name=alice --mesg=MESG_J.TXT; empty value\r\n"
	"          (--name=) unsets the option for this run\r\n"
	"seed:     a number fixes the first game's seed (unscored)\r\n"
	"Command-line options override ROGUE52.OPT and are not\r\n"
	"written back to it.\r\n";
    write_all(1, usage, (int)strlen(usage));
}

static int bool_word_ok(const char *value)
{
    int len = (int)strlen(value);
    return word_eq(value, len, "true") || word_eq(value, len, "yes")
	|| word_eq(value, len, "on") || word_eq(value, len, "t")
	|| word_eq(value, len, "1") || word_eq(value, len, "false")
	|| word_eq(value, len, "no") || word_eq(value, len, "off")
	|| word_eq(value, len, "f") || word_eq(value, len, "0");
}

/* Parse and validate the command line (before the display
 * comes up, so errors reach the console).  A numeric
 * argument is the fixed seed, reported through seed_out /
 * have_seed_out.  Returns 0 to run, 1 for help (usage
 * printed), -1 for a bad argument (usage printed).  The
 * values themselves are applied by optfile_apply_cmdline()
 * after the option file has been read. */
int optfile_parse_args(int argc, char **argv,
		       unsigned long *seed_out, int *have_seed_out)
{
    int argi;

    *have_seed_out = 0;
    for (argi = 1; argi < argc; argi++) {
	const char *arg = argv[argi];
	const char *p = arg;
	const char *eq;
	int i, negate = 0;

	if (strcmp(arg, "-h") == 0 || strcmp(arg, "--help") == 0
	    || strcmp(arg, "-?") == 0 || strcmp(arg, "--?") == 0) {
	    print_usage();
	    return 1;
	}
	{
	    const char *q = p;
	    if (q[0] == '-')
		q++;
	    if (q[0] == '-')
		q++;
	    if (strcmp(arg, "-s") == 0
		|| word_eq(q, (int)strlen(q), "score")
		|| word_eq(q, (int)strlen(q), "ranking")) {
		if (*have_seed_out)
		    goto bad;	/* no game, so no seed */
		cmd_show_score = 1;
		continue;
	    }
	}
	if (p[0] >= '0' && p[0] <= '9') {
	    char *end;
	    unsigned long v = strtoul(p, &end, 10);
	    if (*end != '\0' || cmd_show_score)
		goto bad;
	    *seed_out = v;
	    *have_seed_out = 1;
	    continue;
	}
	if (p[0] == '-')
	    p++;
	if (p[0] == '-')
	    p++;
	eq = strchr(p, '=');
	/* key is p..eq (or the whole word); a no- prefix on a
	 * boolean key negates it */
	for (i = 0; i < (int)OPT_ITEM_COUNT; i++) {
	    int klen = eq ? (int)(eq - p) : (int)strlen(p);
	    if (word_eq(p, klen, opt_items[i].key))
		break;
	    if (opt_items[i].kind == OPT_BOOL && klen > 3
		&& word_eq(p, 3, "no-")
		&& word_eq(p + 3, klen - 3, opt_items[i].key)) {
		negate = 1;
		break;
	    }
	}
	if (i >= (int)OPT_ITEM_COUNT)
	    goto bad;
	if (opt_items[i].kind == OPT_BOOL) {
	    const char *value = eq ? eq + 1
		: (negate ? "false" : "true");
	    if (negate && eq)
		goto bad;
	    if (!bool_word_ok(value))
		goto bad;
	    cmd_overrides[i].present = 1;
	    strcpy(cmd_overrides[i].value, value);
	} else {
	    if (eq == NULL || negate)
		goto bad;
	    if ((int)strlen(eq + 1) >= MAXSTR)
		goto bad;
	    cmd_overrides[i].present = 1;
	    strcpy(cmd_overrides[i].value, eq + 1);
	}
	continue;
    bad:
	{
	    char msg[128];
	    strcpy(msg, "ROGUE52: bad argument: ");
	    strncat(msg, arg, sizeof(msg) - strlen(msg) - 3);
	    strcat(msg, "\r\n");
	    write_all(1, msg, (int)strlen(msg));
	}
	print_usage();
	return -1;
    }
    return 0;
}

/* Apply the parsed overrides over the option-file values,
 * remembering the option-file values so optfile_save() can
 * keep them out of the file. */
void optfile_apply_cmdline(void)
{
    int i;

    for (i = 0; i < (int)OPT_ITEM_COUNT; i++) {
	struct cmd_override *ov = &cmd_overrides[i];
	int *slot;

	if (!ov->present)
	    continue;
	if (opt_items[i].kind == OPT_BOOL) {
	    ov->opt_bool = *opt_items[i].bval;
	    apply_value(i, ov->value);
	    ov->cmd_bool = *opt_items[i].bval;
	} else {
	    slot = explicit_slot(i);
	    strcpy(ov->opt_value, opt_items[i].sval);
	    ov->opt_explicit = slot ? *slot : 0;
	    apply_value(i, ov->value);
	    strcpy(ov->cmd_value, opt_items[i].sval);
	    ov->cmd_explicit = slot ? *slot : 0;
	}
	ov->active = 1;
    }
}

/* Is the current value still the command-line one (so a
 * write-back must not persist it)?  An unset string stays
 * "unchanged" whatever default text it currently holds;
 * setting or clearing it explicitly is a change. */
static int override_unchanged(int idx)
{
    struct cmd_override *ov = &cmd_overrides[idx];
    int *slot;

    if (opt_items[idx].kind == OPT_BOOL)
	return *opt_items[idx].bval == ov->cmd_bool;
    slot = explicit_slot(idx);
    if ((slot ? *slot : 0) != ov->cmd_explicit)
	return 0;
    if (!ov->cmd_explicit)
	return 1;
    return strcmp(opt_items[idx].sval, ov->cmd_value) == 0;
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

static int optfile_save_inner(void)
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

/* Write the option file, keeping command-line overrides
 * out of it: an override the player has not changed since
 * startup is swapped back to its option-file value for the
 * duration of the write.  An override the player has
 * changed (options screen, name prompt) is a real change:
 * it is written as-is and stops being an override. */
int optfile_save(void)
{
    int i, rc;
    unsigned char swapped[OPT_ITEM_COUNT];
    char cur_value[OPT_ITEM_COUNT][MAXSTR];
    int cur_explicit[OPT_ITEM_COUNT];
    int cur_bool[OPT_ITEM_COUNT];

    memset(swapped, 0, sizeof(swapped));
    for (i = 0; i < (int)OPT_ITEM_COUNT; i++) {
	struct cmd_override *ov = &cmd_overrides[i];
	int *slot;

	if (!ov->active)
	    continue;
	if (!override_unchanged(i)) {
	    ov->active = 0;
	    continue;
	}
	swapped[i] = 1;
	if (opt_items[i].kind == OPT_BOOL) {
	    cur_bool[i] = *opt_items[i].bval;
	    *opt_items[i].bval = ov->opt_bool;
	} else {
	    slot = explicit_slot(i);
	    strcpy(cur_value[i], opt_items[i].sval);
	    cur_explicit[i] = slot ? *slot : 0;
	    strcpy(opt_items[i].sval, ov->opt_value);
	    if (slot)
		*slot = ov->opt_explicit;
	}
    }
    rc = optfile_save_inner();
    for (i = 0; i < (int)OPT_ITEM_COUNT; i++) {
	int *slot;

	if (!swapped[i])
	    continue;
	if (opt_items[i].kind == OPT_BOOL) {
	    *opt_items[i].bval = cur_bool[i];
	} else {
	    slot = explicit_slot(i);
	    strcpy(opt_items[i].sval, cur_value[i]);
	    if (slot)
		*slot = cur_explicit[i];
	}
    }
    return rc;
}
