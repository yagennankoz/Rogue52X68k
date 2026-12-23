/* Copyright (c) 1980, 1981, 1982, Michael Toy, Ken Arnold, Glenn Wichman
 * X68000 port changes Copyright (c) 2026 YagenNankoz
 * BSD 3-clause; see LICENSE. */
/*
 * This file has all the code for the option command.  I would rather
 * this command were not necessary, but it is the only way to keep the
 * wolves off of my back.
 *
 * @(#)options.c	4.12 (Berkeley) 3/2/82
 */

#include <curses.h>
#include <ctype.h>
#include "rogue.h"
#include "optfile.h"

#define	EQSTR(a, b, c)	(strncmp(a, b, c) == 0)

#define	NUM_OPTS	(sizeof optlist / sizeof (OPTION))

/*
 * description of an option and what to do with it
 */
struct optstruct {
    char	*o_name;	/* option name */
    char	*o_prompt;	/* prompt for interactive entry */
    int		*o_opt;		/* pointer to thing to set */
    int		(*o_putfunc)();	/* function to print value */
    int		(*o_getfunc)();	/* function to get value interactively */
};

typedef struct optstruct	OPTION;

int	put_bool(), get_bool(), put_str(), get_str(), get_mono();
static int edit_str();

OPTION	optlist[] = {
    {"terse",	 MESG(70),
		 (int *) &terse,	put_bool,	get_bool	},
    {"slime",	 MESG(954),
		(int *) &slime_opt,	put_bool,	get_bool	},
    {"jump",	 MESG(72),
		(int *) &jump,		put_bool,	get_bool	},
    {"step",	MESG(73),
		(int *) &slow_invent,	put_bool,	get_bool	},
    {"askme",	MESG(74),
		(int *) &askme,		put_bool,	get_bool	},
    {"passgo",	MESG(75),
		(int *) &passgo,	put_bool,	get_bool	},
    {"mono",	 MESG(875),
		(int *) &mono,		put_bool,	get_mono	},
    {"name",	 MESG(76),
		(int *) whoami,		put_str,	get_str		},
    {"fruit",	 MESG(77),
		(int *) fruit,		put_str,	get_str		},
    {"file",	 MESG(78),
		(int *) file_name,	put_str,	get_str		},
    {"mesg",	 MESG(876),
		(int *) mesg_file_name,	put_str,	get_str		},
    {"color",	 MESG(877),
		(int *) color_file_name, put_str,	get_str		},
    {"wide",	 MESG(894),
		(int *) &wide,		put_bool,	get_bool	},
    {"pane",	 MESG(960),
		(int *) &pane_opt,	put_bool,	get_bool	},
    {"panebg",	 MESG(993),
		(int *) &panebg_opt,	put_bool,	get_bool	},
    {"bgfile",	 MESG(994),
		(int *) bg_file_name, put_str,	get_str		}
};

/*
 * option:
 *	Set options from the terminal.
 *
 * A selectable-list screen covering sixteen
 * items (a-p): each row is
 * lettered, a letter toggles a boolean in place or opens a
 * string edit on the message line (msg(prompt) + edit_str on
 * stdscr: the current value is shown for editing, BS erases,
 * RETURN confirms, ESC cancels), and SPACE or ESC leaves.
 * Values are
 * yes/no.  Only lowercase letters are accepted; anything
 * else just redraws.  Persistence covers all
 * sixteen items.  Mono applies at
 * once on toggle; the message/colour definitions are reloaded
 * on every leaving (so same-name file edits apply),
 * and the option-file write-back happens on leaving if any
 * value changed.
 */
