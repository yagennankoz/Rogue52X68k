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
	/* Erasing the standing line: a real message goes
	 * into the log, never vanishes unrecorded.  Prompt
	 * erases call x68k_log_discard() first. */
	x68k_log_commit();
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


/* ---------------- pane message log ----------------
 * In pane geometry messages are kept in a 64-line ring
 * and shown in the bottom log pane (7 lines, physical
 * rows 23..29); there is no message row at the top --
 * the map starts at physical row 0 and physical row
 * 30, below the log, is the prompt line (see plat.c
 * pane shift).  A real message is shown at the bottom
 * of the log from the moment it is posted: it is the
 * standing line (log_current) and log_redraw() counts
 * it as the log's last line, so when it later enters
 * the ring (the next message replaces it, or it is
 * erased for the next command: x68k_log_commit) its
 * place on screen does not move.  Prompts are marked
 * with x68k_log_prompt() before they are posted; a
 * prompt stands on the prompt line only, never enters
 * the log, and erasing it discards it.  Erasing the
 * standing line with msg("") commits a real message,
 * so it never vanishes unrecorded.  The ring is
 * maintained in every geometry, so toggling the pane
 * on mid-game keeps the history.  --More-- is only
 * needed when more unseen messages than the log pane
 * can show have piled up since the player last had a
 * chance to read them (command input, or a --More--
 * acknowledgement); while they fit in the log pane,
 * successive messages do not wait.  ROLL UP/DOWN page
 * through the history without taking a turn. */
#define LOG_LINES 64
#define LOG_ROWS 7
static char log_ring[LOG_LINES][80];
static int log_count;       /* lines stored (<= LOG_LINES) */
static int log_head;        /* next write slot */
static int log_view;        /* lines back from the latest */
static int log_unseen;      /* messages since last seen */
static char log_current[80]; /* standing message / prompt */
static int log_current_valid;
static int log_current_prompt; /* standing line is a prompt */
static int log_next_prompt;  /* next endmsg() is a prompt */

/* Lines the log pane can show, counting the standing
 * message as its last line (prompts stand elsewhere). */
static int log_total(void)
{
    return log_count +
	(log_current_valid && !log_current_prompt ? 1 : 0);
}

static void log_redraw(void)
{
    int i;
    if (!plat_pane_active())
	return;
    plat_pane_log_sep(MESG(981), PLAT_CAT_PANE_SEP);
    for (i = 0; i < LOG_ROWS; i++) {
	int idx = log_total() - LOG_ROWS - log_view + i;
	char buf[96];
	if (idx < 0) {
	    buf[0] = '\0';
	} else if (idx >= log_count) {
	    strcpy(buf, log_current);   /* standing message */
	} else {
	    int slot = (log_head - log_count + idx) % LOG_LINES;
	    if (slot < 0)
		slot += LOG_LINES;
	    strcpy(buf, log_ring[slot]);
	}
	if (log_view > 0 && i == LOG_ROWS - 1) {
	    /* past-view marker at the right end */
	    const char *mark = MESG(982);
	    int bl = strlen(buf), ml = strlen(mark), pad, i;
	    if (bl > 79 - ml) {
		/* cut at a Shift_JIS boundary */
		bl = 79 - ml;
		for (i = 0; i < bl; ) {
		    unsigned char c = (unsigned char)buf[i];
		    if ((c >= 0x81 && c <= 0x9f) ||
			(c >= 0xe0 && c <= 0xfc)) {
			if (i + 1 >= bl) { bl = i; break; }
			i += 2;
		    } else
			i++;
		}
	    }
	    for (pad = bl; pad < 79 - ml; pad++)
		buf[pad] = ' ';
	    strcpy(buf + 79 - ml, mark);
	}
	plat_pane_log_line(i, buf, PLAT_CAT_LOG);
    }
}

void x68k_log_clear(void)
{
    log_count = log_head = log_view = log_unseen = 0;
    log_current_valid = 0;
    log_current_prompt = 0;
    log_next_prompt = 0;
    log_redraw();
}

void x68k_log_seen(void)
{
    log_unseen = 0;
}

/* Mark the next message posted as a prompt: it stands
 * on the prompt line (physical row 30 in pane
 * geometry, the message row otherwise) and never
 * enters the log.  Callers are the prompt sites
 * (direction, item choice, naming, confirmation...). */
