/* Copyright (c) 1980, 1981, 1982, Michael Toy, Ken Arnold, Glenn Wichman
 * X68000 port changes Copyright (c) 2026 YagenNankoz
 * BSD 3-clause; see LICENSE. */
/*
 * Various input/output functions
 *
 * @(#)io.c	4.13 (Berkeley) 2/25/82
 *
 * X68000 port: msg/addmsg are stdarg and format through the plat
 * layer's small formatter (no printf family in the game body).
 * readchar() translates raw X68000 key events (scan code + code +
 * modifiers, BITSNS held-state) into Rogue command characters:
 *   - cursor keys and tenkey are directions (tenkey 5/0 = rest),
 *     distinguished from the main keyboard by scan code, so tenkey
 *     digits never fall into the count prefix;
 *   - Shift+direction = naive run (uppercase), Ctrl+direction =
 *     careful run ('f' prefix), for letter keys, cursor keys
 *     and tenkey alike (wizard Ctrl-H/N/U keep their
 *     wizard meaning while wizard mode is on, and Ctrl-L is
 *     the careful run east with DEL as redraw);
 *   - held movement/rest keys repeat after a delay
 *     (OS repeat delay / interval), and Shift and Ctrl
 *     runs re-fire while held;
 *   - during a run/count, a different key cancels it and is
 *     consumed, checked by x68k_run_cancel().
 */

#include <curses.h>
#include <ctype.h>
#include <stdarg.h>
#include "rogue.h"

/*
 * msg:
 *	Display a message at the top of the screen.
 */
/* Message accumulation cap: 79 columns (MSGSIZE 80).
 * A longer accumulated message is truncated, never wrapped
 * onto the map row below; mpos therefore stays within the
 * message row, and --More-- is appended at mpos.  (Byte
 * length equals
 * column count here: ASCII is 1 byte/1 column, Shift_JIS
 * is 2 bytes/2 columns.) */
/* Buffer holds a wide message; the effective cap
 * is COLS-1 (79 normal, 95 wide). */
#define MSGSIZE 97
static char msgbuf[MSGSIZE];
static int newpos = 0;

static void doadd(const char *fmt, va_list ap)
{
    /* cap is buffer size (columns + NUL).  Normal keeps
     * the 79-column cap; wide allows 87 so that
     * --More-- still fits on the 96-column row instead of
     * wrapping onto the map. */
    int cap = wide_mode ? COLS - 8 : COLS;
    if (cap > MSGSIZE)
	cap = MSGSIZE;
    if (newpos >= cap)
	newpos = cap - 1;
    plat_vformat(&msgbuf[newpos], cap - newpos, fmt, ap);
    newpos = strlen(msgbuf);
}

int msg(const char *fmt, ...)
{
    va_list ap;

    if (*fmt == '\0')
    {
	move(0, 0);
	clrtoeol();
	mpos = 0;
	return 0;
    }
    va_start(ap, fmt);
    doadd(fmt, ap);
    va_end(ap);
    endmsg();
    return 0;
}

int addmsg(const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    doadd(fmt, ap);
    va_end(ap);
    return 0;
}

/* sprintf() replacement routed here by rogue.h; returns the buffer
 * like the 4BSD sprintf the original code was written against. */
char *plat_sprintf(char *buf, const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    plat_vformat(buf, 256, fmt, ap);
    va_end(ap);
    return buf;
}

/*
 * more_ack: the --More-- acknowledgement discipline:
 *   - a key already held (or tapped into the queue) when
 *     the wait starts never acknowledges: the queue is
 *     flushed and the held state is taken as the edge
 *     baseline, so only a fresh press counts.  The wait
 *     does NOT wait for held keys to be released: a held
 *     attack key (or a key state stuck down) must not
 *     block a fresh acknowledgement press indefinitely;
 *   - during a grace of about 0.39s only SPACE
 *     acknowledges immediately; a fresh press of any
 *     other key during the grace is remembered and
 *     acknowledges when the grace ends, so the press is
 *     not lost and no second press is needed;
 *   - after the grace any fresh press acknowledges;
 *   - the wait stops a run in progress; `count' is not
 *     cleared, so a counted command resumes after the
 *     acknowledgement.
 * The acknowledging press is consumed here and cannot
 * leak into the following prompt: input is event-based,
 * the held-key repeat state is reset, and merely holding
 * the key generates no further event.
 * endmsg's --More-- uses this with any key; the
 * wait_for(' ') sites (inventory pages, score board,
 * tombstone) use the same flush + queued-press
 * acceptance but keep the SPACE-only rule.
 */