static void
opt_draw_list(errors, nerrors, full)
char errors[][MAXSTR + 32];
int nerrors;
int full;
{
    register OPTION *op;
    register int row;

    /* Only the first draw clears the window.  Later
     * draws rewrite each row in place (with clrtoeol for a
     * value that got shorter), so the plat layer's diff
     * redraw touches just the toggled row instead of
     * sweeping the whole screen on every keypress.  Rows
     * outside the list/footer are blanked only on a full
     * draw; the error area is rewritten (or blanked) every
     * time so stale error lines cannot linger. */
    if (full)
	wclear(hw);
    plat_wset_cat(hw, PLAT_CAT_LIST);
    row = 0;
    for (op = optlist; op < &optlist[NUM_OPTS]; op++, row++)
    {
	wmove(hw, row, 0);
	waddch(hw, 'a' + (op - optlist));
	waddstr(hw, ") ");
	waddstr(hw, op->o_prompt);
	if (op->o_getfunc == get_str)
	    waddstr(hw, (char *) op->o_opt);
	else
	    waddstr(hw, *(bool *) op->o_opt ? MESG(885) : MESG(886));
	wclrtoeol(hw);
    }
    plat_wset_cat(hw, PLAT_CAT_PROMPT);
    for (row = 0; row < 3; row++)
    {
	wmove(hw, NUM_OPTS + 1 + row, 0);
	if (row < nerrors)
	    waddstr(hw, errors[row]);
	wclrtoeol(hw);
    }
    wmove(hw, LINES - 1, 0);
    waddstr(hw, MESG(884));
    wclrtoeol(hw);
    wrefresh(hw);
}

/*
 * settle_file_opt:
 *	Apply the options-screen result for a file-name
 *	option: a blank value unsets it (default name back,
 *	line dropped on save), a changed value makes it
 *	explicit.
 */
static void
settle_file_opt(val, snapval, defname, set_explicit)
char *val;
char *snapval;
const char *defname;
void (*set_explicit)();
{
    register char *fp;
    int blank = TRUE;

    for (fp = val; *fp; fp++)
	if (*fp != ' ' && *fp != '\t')
	    blank = FALSE;
    if (blank) {
	set_explicit(0);
	strcpy(val, defname);
    } else if (strcmp(val, snapval) != 0)
	set_explicit(1);
}

