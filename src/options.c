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

OPTION	optlist[] = {
    {"terse",	 MESG(70),
		 (int *) &terse,	put_bool,	get_bool	},
    {"flush",	 MESG(71),
		(int *) &fight_flush,	put_bool,	get_bool	},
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
		(int *) &wide,		put_bool,	get_bool	}
};

/*
 * option:
 *	Set options from the terminal.
 *
 * A selectable-list screen covering thirteen
 * items (a-m): each row is
 * lettered, a letter toggles a boolean in place or opens a
 * string edit on the message line (msg(prompt) + get_str on
 * stdscr, empty input leaves the value, ESC mid-edit keeps
 * what was typed), and SPACE or ESC leaves.  Values are
 * yes/no.  Only lowercase letters are accepted; anything
 * else just redraws.  Persistence covers all
 * thirteen items.  Mono applies at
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

option()
{
    register OPTION *op;
    register int key;
    struct opt_snapshot snap;
    char errors[3][MAXSTR + 32];
    int nerrors = 0;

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
	    msg(op->o_prompt);
	    get_str((char *) op->o_opt, stdscr);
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
     */
    if (mesg_load(mesg_file_name) < 0)
    {
	sprintf(errors[nerrors++], MESG(878), mesg_file_name);
	if (strcmp(mesg_file_name, snap.mesg) != 0)
	    strcpy(mesg_file_name, snap.mesg);
    }
    else
	x68k_status_reset();	/* status line in new language */
    if (color_load(color_file_name) < 0)
    {
	sprintf(errors[nerrors++], MESG(878), color_file_name);
	if (strcmp(color_file_name, snap.color) != 0)
	    strcpy(color_file_name, snap.color);
    }
    if (opt_snapshot_changed(&snap) && optfile_save() < 0)
	sprintf(errors[nerrors++], MESG(879), OPTFILE_NAME);
    if (nerrors)
    {
	opt_draw_list(errors, nerrors, FALSE);
	mvwaddstr(hw, LINES - 1, 0, MESG(79));
	wclrtoeol(hw);
	wrefresh(hw);
	wait_for(' ');
    }
    /* wide changed away from the current game's
     * mode.  The option is already persisted above; ask
     * whether to restart at once.  Yes
     * abandons the current game unscored and starts a new
     * game in the new mode (through the name prompt, name
     * default kept).  No keeps playing in the old mode;
     * the new mode applies from the next game (main loop
     * applies the option at every new-game boundary).
     * Toggling back to the current mode asks nothing. */
    if ((wide != 0) != (wide_mode != 0))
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
    clearok(curscr, TRUE);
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
 * get_str:
 *	Set a string option
 */
#define MAXINP	50	/* max string to read from terminal or environment */

get_str(opt, win)
register char *opt;
WINDOW *win;
{
    register char *sp;
    register int c, oy, ox;
    char buf[MAXSTR];

    getyx(win, oy, ox);
    wrefresh(win);
    x68k_text_input(TRUE);
    /*
     * loop reading in the string, and put it in a temporary buffer
     */
    for (sp = buf; (c = readchar()) != '\n' && c != '\r' && c != '\033';
	wclrtoeol(win), wrefresh(win))
    {
	if (c == -1)
	    continue;
	else if (c == '\b' || c == 0x7f)	/* process erase character */
	{
	    if (sp > buf)
	    {
		register int i;

		sp--;
		for (i = strlen(unctrl(*sp)); i; i--)
		    waddch(win, '\b');
	    }
	    continue;
	}
	else if (c == CTRL('U'))	/* process kill character */
	{
	    sp = buf;
	    wmove(win, oy, ox);
	    continue;
	}
	else if (sp == buf)
	{
	    if (c == '-' && win != stdscr)
		break;
	    else if (c == '~')
	    {
		strcpy(buf, home);
		waddstr(win, home);
		sp += strlen(home);
		continue;
	    }
	}
	if (sp >= &buf[MAXINP] || !(isprint(c) || c == ' '))
	    addch(CTRL('G'));
	else
	{
	    *sp++ = c;
	    waddstr(win, unctrl(c));
	}
    }
    *sp = '\0';
    x68k_text_input(FALSE);
    if (sp > buf)	/* only change option if something has been typed */
	strucpy(opt, buf, strlen(buf));
    wmove(win, oy, ox);
    waddstr(win, opt);
    waddch(win, '\n');
    wrefresh(win);
    if (win == stdscr)
	mpos += sp - buf;
    if (c == '-')
	return MINUS;
    else if (c == '\033' || c == '\007')
	return QUIT;
    else
	return NORM;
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
	if (isprint(*s2) || *s2 == ' ')
	    *s1++ = *s2;
	s2++;
    }
    *s1 = '\0';
}