static int last_scan = -1;   /* defined with key translation below */
static int pending_char = -1;
#define MORE_GRACE_CS 39    /* ~0.39s grace period */

/* Flush queued taps/typeahead and take the current held
 * state as the edge baseline: keys already held generate
 * no press edge and never acknowledge, while a fresh
 * press of any other key is seen even if some key stays
 * held (or stuck) down. */
static void more_flush(void)
{
    plat_key_flush();
}

static void more_ack(void)
{
    long deadline;
    struct plat_key key;
    int fresh;

    running = FALSE;
    last_scan = -1;
    pending_char = -1;
    fresh = FALSE;
    more_flush();               /* held keys never ack */
    /* Also accept a fresh queued press with no BITSNS
     * down-edge: if a key-off was missed the level bit
     * stays set and a re-press makes no edge, but the
     * queued release/press events still arrive. */
    plat_key_ack_mode(TRUE);
    deadline = plat_ticks() + MORE_GRACE_CS;
    while (plat_ticks() < deadline) {
	if (plat_key_poll(&key) && key.scan < 0x80 &&
	    key.scan != PLAT_SCAN_SHIFT &&
	    key.scan != PLAT_SCAN_CTRL) {
	    if (key.code == ' ')
		goto done;      /* SPACE within the grace */
	    fresh = TRUE;       /* remembered, ack at grace end */
	}
    }
    if (!fresh) {
	for (;;) {
	    plat_key_wait(&key);/* one fresh press, any key */
	    if (key.scan < 0x80)
		break;
	}
    }
done:
    plat_key_ack_mode(FALSE);
    last_scan = -1;
    pending_char = -1;
}

/*
 * endmsg:
 *	Display a new msg (giving him a chance to see the previous one
 *	if it is up there with the --More--)
 */
endmsg()
{
    if (save_msg)
    {
	strncpy(huh, msgbuf, 127);
	huh[127] = '\0';
    }
    if (mpos)
    {
	look(FALSE);
	move(0, mpos);
	plat_wset_cat(stdscr, PLAT_CAT_PROMPT);
	addstr(MESG(63));
	refresh();
	more_ack();
    }
    if (islower((unsigned char)msgbuf[0]) && msgbuf[1] != ')')
	msgbuf[0] = toupper((unsigned char)msgbuf[0]);
    plat_wset_cat(stdscr, PLAT_CAT_MSG);
    mvaddstr(0, 0, msgbuf);
    clrtoeol();
    mpos = newpos;
    newpos = 0;
    refresh();
}

/*
 * step_ok:
 *	Returns true if it is ok to step on ch
 */
step_ok(ch)
{
    switch (ch)
    {
	case ' ':
	case '|':
	case '-':
	    return FALSE;
	default:
	    return (!isalpha((unsigned char)ch));
    }
}

/* ---------------- key translation ---------------- */

/* pending_char: second half of Ctrl+dir ('f' + dir) */
static int text_input;		/* get_str(): tenkey digits are digits */
static int dir_input;		/* get_dir()/f-prefix: no 'f' synthesis */
/* last_scan: held-key repeat state.  last_pending is the
 * direction half of a Ctrl+direction careful run ('f' +
 * direction), re-issued with each repeat. */
static int last_char;
static int last_pending = -1;
static long repeat_at;		/* plat_ticks() of next repeat */