option()
{
    register OPTION *op;
    register int key;
    struct opt_snapshot snap;
    char errors[3][MAXSTR + 32];
    int nerrors = 0;
    int name_is_default = FALSE;

    opt_snapshot_take(&snap);
    opt_draw_list(errors, 0, TRUE);
    for (;;)
    {
	key = readchar();
	if (key == ESCAPE || key == ' ')
	    break;
	if (key < 'a' || key >= 'a' + NUM_OPTS)
	    continue;
	op = &optlist[key - 'a'];
	if (op->o_getfunc == get_str)
	{
	    mpos = 0;
	    x68k_log_prompt();
	    msg(op->o_prompt);
	    edit_str((char *) op->o_opt, stdscr, TRUE);
	    mpos = 0;	/* the answered prompt must not gate
			 * the next message */
	}
	else
	{
	    *(bool *) op->o_opt = !*(bool *) op->o_opt;
	    if (op->o_getfunc == get_mono)
		plat_set_monochrome(*(bool *) op->o_opt);
	}
	opt_draw_list(errors, 0, FALSE);
    }
    /*
     * Apply definition-file changes at once: reload the
     * message / colour definitions and redraw.  The reload
     * happens on every exit from this screen, even when the
     * file names
     * are unchanged, so edits made to the files while the game
     * is running take effect.  A file that cannot be opened
     * keeps the previous definition and an error line is shown
     * below the list; if the name itself
     * was changed, the option value is also put back.  Then
     * write the options back if anything changed; a write
     * failure is shown the same way and the game continues.
     *
     * String options: editing one here makes it explicit
     * (persisted, and a definition switch never overwrites
     * it); while the fruit is not explicit, a successful
     * definition reload moves its default to the new
     * definition's MESG(2).  Clearing one (erasing the
     * whole value, or blanks only) unsets it: the value
     * returns to its default (MESG(2) for the fruit,
     * MESG(5) for the player name, so the current game
     * never runs under an empty name, and the default file
     * names for file / mesg / color) and saving removes
     * its line from the option file.  An unset player name
     * that still holds the definition default follows a
     * definition switch, like the fruit.
     */
    {
	register char *fp;
	int blank = TRUE;

	for (fp = fruit; *fp; fp++)
	    if (*fp != ' ' && *fp != '\t')
		blank = FALSE;
	if (blank) {
	    optfile_fruit_clear_explicit();
	    /* default of the definition now in force; a
	     * successful reload below replaces it with the
	     * new definition's default */
	    strcpy(fruit, MESG(2));
	} else if (strcmp(fruit, snap.fruit) != 0)
	    optfile_fruit_mark_explicit();
    }
    {
	register char *fp;
	int blank = TRUE;

	for (fp = whoami; *fp; fp++)
	    if (*fp != ' ' && *fp != '\t')
		blank = FALSE;
	if (blank) {
	    optfile_name_clear_explicit();
	    strcpy(whoami, MESG(5));
	} else if (strcmp(whoami, snap.name) != 0)
	    optfile_name_mark_explicit();
    }
    settle_file_opt(file_name, snap.file, OPTFILE_DEFAULT_SAVE,
		    optfile_file_set_explicit);
    settle_file_opt(mesg_file_name, snap.mesg, MESG_DEFAULT_FILE,
		    optfile_mesg_set_explicit);
    settle_file_opt(color_file_name, snap.color, COLOR_DEFAULT_FILE,
		    optfile_color_set_explicit);
    settle_file_opt(bg_file_name, snap.bgfile, PLAT_BG_DEFAULT_FILE,
		    optfile_bgfile_set_explicit);
    name_is_default = !optfile_name_explicit()
	&& strcmp(whoami, MESG(5)) == 0;
    if (mesg_load(mesg_file_name) < 0)
    {
	plat_format(errors[nerrors++], MAXSTR + 32, MESG(878),
		    mesg_file_name);
	if (strcmp(mesg_file_name, snap.mesg) != 0) {
	    /* put back the previous name and its explicit
	     * state together, so the value and the option
	     * file stay in step */
	    strcpy(mesg_file_name, snap.mesg);
	    optfile_mesg_set_explicit(snap.mesg_explicit);
	}
    }
    else
    {
	x68k_status_reset();	/* status line in new language */
	/* The log ring is kept across this screen: the
	 * definitions are reloaded on every exit, and
	 * clearing here would erase the history even when
	 * nothing but, say, a colour was touched.  Only a
	 * different message file (a language switch) drops
	 * the old-language log.  Same-name edits keep the
	 * lines already recorded, in their old wording. */
	if (strcmp(mesg_file_name, snap.mesg) != 0)
	    x68k_log_clear();
	if (!optfile_fruit_explicit())
	    strcpy(fruit, MESG(2));
	if (name_is_default)
	    strcpy(whoami, MESG(5));
    }
    if (color_load(color_file_name) < 0)
    {
	plat_format(errors[nerrors++], MAXSTR + 32, MESG(878),
		    color_file_name);
	if (strcmp(color_file_name, snap.color) != 0) {
	    strcpy(color_file_name, snap.color);
	    optfile_color_set_explicit(snap.color_explicit);
	}
    }
    if (opt_snapshot_changed(&snap) && optfile_save() < 0)
	plat_format(errors[nerrors++], MAXSTR + 32, MESG(879),
		    OPTFILE_NAME);
    if (nerrors)
    {
	opt_draw_list(errors, nerrors, FALSE);
	mvwaddstr(hw, LINES - 1, 0, MESG(79));
	wclrtoeol(hw);
	wrefresh(hw);
	wait_for(' ');
    }
    /* wide or slime changed away from the current game's
     * mode.  The options are already persisted above; ask
     * whether to restart at once (one question even if
     * both changed).  Yes abandons the current game
     * unscored and starts a new game in the new mode
     * (through the name prompt, name default kept).  No
     * (or ESC) keeps playing in the old mode; the new
     * mode applies from the next game (main loop applies
     * the options at every new-game boundary, and monster
     * creation follows the current game's slime_mode, not
     * the option, so nothing changes mid-game).  Toggling
     * back to the current mode asks nothing. */
    if ((wide != 0) != (wide_mode != 0) ||
	(slime_opt != 0) != (slime_mode != 0))
    {
	int key;
	opt_draw_list(errors, 0, FALSE);
	plat_wset_cat(hw, PLAT_CAT_PROMPT);
	mvwaddstr(hw, LINES - 2, 0, MESG(895));
	wclrtoeol(hw);
	wrefresh(hw);
	for (;;)
	{
	    key = readchar();
	    if (key == 'y' || key == 'Y')
	    {
		x68k_restart = TRUE;
		x68k_game_over();	/* longjmp to main loop */
	    }
	    if (key == 'n' || key == 'N' || key == ESCAPE)
		break;
	}
    }
    /* pane is display only: apply it at once on leaving
     * (no restart question; wide games ignore it).  The
     * geometry switch clears the screen, so force a full
     * redraw of the game screen behind this list. */
    if (!wide_mode &&
	(pane_opt != 0) != (plat_pane_active() != 0))
    {
	plat_set_geometry(pane_opt ? PLAT_GEOM_PANE
				   : PLAT_GEOM_NORMAL);
	x68k_status_reset();
	status();
    }
    /* Background auto-load / file name apply at once too,
     * in every geometry.  A missing or malformed image
     * leaves no background; say so, since the failure is
     * otherwise silent (the file is looked up in the
     * current directory, like the definition files). */
    if (plat_bg_configure(panebg_opt, bg_file_name) < 0 &&
	!nerrors)
    {
	plat_format(errors[0], MAXSTR + 32, MESG(878),
		    bg_file_name);
	opt_draw_list(errors, 1, FALSE);
	mvwaddstr(hw, LINES - 1, 0, MESG(79));
	wclrtoeol(hw);
	wrefresh(hw);
	wait_for(' ');
    }
    clearok(curscr, TRUE);
    x68k_log_discard();
    msg("");    /* erase any string-edit prompt left on row 0 */
    after = FALSE;
}