void x68k_log_prompt(void)
{
    log_next_prompt = 1;
}

static void log_add(const char *str)
{
    /* 79 bytes, cut at a Shift_JIS boundary so the log
     * line never ends in half a character */
    plat_strlcpy(log_ring[log_head],
		 sizeof(log_ring[log_head]), str);
    log_head = (log_head + 1) % LOG_LINES;
    if (log_count < LOG_LINES)
	log_count++;
    log_view = 0;       /* a new message shows the latest */
    log_redraw();
}

/* As log_add(), but the standing message was already
 * shown as the log's last line, so committing it must
 * not move anything on screen -- not even the scroll
 * position the player left with ROLL UP/DOWN. */
static void log_add_keep(const char *str)
{
    int view = log_view;
    log_add(str);
    log_view = view;
    log_redraw();
}

/* The standing message is about to be erased for the
 * next command (command.c): move it into the log now,
 * so the latest message does not vanish from the
 * bottom line without ever reaching the log. */
void x68k_log_commit(void)
{
    int commit = log_current_valid && !log_current_prompt;
    /* Clear the standing flag before adding: log_add
     * redraws the log, and with the flag still set the
     * redraw counts the message twice (ring copy plus
     * standing line) -- visible on any list screen
     * opened as the first command, whose refresh draws
     * the overlay cells this redraw left behind. */
    log_current_valid = 0;
    log_current_prompt = 0;
    if (commit)
	log_add_keep(log_current);
}

/* Erasing a prompt: the standing line is a prompt,
 * not a message, so drop it without logging; called
 * explicitly before the msg("") that erases it,
 * otherwise that erase would commit the prompt text
 * into the log. */
void x68k_log_discard(void)
{
    log_current_valid = 0;
    log_current_prompt = 0;
    log_redraw();
}

static void log_scroll(int dir)
{
    int maxview;
    if (!plat_pane_shown())
	return;  /* full-screen text: ROLL must not redraw
		    the game screen over it (ranking prompt
		    line vanished this way) */
    maxview = log_total() - LOG_ROWS;
    if (maxview < 0)
	maxview = 0;
    log_view += dir * LOG_ROWS;
    if (log_view > maxview)
	log_view = maxview;
    if (log_view < 0)
	log_view = 0;
    log_redraw();
    refresh();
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
 * leak into the following prompt: the held-key repeat
 * state is reset and the queue/pending list is flushed
 * on exit, so extra presses tapped during the grace (or
 * simultaneous edges captured alongside the ack) cannot
 * immediately dismiss the next message or act as the
 * next command.  Merely holding the key generates no
 * further event.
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
	if (!plat_key_poll(&key))
	    continue;
	if (plat_pane_active() &&
	    (key.scan == PLAT_SCAN_ROLLUP ||
	     key.scan == PLAT_SCAN_ROLLDOWN)) {
	    log_scroll(key.scan == PLAT_SCAN_ROLLUP ? 1 : -1);
	    continue;   /* scrolling is not an acknowledgement */
	}
	if (key.scan < 0x80 &&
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
	    if (plat_pane_active() &&
		(key.scan == PLAT_SCAN_ROLLUP ||
		 key.scan == PLAT_SCAN_ROLLDOWN)) {
		log_scroll(key.scan == PLAT_SCAN_ROLLUP ? 1 : -1);
		continue;
	    }
	    if (key.scan < 0x80)
		break;
	}
    }
done:
    plat_key_ack_mode(FALSE);
    last_scan = -1;
    pending_char = -1;
    plat_key_flush();	/* no leak to next message/prompt */
}

/*
 * endmsg:
 *	Display a new msg (giving him a chance to see the previous one
 *	if it is up there with the --More--)
 */