/* String editing switches readchar() to DOS console
 * input (see plat_key_queue_wait): the path a FEP sits
 * on, so Ctrl+XF1 starts it and full-width Shift_JIS
 * input arrives there.  The function-key row is also
 * restored for the edit so the FEP conversion line is
 * visible.  Entering and leaving flush the queue and
 * resynchronise the polling state, so queued keys never
 * leak into gameplay and gameplay keys never leak into
 * the editor. */
void x68k_text_input(int on)
{
    if (on == text_input)
	return;
    text_input = on;
    last_scan = -1;
    if (on) {
	plat_fep_mode(TRUE);
	plat_key_settle();
    } else {
	plat_key_flush();
	plat_fep_mode(FALSE);
    }
}
void x68k_dir_input(int on) { dir_input = on; }
void x68k_input_reset(void)
{
    pending_char = -1;
    text_input = dir_input = 0;
    last_scan = -1;
    plat_key_flush();
}

static int dir_for_scan(int scan)
{
    switch (scan)
    {
    case PLAT_SCAN_LEFT: case PLAT_SCAN_KP_4: return 'h';
    case PLAT_SCAN_DOWN: case PLAT_SCAN_KP_2: return 'j';
    case PLAT_SCAN_UP:   case PLAT_SCAN_KP_8: return 'k';
    case PLAT_SCAN_RIGHT: case PLAT_SCAN_KP_6: return 'l';
    case PLAT_SCAN_KP_7: return 'y';
    case PLAT_SCAN_KP_9: return 'u';
    case PLAT_SCAN_KP_1: return 'b';
    case PLAT_SCAN_KP_3: return 'n';
    case PLAT_SCAN_KP_5: return '.';
    default: return 0;
    }
}

static int is_repeatable(int ch)
{
    /* Shift runs (uppercase) repeat too, so a
     * held Shift+direction re-fires the run
     * after it stops (doorway, monster, ...). */
    return ch == '.' || ch == 'h' || ch == 'j' || ch == 'k' ||
	   ch == 'l' || ch == 'y' || ch == 'u' || ch == 'b' || ch == 'n' ||
	   ch == 'H' || ch == 'J' || ch == 'K' || ch == 'L' ||
	   ch == 'Y' || ch == 'U' || ch == 'B' || ch == 'N';
}

/* Ctrl+letter direction (careful run): the letter keys
 * hjklyubn by scan code, so BS/TAB/ENTER are not mistaken for
 * Ctrl-H/I/M.  The control code itself also identifies the
 * combination if the modifier sample was taken after Ctrl was
 * released. */
static int ctrl_dir_letter(struct plat_key *key)
{
    int letter;

    switch (key->scan)
    {
    case 0x16: letter = 'y'; break;
    case 0x17: letter = 'u'; break;
    case 0x23: letter = 'h'; break;
    case 0x24: letter = 'j'; break;
    case 0x25: letter = 'k'; break;
    case 0x26: letter = 'l'; break;
    case 0x2e: letter = 'b'; break;
    case 0x2f: letter = 'n'; break;
    default: return 0;
    }
    if (!(key->mods & PLAT_MOD_CTRL) &&
	key->code != letter - 'a' + 1)
	return 0;
    return letter;
}