/*
 * put_bool
 *	Put out a boolean
 */
put_bool(b)
bool	*b;
{
    waddstr(hw, *b ? MESG(80) : MESG(81));
}

/*
 * put_str:
 *	Put out a string
 */
put_str(str)
char *str;
{
    waddstr(hw, str);
}

/*
 * get_bool:
 *	Allow changing a boolean option and print it out
 */
get_bool(bp, win)
bool *bp;
WINDOW *win;
{
    register int oy, ox;
    register bool op_bad;

    op_bad = TRUE;
    getyx(win, oy, ox);
    waddstr(win, *bp ? MESG(82) : MESG(83));
    wclrtoeol(win);	/* "True" over "False" would leave an 'e' */
    while (op_bad)
    {
	wmove(win, oy, ox);
	wrefresh(win);
	switch (readchar())
	{
	    case 't':
	    case 'T':
		*bp = TRUE;
		op_bad = FALSE;
		break;
	    case 'f':
	    case 'F':
		*bp = FALSE;
		op_bad = FALSE;
		break;
	    case '\n':
	    case '\r':
		op_bad = FALSE;
		break;
	    case '\033':
	    case '\007':
		return QUIT;
	    case '-':
		return MINUS;
	    default:
		mvwaddstr(win, oy, ox + 10, MESG(84));
	}
    }
    wmove(win, oy, ox);
    waddstr(win, *bp ? MESG(85) : MESG(86));
    wclrtoeol(win);
    waddch(win, '\n');
    return NORM;
}

/*
 * get_mono:
 *	Get the monochrome option and apply it at once, so the
 *	options screen itself (and the game behind it) switches
 *	between the colour definition and white-on-black
 *	immediately.  The value is saved in ROGUE52.OPT.
 */
int get_mono(bp, win)
bool *bp;
WINDOW *win;
{
    register int retval;

    retval = get_bool(bp, win);
    if (retval == NORM)
	plat_set_monochrome(*bp);
    return retval;
}