endmsg()
{
    int prompt = log_next_prompt;
    log_next_prompt = 0;
    if (save_msg)
    {
	plat_strlcpy(huh, 128, msgbuf); /* huh[128] in extern.c */
    }
    if (mpos && (!plat_pane_active() || log_unseen >= LOG_ROWS)
	&& !(plat_pane_shown() && log_current_prompt))
    {
	look(FALSE);
	plat_wset_cat(stdscr, PLAT_CAT_PROMPT);
	if (plat_pane_shown()) {
	    /* the standing message already sits at the
	     * bottom of the log; --More-- stands alone
	     * on the prompt line below it */
	    move(0, 0);
	    clrtoeol();
	    mvaddstr(0, 0, MESG(63));
	} else {
	    move(0, mpos);
	    addstr(MESG(63));
	}
	refresh();
	more_ack();
	log_unseen = 0;
    }
    if (islower((unsigned char)msgbuf[0]) && msgbuf[1] != ')')
	msgbuf[0] = toupper((unsigned char)msgbuf[0]);
    plat_wset_cat(stdscr, PLAT_CAT_MSG);
    if (plat_pane_active() && !prompt) {
	/* a real message goes straight to the bottom of
	 * the log (below); the prompt line stays blank.
	 * Active, not merely shown: the greeting is posted
	 * while the pane is still hidden (status() shows
	 * it), and writing it on logical row 0 as well
	 * would put a second copy on the prompt line when
	 * the pane appears, above the log's own copy. */
	move(0, 0);
	clrtoeol();
    } else {
	mvaddstr(0, 0, msgbuf);
	clrtoeol();
    }
    mpos = newpos;
    newpos = 0;
    if (msgbuf[0]) {
	/* the replaced message becomes log history at
	 * the place it already occupied on screen; the
	 * new one is the standing line -- the log's last
	 * line, or the prompt line for a prompt.  Tracked
	 * in every geometry so toggling pane on mid-game
	 * does not lose the standing message. */
	if (log_current_valid && !log_current_prompt)
	    log_add(log_current);
	plat_strlcpy(log_current, sizeof(log_current), msgbuf);
	log_current_valid = 1;
	log_current_prompt = prompt;
	if (!prompt)
	    log_unseen++;
    }
    log_redraw();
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
	    if (plat_pane_active() && !text_input &&
		(key.scan == PLAT_SCAN_ROLLUP ||
		 key.scan == PLAT_SCAN_ROLLDOWN)) {
		/* page the log history; no turn is taken.
		 * Held-key repeat pages again. */
		log_scroll(key.scan == PLAT_SCAN_ROLLUP ? 1 : -1);
		last_scan = key.scan;
		last_char = 0;
		last_pending = -1;
		repeat_at = plat_ticks() + plat_repeat_delay_cs();
		continue;
	    }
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
		if (last_char == 0) {
		    log_scroll(last_scan == PLAT_SCAN_ROLLUP
			       ? 1 : -1);
		    continue;
		}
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
 *	(the prompt line below the log in pane geometry)
 *	before a new level is generated ("just a
 *	moment while I dig the dungeon...").  The
 *	generation itself is fast here; this keeps the old
 *	screen from looking frozen during the redraw sweep.
 *	mpos is cleared so the next message is not gated by
 *	--More--.
 */
void x68k_dig_wait(void)
{
    x68k_log_commit();  /* standing message -> log */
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
    static char buf[MAXSTR];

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
	plat_strlcpy(buf, sizeof(buf), MESG(64));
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
static int st_lvl, st_pur = -1, st_hp, st_maxhp, st_ac = 0;
static str_t st_str;
static long st_exp = 0;

void x68k_status_reset(void)
{
    st_pur = -1;
    st_hp = 0;
    st_maxhp = 0;
    st_lvl = 0;
}

extern char *inv_name();
extern int pack_char();
extern char *num();
int status();

/* Pane command list: while an item prompt (get_item) is
 * up, the empty right-pane area below the equipment
 * list lists the candidate objects for that command
 * in short form.  status() renders it; get_item sets it
 * on entry and clears it on every exit, so cancelling
 * or choosing returns the pane to its standing form
 * (status, equipment, help hint). */
static int pane_list_active;
static int pane_list_type;
static int pane_list_missile;
static const char *pane_list_purpose;

void x68k_pane_list(const char *purpose, int type, int missile)
{
    pane_list_active = 1;
    pane_list_purpose = purpose;
    pane_list_type = type;
    pane_list_missile = missile;
    if (plat_pane_active())
	status();
}

void x68k_pane_list_clear(void)
{
    if (!pane_list_active)
	return;
    pane_list_active = 0;
    if (plat_pane_active())
	status();
}

static int pane_list_match(THING *obj)
{
    if (pane_list_missile)
	return obj->o_type == WEAPON &&
	    (obj->o_flags & ISMISL) && obj != cur_weapon;
    if (!pane_list_type)
	return 1;
    if (pane_list_type == CALLABLE)
	return obj->o_type == SCROLL || obj->o_type == POTION ||
	    obj->o_type == RING || obj->o_type == STICK;
    return obj->o_type == pane_list_type;
}

/* Short object name for the 16-column pane: the command
 * already says the category, so a potion is just its
 * name and colour, a scroll its name or title, a stick
 * its name and charges (material while unidentified),
 * a ring its name or stone.  Stack count is appended
 * as " xN" by the caller. */
static void pane_short(THING *obj, char *buf, int size)
{
    switch (obj->o_type) {
    case POTION:
	if (p_know[(int) obj->o_which])
	    plat_format(buf, size, "%s(%s)",
			p_magic[(int) obj->o_which].mi_name,
			p_colors[(int) obj->o_which]);
	else if (p_guess[(int) obj->o_which])
	    plat_format(buf, size, "%s(%s)",
			p_guess[(int) obj->o_which],
			p_colors[(int) obj->o_which]);
	else
	    plat_strlcpy(buf, size, p_colors[(int) obj->o_which]);
	break;
    case SCROLL:
	if (s_know[(int) obj->o_which])
	    plat_strlcpy(buf, size, s_magic[(int) obj->o_which].mi_name);
	else if (s_guess[(int) obj->o_which])
	    plat_strlcpy(buf, size, s_guess[(int) obj->o_which]);
	else
	    plat_strlcpy(buf, size, s_names[(int) obj->o_which]);
	break;
    case STICK:
	if (ws_know[(int) obj->o_which])
	    plat_format(buf, size, "%s%s",
			ws_magic[(int) obj->o_which].mi_name,
			charge_str(obj));
	else if (ws_guess[(int) obj->o_which])
	    plat_strlcpy(buf, size, ws_guess[(int) obj->o_which]);
	else
	    plat_strlcpy(buf, size, ws_made[(int) obj->o_which]);
	break;
    case RING:
	if (r_know[(int) obj->o_which])
	    plat_format(buf, size, "%s%s",
			r_magic[(int) obj->o_which].mi_name,
			ring_num(obj));
	else if (r_guess[(int) obj->o_which])
	    plat_strlcpy(buf, size, r_guess[(int) obj->o_which]);
	else
	    plat_strlcpy(buf, size, r_stones[(int) obj->o_which]);
	break;
    case WEAPON:
	if (obj->o_flags & ISKNOW)
	    plat_format(buf, size, "%s%s",
			num(obj->o_hplus, obj->o_dplus, WEAPON),
			w_names[(int) obj->o_which]);
	else
	    plat_strlcpy(buf, size, w_names[(int) obj->o_which]);
	break;
    case ARMOR:
	if (obj->o_flags & ISKNOW)
	    plat_format(buf, size, "%s%s",
			num(a_class[(int) obj->o_which] - obj->o_ac,
			    0, ARMOR),
			a_names[(int) obj->o_which]);
	else
	    plat_strlcpy(buf, size, a_names[(int) obj->o_which]);
	break;
    case FOOD:
	plat_strlcpy(buf, size,
		     obj->o_which == 1 ? fruit : MESG(43));
	break;
    case AMULET:
	plat_strlcpy(buf, size, MESG(47));
	break;
    default:
	plat_strlcpy(buf, size, inv_name(obj, FALSE));
	break;
    }
}


/* Last occurrence of needle in hay, or NULL.  The hunger
 * state word sits at the end of the status line, so the
 * last match is the state even if the same word turns up
 * in a label. */
static const char *status_find_last(const char *hay, const char *needle)
{
    const char *found = NULL, *p = hay;

    if (*needle == '\0')
	return NULL;
    while ((p = strstr(p, needle)) != NULL) {
	found = p;
	p++;
    }
    return found;
}

/* Write buf[start..end) on stdscr in colour category cat. */
static void status_write_span(const char *buf, int start, int end, int cat)
{
    char piece[256];
    int n = end - start;

    if (n <= 0)
	return;
    if (n > (int) sizeof(piece) - 1)
	n = (int) sizeof(piece) - 1;
    memcpy(piece, buf + start, n);
    piece[n] = '\0';
    plat_wset_cat(stdscr, cat);
    addstr(piece);
}

/* The normal / wide status line, with the HP field and
 * the hunger state in the warning colour while they are
 * in danger -- the same pane_warn category and the same
 * thresholds as the right pane (HP at or below a quarter
 * of maximum; any hunger state).  The line is formatted
 * whole from its definition (69) first, then written in
 * spans: the HP field is the "%*d(%*d)" text the
 * definition places, the hunger state is its last word.
 * A definition that formats those fields differently
 * simply finds no span and the line stays one colour. */
static void status_line(const char *state)
{
    char buf[256], hpbuf[32];
    int len, nwarn = 0, i, pos;
    int warn_start[2], warn_end[2];

    plat_format(buf, sizeof(buf), MESG(69),
		level, purse, st_hpwidth, pstats.s_hpt,
		st_hpwidth, max_hp,
		pstats.s_str, max_stats.s_str,
		cur_armor != NULL ? cur_armor->o_ac : pstats.s_arm,
		pstats.s_lvl, pstats.s_exp, state);
    len = strlen(buf);
    if (pstats.s_hpt * 4 <= max_hp) {
	const char *p;

	plat_format(hpbuf, sizeof(hpbuf), "%*d(%*d)",
		    st_hpwidth, pstats.s_hpt, st_hpwidth, max_hp);
	p = strstr(buf, hpbuf);
	if (p != NULL) {
	    warn_start[nwarn] = p - buf;
	    warn_end[nwarn] = warn_start[nwarn] + strlen(hpbuf);
	    nwarn++;
	}
    }
    if (hungry_state) {
	const char *p = status_find_last(buf, state);

	if (p != NULL) {
	    warn_start[nwarn] = p - buf;
	    warn_end[nwarn] = warn_start[nwarn] + strlen(state);
	    nwarn++;
	}
    }
    /* order the spans and merge any overlap */
    if (nwarn == 2 && warn_start[1] < warn_start[0]) {
	int t = warn_start[0];

	warn_start[0] = warn_start[1];
	warn_start[1] = t;
	t = warn_end[0];
	warn_end[0] = warn_end[1];
	warn_end[1] = t;
    }
    if (nwarn == 2 && warn_start[1] < warn_end[0]) {
	if (warn_end[1] > warn_end[0])
	    warn_end[0] = warn_end[1];
	nwarn = 1;
    }
    pos = 0;
    for (i = 0; i < nwarn; i++) {
	status_write_span(buf, pos, warn_start[i], PLAT_CAT_STATUS);
	status_write_span(buf, warn_start[i], warn_end[i],
			  PLAT_CAT_PANE_WARN);
	pos = warn_end[i];
    }
    status_write_span(buf, pos, len, PLAT_CAT_STATUS);
    plat_wset_cat(stdscr, PLAT_CAT_STATUS);
}


status()
{
    register int oy, ox, temp;
    static char *state_name[] =
    {
	MESG(65), MESG(66), MESG(67), MESG(68)
    };

    if (!plat_pane_active()
	&& st_hp == pstats.s_hpt && st_maxhp == max_hp
	&& st_exp == pstats.s_exp && st_pur == purse
	&& st_ac == (cur_armor != NULL ? cur_armor->o_ac : pstats.s_arm)
	&& st_str == pstats.s_str && st_lvl == level && st_hungry == hungry_state)
	    return;

    if (plat_pane_active())
    {
	/* Right pane: status one item per row, equipment,
	 * command candidate list, help hint.  The logical status row is not drawn
	 * (plat skips it), so nothing is duplicated.  This
	 * runs on every status() call -- equipment and name
	 * changes do not move the cached stats above, and
	 * the pane diff in wrefresh() keeps it cheap. */
	char buf[96];
	int i, align = 0;
	/* value column: widest status label, capped at
	 * 7 so a long user-defined label does not push
	 * every value halfway across the pane; at least
	 * HP / strength / armour line up */
	{
	    static const char *label_fmt[8] = {
		MESG(961), MESG(962), MESG(963), MESG(964),
		MESG(965), MESG(966), MESG(989), MESG(969)
	    };
	    for (i = 0; i < 8; i++) {
		const unsigned char *p =
		    (const unsigned char *) label_fmt[i];
		int w = 0;
		while (*p && *p != ':') {
		    if ((*p >= 0x81 && *p <= 0x9f) ||
			(*p >= 0xe0 && *p <= 0xfc)) {
			p += p[1] ? 2 : 1;
			w += 2;
		    } else {
			p++;
			w++;
		    }
		}
		if (*p == ':')
		    w++;
		if (w > align)
		    align = w;
	    }
	    if (align > 7)
		align = 7;
	}
	plat_pane_show(1);
	plat_format(buf, sizeof(buf), MESG(961), whoami);
	plat_pane_kv(0, buf, PLAT_CAT_PANE_LABEL,
		     PLAT_CAT_PANE_VALUE, align);
	plat_format(buf, sizeof(buf), MESG(962), level);
	plat_pane_kv(1, buf, PLAT_CAT_PANE_LABEL,
		     PLAT_CAT_PANE_VALUE, align);
	plat_format(buf, sizeof(buf), MESG(963), purse);
	plat_pane_kv(2, buf, PLAT_CAT_PANE_LABEL,
		     PLAT_CAT_PANE_VALUE, align);
	plat_format(buf, sizeof(buf), MESG(964),
		    pstats.s_hpt, max_hp);
	/* HP at or below a quarter of maximum is danger */
	plat_pane_kv(3, buf, PLAT_CAT_PANE_LABEL,
		     pstats.s_hpt * 4 <= max_hp
		     ? PLAT_CAT_PANE_WARN : PLAT_CAT_PANE_VALUE, align);
	plat_format(buf, sizeof(buf), MESG(965),
		    pstats.s_str, max_stats.s_str);
	plat_pane_kv(4, buf, PLAT_CAT_PANE_LABEL,
		     PLAT_CAT_PANE_VALUE, align);
	plat_format(buf, sizeof(buf), MESG(966),
	    cur_armor != NULL ? cur_armor->o_ac : pstats.s_arm);
	plat_pane_kv(5, buf, PLAT_CAT_PANE_LABEL,
		     PLAT_CAT_PANE_VALUE, align);
	/* level/experience in one row, as on the
	 * normal status line */
	plat_format(buf, sizeof(buf), MESG(989),
		    pstats.s_lvl, pstats.s_exp);
	plat_pane_kv(6, buf, PLAT_CAT_PANE_LABEL,
		     PLAT_CAT_PANE_VALUE, align);
	plat_format(buf, sizeof(buf), MESG(969),
	    hungry_state ? state_name[hungry_state] : MESG(970));
	/* hungry / weak / faint are all danger */
	plat_pane_kv(7, buf, PLAT_CAT_PANE_LABEL,
		     hungry_state ? PLAT_CAT_PANE_WARN
				  : PLAT_CAT_PANE_VALUE, align);
	buf[0] = '\0';
	/* bounded appends: a user definition can make each
	 * of these 63 bytes, far past the 16-column pane */
	if (on(player, ISBLIND)) {
	    plat_strlcat(buf, sizeof(buf), MESG(983));
	plat_strlcat(buf, sizeof(buf), " ");
	}
	if (on(player, ISHUH)) {
	    plat_strlcat(buf, sizeof(buf), MESG(984));
	plat_strlcat(buf, sizeof(buf), " ");
	}
	if (on(player, ISHASTE)) {
	    plat_strlcat(buf, sizeof(buf), MESG(985));
	plat_strlcat(buf, sizeof(buf), " ");
	}
	if (on(player, ISINVIS)) {
	    plat_strlcat(buf, sizeof(buf), MESG(986));
	plat_strlcat(buf, sizeof(buf), " ");
	}
	if (on(player, ISHELD)) {
	    plat_strlcat(buf, sizeof(buf), MESG(987));
	plat_strlcat(buf, sizeof(buf), " ");
	}
	plat_pane_line(8, buf, PLAT_CAT_PANE_VALUE);
	plat_pane_line(9, "", PLAT_CAT_PANE_VALUE);
	plat_pane_sep(10, MESG(971), PLAT_CAT_PANE_SEP);
	/* Equipment, one slot per row and no pack letters:
	 * weapon, armour, left ring, right ring.  An empty
	 * slot stays blank so the rows never move.  The
	 * ring rows carry a hand label; weapon and armour
	 * names say what they are.  All four rows stay up
	 * while a candidate list is shown below them. */
	if (cur_weapon != NULL) {
	    pane_short(cur_weapon, buf, sizeof(buf));
	    plat_pane_line(11, buf, PLAT_CAT_PANE_VALUE);
	} else
	    plat_pane_line(11, "", PLAT_CAT_PANE_VALUE);
	if (cur_armor != NULL) {
	    pane_short(cur_armor, buf, sizeof(buf));
	    plat_pane_line(12, buf, PLAT_CAT_PANE_VALUE);
	} else
	    plat_pane_line(12, "", PLAT_CAT_PANE_VALUE);
	for (i = 0; i < 2; i++) {
	    if (cur_ring[i] != NULL) {
		char name[80];
		pane_short(cur_ring[i], name, sizeof(name));
		plat_format(buf, sizeof(buf),
			    i == LEFT ? MESG(991) : MESG(992), name);
		plat_pane_kv(13 + i, buf, PLAT_CAT_PANE_LABEL,
			     PLAT_CAT_PANE_VALUE, 3);
	    } else
		plat_pane_line(13 + i, "", PLAT_CAT_PANE_VALUE);
	}
	plat_pane_line(15, "", PLAT_CAT_PANE_VALUE);
	if (pane_list_active) {
	    THING *obj;
	    int row = 17, total = 0;
	    plat_pane_sep(16, pane_list_purpose,
			  PLAT_CAT_PANE_SEP);
	    for (obj = pack; obj != NULL; obj = next(obj))
		if (pane_list_match(obj))
		    total++;
	    for (obj = pack; obj != NULL && row <= 28;
		 obj = next(obj)) {
		char name[80];
		if (!pane_list_match(obj))
		    continue;
		if (row == 28 && total > 12) {
		    plat_format(buf, sizeof(buf), "+%d",
				total - 11);
		    plat_pane_line(row++, buf,
				   PLAT_CAT_PANE_VALUE);
		    break;
		}
		pane_short(obj, name, sizeof(name));
		if (obj->o_count > 1)
		    plat_format(buf, sizeof(buf), "%c) %s x%d",
				pack_char(obj), name,
				obj->o_count);
		else
		    plat_format(buf, sizeof(buf), "%c) %s",
				pack_char(obj), name);
		plat_pane_line(row++, buf, PLAT_CAT_PANE_VALUE);
	    }
	    while (row <= 28)
		plat_pane_line(row++, "", PLAT_CAT_PANE_VALUE);
	} else {
	    for (i = 16; i <= 28; i++)
		plat_pane_line(i, "", PLAT_CAT_PANE_VALUE);
	}
	plat_pane_line(29, slime_mode ? MESG(958) : "",
		       PLAT_CAT_PANE_VALUE);
	plat_pane_line(30, MESG(990), PLAT_CAT_PANE_VALUE);
	log_redraw();
	st_lvl = level;
	st_pur = purse;
	st_hp = pstats.s_hpt;
	st_maxhp = max_hp;
	st_str = pstats.s_str;
	st_exp = pstats.s_exp;
	st_ac = (cur_armor != NULL ? cur_armor->o_ac
		 : pstats.s_arm);
	st_hungry = hungry_state;
	return;
    }

    getyx(stdscr, oy, ox);
    temp = max_hp;
    for (st_hpwidth = 0; temp; st_hpwidth++)
	temp /= 10;
    if (st_hpwidth == 0)
	st_hpwidth = 1;
    move(LINES - 1, 0);
    status_line(state_name[hungry_state]);

    clrtoeol();
    st_lvl = level;
    st_pur = purse;
    st_hp = pstats.s_hpt;
    st_maxhp = max_hp;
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
	    if (plat_pane_active() &&
		(key.scan == PLAT_SCAN_ROLLUP ||
		 key.scan == PLAT_SCAN_ROLLDOWN)) {
		log_scroll(key.scan == PLAT_SCAN_ROLLUP ? 1 : -1);
		continue;
	    }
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