/* Translate one raw key event; returns command char or -1 to skip. */
static int translate(struct plat_key *key)
{
    int dir;

    if (key->scan >= 0x80)
	return -1;		/* key release */
    if (key->scan == PLAT_SCAN_SHIFT || key->scan == PLAT_SCAN_CTRL)
	return -1;		/* modifier only */
    if (text_input)
    {
	if (key->scan == PLAT_SCAN_KP_ENTER)
	    return '\n';
	/* cursor / DEL keys have no character code; give the
	 * line editor internal codes (scan-based, so DEL is
	 * distinct from BS even if both report 0x7f) */
	if (key->scan == PLAT_SCAN_LEFT)
	    return X68K_KEY_LEFT;
	if (key->scan == PLAT_SCAN_RIGHT)
	    return X68K_KEY_RIGHT;
	if (key->scan == PLAT_SCAN_DEL)
	    return X68K_KEY_DEL;
	if (key->scan == PLAT_SCAN_HOME)
	    return X68K_KEY_HOME;
	if (key->scan == PLAT_SCAN_KP_CLR)
	    return X68K_KEY_END;
	/* DOS console delivers a character stream with no
	 * scan codes: cursor keys arrive as control codes
	 * (left ^S, right ^D, up ^E, down ^X) and DEL as
	 * ^G.  Map them back to the editor keys; ^G can no
	 * longer cancel (ESC does), and CLR arrives as its
	 * KEY.SYS string, so end-of-line is Ctrl-E only. */
	if (key->scan == 0)
	{
	    if (key->code == 0x13)
		return X68K_KEY_LEFT;
	    if (key->code == 0x04)
		return X68K_KEY_RIGHT;
	    if (key->code == 0x07)
		return X68K_KEY_DEL;
	    if (key->code == 0x05 || key->code == 0x18)
		return -1;	/* up/down: not editor keys */
	}
	return key->code ? key->code : -1;
    }
    if (key->scan == PLAT_SCAN_F10)
	return X68K_KEY_F10;	/* wizard toggle */
    dir = dir_for_scan(key->scan);
    if (dir)
    {
	if ((key->mods & PLAT_MOD_CTRL) && dir != '.')
	{
	    if (dir_input == X68K_DIR_GETDIR)
		return dir - 'a' + 1;	/* re-prompt */
	    if (dir_input == X68K_DIR_FPREFIX)
		return dir;
	    pending_char = dir;	/* careful run: 'f' then direction */
	    return 'f';
	}
	if ((key->mods & PLAT_MOD_SHIFT) && dir != '.')
	    return toupper(dir);	/* naive run */
	return dir;
    }
    if ((dir = ctrl_dir_letter(key)) != 0)
    {
	if (dir_input == X68K_DIR_GETDIR)
	    return key->code;	/* re-prompt */
	if (dir_input == X68K_DIR_FPREFIX)
	    return dir;
#ifdef WIZARD
	if (wizard && (dir == 'h' || dir == 'n' || dir == 'u'))
	    return key->code;	/* wizard Ctrl-H/N/U win in wizard mode */
#endif
	pending_char = dir;	/* careful run: 'f' then direction */
	return 'f';
    }
    /* Shift+direction letter: normally the code already
     * arrives uppercase, but if it arrives lowercase with
     * the Shift level set, it is still a naive run. */
    if ((key->mods & PLAT_MOD_SHIFT) && key->code &&
	strchr("hjklyubn", key->code) != NULL)
	return toupper(key->code);
    switch (key->scan)
    {
    case PLAT_SCAN_KP_ENTER: return '\n';
    case PLAT_SCAN_KP_ADD: return '+';
    case PLAT_SCAN_KP_SUB: return '-';
    case PLAT_SCAN_KP_MUL: return '*';
    case PLAT_SCAN_KP_DIV: return '/';
    case PLAT_SCAN_KP_DOT: return '.';
    case PLAT_SCAN_KP_COMMA: return ',';
    case PLAT_SCAN_KP_EQU: return '=';
    case PLAT_SCAN_KP_CLR: return ESCAPE;
    }
    return key->code ? key->code : -1;
}

/*
 * readchar:
 *	Return the next command character, translating cursor/tenkey/
 *	modifier combinations and synthesising held-key repeats for
 *	movement and rest, at the OS key-repeat delay and
 * interval (SWITCH.X settings, via plat_repeat_*_cs()).
 */