/*
 * Line editing for string input, shared by get_str() (name
 * prompt, naming prompts, wizard number input: starts empty,
 * the prompt already shows any default) and edit_str()
 * (options screen: starts from the current value).
 *
 * Keys: printable ASCII and space insert at the cursor;
 * cursor left/right move by one character (a Shift_JIS pair
 * counts as one); BS erases left of the cursor; DEL
 * erases at the cursor; HOME/Ctrl-A and Ctrl-E
 * go to the start/end; Ctrl-U clears the whole line;
 * RETURN confirms; ESC cancels.  A vertical caret bar is
 * overlaid on the boundary between the characters at the
 * insertion point (plat_caret_show), so the cursor
 * position is visible even in mid-string and the string
 * itself does not shift.  Typed input is printable ASCII,
 * space, halfwidth kana, and full-width Shift_JIS pairs
 * (delivered byte by byte through DOS console while a
 * FEP or the keyboard's full-width mode is active; see
 * plat_key_queue_wait).  A pair is inserted atomically and
 * only if both bytes fit the MAXINP byte cap, so the
 * buffer never holds half a character.  A prefilled
 * Shift_JIS value likewise survives partial edits because
 * the buffer is copied verbatim and cursor/BS/DEL move by
 * whole characters.
 */
#define MAXINP	50	/* max string to read from terminal or environment */

static int
sjis_lead(c)
register int c;
{
    return (c >= 0x81 && c <= 0x9f) || (c >= 0xe0 && c <= 0xfc);
}

/* byte length of the character at buf[i] (i < len) */
static int
char_len(buf, i, len)
register char *buf;
register int i, len;
{
    if (sjis_lead((unsigned char) buf[i]) && i + 1 < len)
	return 2;
    return 1;
}

/* display columns of buf[0..n) (Shift_JIS pair = 2) */
static int
disp_width(buf, n)
register char *buf;
register int n;
{
    register int i = 0, w = 0;

    while (i < n)
    {
	register int cl = char_len(buf, i, n);

	w += cl;
	i += cl;
    }
    return w;
}

/*
 * edit_line:
 *	Edit buf (initial content, cursor at the end) at the
 *	window cursor position.  Returns NORM on RETURN, QUIT
 *	on ESC, MINUS on a leading '-' when minus_ok.
 *	buf holds the edited text either way; the caller
 *	decides whether to keep it.  *killedp (if non-NULL)
 *	is set when Ctrl-U was used.
 */
static int
edit_line(buf, win, minus_ok, killedp)
register char *buf;
WINDOW *win;
int minus_ok, *killedp;
{
    register int c, oy, ox;
    register int len, cur;

    getyx(win, oy, ox);
    len = strlen(buf);
    if (len > MAXINP)
    {
	len = MAXINP;
	buf[len] = '\0';
	/* do not leave half of a Shift_JIS pair at the cut */
	if (len > 0 && disp_width(buf, len) > len)
	    buf[--len] = '\0';
    }
    cur = len;
    if (killedp != NULL)
	*killedp = FALSE;
    x68k_text_input(TRUE);
    for (;;)
    {
	{
	    register int cx = ox + disp_width(buf, cur);

	    wmove(win, oy, ox);
	    waddstr(win, buf);
	    wclrtoeol(win);
	    wmove(win, oy, cx);
	    wrefresh(win);
	    /* caret bar on the character boundary at the
	     * insertion point; the string does not shift */
	    plat_caret_show(win, oy, cx);
	    /* park the console cursor on the insertion point
	     * too: a FEP echoes its unconfirmed string there,
	     * and the game never moves that cursor itself, so
	     * without this the preedit is drawn over the
	     * start of the prompt (the home position) */
	    plat_text_cursor(win, oy, cx);
	}
	c = readchar();
	plat_caret_hide();
	/* the FEP may have drawn its preedit / conversion
	 * display over this row (and the next, if it wrapped)
	 * outside the cell buffers; force both rows to be
	 * repainted so no residue survives the redraw, on
	 * the confirm/cancel paths as well as the next
	 * editing iteration */
	plat_invalidate_rows(oy, oy + 1);
	if (c == '\n' || c == '\r')
	{
	    x68k_text_input(FALSE);
	    return NORM;
	}
	if (c == '\033')
	{
	    x68k_text_input(FALSE);
	    return QUIT;
	}
	if (c == -1)
	    continue;
	if (c == X68K_KEY_LEFT)
	{
	    if (cur > 0)
	    {
		register int i = 0, last = 0;

		while (i < cur)
		{
		    last = i;
		    i += char_len(buf, i, len);
		}
		cur = last;
	    }
	    continue;
	}
	if (c == X68K_KEY_RIGHT)
	{
	    if (cur < len)
		cur += char_len(buf, cur, len);
	    continue;
	}
	if (c == CTRL('A') || c == X68K_KEY_HOME)
	{
	    cur = 0;
	    continue;
	}
	if (c == CTRL('E') || c == X68K_KEY_END)
	{
	    cur = len;
	    continue;
	}
	if (c == '\b')		/* erase left of the cursor */
	{
	    if (cur > 0)
	    {
		register int i = 0, last = 0, cl;

		while (i < cur)
		{
		    last = i;
		    i += char_len(buf, i, len);
		}
		cl = cur - last;
		memmove(buf + last, buf + cur, len - cur + 1);
		len -= cl;
		cur = last;
	    }
	    continue;
	}
	if (c == X68K_KEY_DEL || c == 0x7f)
	{			/* erase at the cursor */
	    if (cur < len)
	    {
		register int cl = char_len(buf, cur, len);

		memmove(buf + cur, buf + cur + cl, len - cur - cl + 1);
		len -= cl;
	    }
	    continue;
	}
	if (c == CTRL('U'))	/* kill the whole line */
	{
	    len = cur = 0;
	    buf[0] = '\0';
	    if (killedp != NULL)
		*killedp = TRUE;
	    continue;
	}
	if (len == 0 && c == '-' && minus_ok)
	{
	    x68k_text_input(FALSE);
	    return MINUS;
	}
	if (len == 0 && c == '~')
	{
	    register int hl = strlen(home);

	    if (hl > MAXINP)
		hl = MAXINP;
	    memcpy(buf, home, hl);
	    buf[hl] = '\0';
	    len = cur = hl;
	    continue;
	}
	if (sjis_lead(c))
	{
	    /* full-width character: the trail byte is the
	     * next queue byte; insert the pair atomically */
	    int c2 = readchar();

	    if (len + 2 > MAXINP ||
		!((c2 >= 0x40 && c2 <= 0x7e) ||
		  (c2 >= 0x80 && c2 <= 0xfc)))
		addch(CTRL('G'));
	    else
	    {
		memmove(buf + cur + 2, buf + cur, len - cur + 1);
		buf[cur++] = c;
		buf[cur++] = c2;
		len += 2;
	    }
	}
	else if (len >= MAXINP ||
		 !(isprint(c) || c == ' ' ||
		   (c >= 0xa1 && c <= 0xdf)))	/* halfwidth kana */
	    addch(CTRL('G'));
	else
	{
	    memmove(buf + cur + 1, buf + cur, len - cur + 1);
	    buf[cur++] = c;
	    len++;
	}
    }
}

/*
 * get_str:
 *	Read a string (name prompt, naming prompts).  Starts
 *	empty: the prompt shows any default, and confirming
 *	an empty line keeps the old value, as before.  The
 *	typed text can be edited with the cursor keys.
 */
get_str(opt, win)
register char *opt;
WINDOW *win;
{
    register int oy, ox, retval;
    int killed;
    char buf[MAXSTR];

    getyx(win, oy, ox);
    wrefresh(win);
    buf[0] = '\0';
    retval = edit_line(buf, win, win != stdscr, &killed);
    if (buf[0] != '\0')	/* only change if something was typed */
	strucpy(opt, buf, strlen(buf));
    else if (killed && opt == fruit && retval == NORM)
	opt[0] = '\0';	/* Ctrl-U then RETURN clears the fruit
			 * name; option() turns that into unset
			 * (kept for safety: the options screen
			 * itself uses edit_str()) */
    wmove(win, oy, ox);
    waddstr(win, opt);
    wclrtoeol(win);
    waddch(win, '\n');
    wrefresh(win);
    if (win == stdscr)
	mpos += strlen(buf);
    return retval;
}