int readchar(void)
{
    struct plat_key key;
    int ch;

    if (pending_char >= 0)
    {
	ch = pending_char;
	pending_char = -1;
	return ch;
    }
    if (text_input)
    {
	/* DOS console input while editing a string: FEP /
	 * full-width Shift_JIS bytes arrive here, one byte
	 * per event; held-key repeat comes from the ROM
	 * queue itself, so no repeat synthesis here */
	for (;;)
	{
	    plat_key_queue_wait(&key);
	    ch = translate(&key);
	    if (ch >= 0)
		return ch;
	}
    }
    for (;;)
    {
	if (plat_key_poll(&key))
	{
	    ch = translate(&key);
	    if (ch < 0)
		continue;
	    if ((text_input && (ch == X68K_KEY_LEFT ||
				ch == X68K_KEY_RIGHT ||
				ch == X68K_KEY_DEL || ch == '\b')) ||
		(!text_input && (is_repeatable(ch) ||
		(ch == 'f' && pending_char >= 0 &&
		 is_repeatable(pending_char) && pending_char != '.'))))
	    {
		/* plain/shift direction, rest, or the 'f' half
		 * of a Ctrl+direction careful run */
		last_scan = key.scan;
		last_char = ch;
		last_pending = (ch == 'f') ? pending_char : -1;
		repeat_at = plat_ticks() + plat_repeat_delay_cs();
	    }
	    else
		last_scan = -1;
	    return ch;
	}
	if (last_scan >= 0)
	{
	    plat_key_scan();
	    if (!plat_key_down(last_scan))
		last_scan = -1;
	    else if (plat_ticks() >= repeat_at)
	    {
		repeat_at = plat_ticks() + plat_repeat_interval_cs();
		if (last_char == 'f')
		    pending_char = last_pending;
		return last_char;
	    }
	}
    }
}

/*
 * x68k_run_cancel:
 *	During a run/count, pressing a key other
 *	than the keep key (run direction, or the count command)
 *	stops the run and the key is consumed, without consuming
 *	a turn or any randomness.  Both sides are folded to the
 *	plain character (uppercase and Ctrl+letter fold to the
 *	letter, cursor/tenkey to their direction), so holding the
 *	run key, releasing a modifier, or pressing the same
 *	direction again does not cancel.  Queued key events are
 *	drained here, so a short tap
 *	between turns is not lost.  Returns TRUE if cancelled.
 *	Called at the top of command().
 */
static int fold_key(struct plat_key *key)
{
    int dir;

    if (key->scan == PLAT_SCAN_ESC)
	return ESCAPE;
    if ((dir = dir_for_scan(key->scan)) != 0)
	return dir;
    if ((dir = ctrl_dir_letter(key)) != 0)
	return dir;
    if (key->code && isalpha((unsigned char)key->code))
	return tolower((unsigned char)key->code);
    return key->code ? key->code : -1;
}

int x68k_run_cancel(int keep)
{
    struct plat_key key;
    int ch;

    if (!running && !count)
	return FALSE;
    keep = tolower((unsigned char)keep);
    while (plat_key_poll(&key))
    {
	if (key.scan >= 0x80 ||
	    key.scan == PLAT_SCAN_SHIFT || key.scan == PLAT_SCAN_CTRL)
	    continue;		/* release / modifier only */
	ch = fold_key(&key);
	pending_char = -1;	/* a Ctrl+dir 'f' pair is consumed whole */
	if (ch < 0 || ch == keep)
	    continue;		/* same direction: keep running */
	running = FALSE;
	count = 0;
	door_stop = FALSE;
	last_scan = -1;
	return TRUE;
    }
    return FALSE;
}

/*
 * x68k_dig_wait:
 *	Show the descent waiting message on the message row
 *	before a new level is generated ("just a
 *	moment while I dig the dungeon...").  The
 *	generation itself is fast here; this keeps the old
 *	screen from looking frozen during the redraw sweep.
 *	mpos is cleared so the next message is not gated by
 *	--More--.
 */
void x68k_dig_wait(void)
{
    plat_wset_cat(stdscr, PLAT_CAT_MSG);
    move(0, 0);
    clrtoeol();
    mvaddstr(0, 0, MESG(891));
    refresh();
    mpos = 0;
}

void x68k_delay_cs(int cs)
{
    long until = plat_ticks() + cs;

    while (plat_ticks() < until)
	;
}

/*
 * unctrl:
 *	Print a readable version of a certain character
 */
char *
unctrl(ch)
int ch;
{
    static char buf[4];

    if (ch == X68K_KEY_F10)
	return "F10";
    ch &= 0177;
    if (ch < 040)
    {
	buf[0] = '^';
	buf[1] = ch + '@';
	buf[2] = '\0';
    }
    else if (ch == 0177)
	strcpy(buf, MESG(64));
    else
    {
	buf[0] = ch;
	buf[1] = '\0';
    }
    return buf;
}

/*
 * status:
 *	Display the important stats line.  Keep the cursor where it was.
 */
static int st_hpwidth = 0, st_hungry;
static int st_lvl, st_pur = -1, st_hp, st_ac = 0;
static str_t st_str;
static long st_exp = 0;

void x68k_status_reset(void)
{
    st_pur = -1;
    st_hp = 0;
    st_lvl = 0;
}

status()
{
    register int oy, ox, temp;
    static char *state_name[] =
    {
	MESG(65), MESG(66), MESG(67), MESG(68)
    };

    if (st_hp == pstats.s_hpt && st_exp == pstats.s_exp && st_pur == purse
	&& st_ac == (cur_armor != NULL ? cur_armor->o_ac : pstats.s_arm)
	&& st_str == pstats.s_str && st_lvl == level && st_hungry == hungry_state)
	    return;

    getyx(stdscr, oy, ox);
    if (st_hp != max_hp)
    {
	temp = st_hp = max_hp;
	for (st_hpwidth = 0; temp; st_hpwidth++)
	    temp /= 10;
    }
    plat_wset_cat(stdscr, PLAT_CAT_STATUS);
    move(LINES - 1, 0);
    printw(MESG(69),
	    level, purse, st_hpwidth, pstats.s_hpt, st_hpwidth, max_hp,
	    pstats.s_str, max_stats.s_str,
	    cur_armor != NULL ? cur_armor->o_ac : pstats.s_arm, pstats.s_lvl,
	    pstats.s_exp, state_name[hungry_state]);

    clrtoeol();
    st_lvl = level;
    st_pur = purse;
    st_hp = pstats.s_hpt;
    st_str = pstats.s_str;
    st_exp = pstats.s_exp;
    st_ac = (cur_armor != NULL ? cur_armor->o_ac : pstats.s_arm);
    st_hungry = hungry_state;
    move(oy, ox);
}

/*
 * wait_for
 *	Sit around until the guy types the right key.
 *	The SPACE form (help, inventory pages, tombstone,
 *	score board, ...) uses the same acknowledgement
 *	discipline as more_ack(): queued taps are flushed
 *	and the held state is the edge baseline, so a SPACE
 *	already held never acknowledges, while a fresh
 *	queued SPACE press is accepted even with no BITSNS
 *	down-edge (a missed key-off leaves the level bit
 *	set, so a re-press makes no edge).  Only SPACE
 *	acknowledges; other fresh presses are consumed and
 *	ignored.  The acknowledging press is flushed away
 *	so it cannot leak into the following prompt.
 *	Normal command input does not use this: accepting
 *	queued presses there would revive typeahead.
 */
wait_for(ch)
register char ch;
{
    register char c;
    struct plat_key key;

    if (ch == ' ')
    {
	last_scan = -1;
	pending_char = -1;
	plat_key_flush();	/* held SPACE never acks */
	plat_key_ack_mode(TRUE);
	for (;;)
	{
	    plat_key_wait(&key);
	    if (key.scan < 0x80 && key.code == ' ')
		break;
	}
	plat_key_ack_mode(FALSE);
	last_scan = -1;
	pending_char = -1;
	plat_key_flush();	/* no leak to next prompt */
	return;
    }
    if (ch == '\n')
	while ((c = readchar()) != '\n' && c != '\r')
	    continue;
    else
	while (readchar() != ch)
	    continue;
}

/*
 * show_win:
 *	Function used to display a window and wait before returning
 */
show_win(scr, message)
register WINDOW *scr;
char *message;
{
    plat_wset_cat(scr, PLAT_CAT_PROMPT);
    mvwaddstr(scr, 0, 0, message);
    plat_wset_cat(scr, PLAT_CAT_LIST);
    touchwin(scr);
    wmove(scr, hero.y, hero.x);
    wrefresh(scr);
    wait_for(' ');
    clearok(curscr, TRUE);
}