/*
 * edit_str:
 *	Edit a string option on the options screen, starting
 *	from its current value.  Erasing everything and
 *	confirming yields the empty string only when
 *	allow_empty (all six string options, where empty
 *	means unset and option() puts the default back);
 *	otherwise an empty or all-blank result keeps the old
 *	value.  ESC cancels and keeps the old value.
 */
static int
edit_str(opt, win, allow_empty)
register char *opt;
WINDOW *win;
int allow_empty;
{
    register int oy, ox, retval;
    char buf[MAXSTR];

    getyx(win, oy, ox);
    plat_strlcpy(buf, sizeof(buf), opt);
    retval = edit_line(buf, win, FALSE, NULL);
    if (retval == NORM
	&& (allow_empty || buf[strspn(buf, " \t")] != '\0'))
	strcpy(opt, buf);
    wmove(win, oy, ox);
    waddstr(win, opt);
    wclrtoeol(win);
    waddch(win, '\n');
    wrefresh(win);
    return retval;
}

#ifdef WIZARD
/*
 * get_num:
 *	Get a numeric option
 */
get_num(opt, win)
short *opt;
WINDOW *win;
{
    register int i;
    register long v;
    char buf[MAXSTR];

    if ((i = get_str(buf, win)) == NORM)
    {
	/* Clamp to the short range instead of
	 * atoi() overflow on a long digit string (the only
	 * caller is wizard create_obj's gold amount). */
	v = strtol(buf, (char **) NULL, 10);
	if (v > 32767)
	    v = 32767;
	else if (v < -32768)
	    v = -32768;
	*opt = (short) v;
    }
    return i;
}
#endif

/*
 * parse_opts:
 *	Parse options from string, usually taken from the environment.
 *	The string is a series of comma seperated values, with booleans
 *	being stated as "name" (true) or "noname" (false), and strings
 *	being "name=....", with the string being defined up to a comma
 *	or the end of the entire option string.
 */
parse_opts(str)
register char *str;
{
    register char *sp;
    register OPTION *op;
    register int len;

    while (*str)
    {
	/*
	 * Get option name
	 */
	for (sp = str; isalpha(*sp); sp++)
	    continue;
	len = sp - str;
	/*
	 * Look it up and deal with it
	 */
	for (op = optlist; op < &optlist[NUM_OPTS]; op++)
	    if (EQSTR(str, op->o_name, len))
	    {
		if (op->o_putfunc == put_bool)	/* if option is a boolean */
		    *(bool *)op->o_opt = TRUE;
		else				/* string option */
		{
		    register char *start;
		    /*
		     * Skip to start of string value
		     */
		    for (str = sp + 1; *str == '='; str++)
			continue;
		    if (*str == '~')
		    {
			strcpy((char *) op->o_opt, home);
			start = (char *) op->o_opt + strlen(home);
			while (*++str == '/')
			    continue;
		    }
		    else
			start = (char *) op->o_opt;
		    /*
		     * Skip to end of string value
		     */
		    for (sp = str + 1; *sp && *sp != ','; sp++)
			continue;
		    strucpy(start, str, sp - str);
		}
		break;
	    }
	    /*
	     * check for "noname" for booleans
	     */
	    else if (op->o_putfunc == put_bool
	      && EQSTR(str, "no", 2) && EQSTR(str + 2, op->o_name, len - 2))
	    {
		*(bool *)op->o_opt = FALSE;
		break;
	    }

	/*
	 * skip to start of next option name
	 */
	while (*sp && !isalpha(*sp))
	    sp++;
	str = sp;
    }
}

/*
 * strucpy:
 *	Copy string using unctrl for things
 */
strucpy(s1, s2, len)
register char *s1, *s2;
register int len;
{
    if (len > MAXINP)
	len = MAXINP;
    while (len--)
    {
	/* bytes >= 0x80 are Shift_JIS / halfwidth kana and
	 * pass through; isprint() on a signed char would
	 * drop most of them */
	unsigned char uc = (unsigned char) *s2;
	if (uc >= 0x80 || isprint(uc) || uc == ' ')
	    *s1++ = *s2;
	s2++;
    }
    *s1 = '\0';
}
