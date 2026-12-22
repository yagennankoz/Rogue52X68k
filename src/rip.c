/* Copyright (c) 1980, 1981, 1982, Michael Toy, Ken Arnold, Glenn Wichman
 * X68000 port changes Copyright (c) 2026 YagenNankoz
 * BSD 3-clause; see LICENSE. */
/*
 * File for the fun ends
 * Death or a total win
 *
 * @(#)rip.c	4.28 (Berkeley) 4/12/82
 *
 * X68000 port: death/quit/win show the ranking, then offer a
 * new game in-process (2nd run) or exit.  The tombstone year
 * comes from the Human68k clock.
 *
 * the ranking persists in a score file (see below)
 * with this display geometry ('>' marker column, rank/score
 * right-aligned, name fixed at column 15), and the same-name
 * suppression is dropped (single-user machine: the original
 * per-uid rule would cap the board at one non-winner entry).
 */

#include <curses.h>
#include <x68k/dos.h>
#include "rogue.h"

static char *rip[] = {
MESG(814),
MESG(815),
MESG(816),
MESG(817),
MESG(818),
MESG(819),
MESG(820),
MESG(821),
MESG(822),
MESG(823),
MESG(824),
MESG(825),
MESG(826),
    0
};

struct sc_ent {
    char sc_name[MAXSTR];
    int sc_flags;
    int sc_monster;
    int sc_score;
    int sc_level;
};

static struct sc_ent top_ten[10];
int x68k_restart;	/* set by score(): play another game */

/*
 * Score file.  Header (16 bytes): magic "R52T",
 * version u16, mode u16, payload
 * length u32, payload checksum u32 (FNV-1a, as in save.c).
 * All multi-byte fields are little-endian with explicit
 * widths; the payload is 10 entries serialised field by
 * field (name[80] NUL-padded, flags u8, monster u8,
 * level u16, score u32 = 88 bytes each).  Written via a
 * temporary file + rename, as in save.c.  A missing or
 * damaged file (bad magic/version/mode/length/checksum) is
 * treated as an empty board and never stops the game; the
 * next inserted score overwrites it with a fresh board.
 *
 * Mode identifier: the header carries a mode
 * number and each mode has its own file, so the wide
 * (4x4 dungeon) ranking is separate from the normal one
 * (gold/monster counts scale, so scores are not
 * comparable):
 *   mode 0 = normal:      ROGUE52.SCR
 *   mode 1 = wide:        ROGUE52W.SCR
 *   mode 2 = slime:       ROGUE52S.SCR
 *   mode 3 = wide+slime:  ROGUE5WS.SCR
 * The slime option likewise changes the monster set, so
 * its scores are kept apart too.  Mode numbers 0 and 1
 * keep their old meaning, so existing normal/wide boards
 * carry over unchanged.
 * The loader refuses a file whose mode field does not
 * match the current game's mode.  The in-memory board is
 * reloaded when the mode changes between games in one
 * process.
 */
#define SCORE_VERSION	1
static int score_mode(void)
{
    return wide_mode + (slime_mode ? 2 : 0);
}
static const char *score_file(void)
{
    switch (score_mode())
    {
    case 1: return "ROGUE52W.SCR";
    case 2: return "ROGUE52S.SCR";
    case 3: return "ROGUE5WS.SCR";
    default: return "ROGUE52.SCR";
    }
}
static const char *score_tmp(void)
{
    switch (score_mode())
    {
    case 1: return "ROGUE52W.SCT";
    case 2: return "ROGUE52S.SCT";
    case 3: return "ROGUE5WS.SCT";
    default: return "ROGUE52.SCT";
    }
}
#define SCORE_ENTRY_SIZE 88
#define SCORE_PAYLOAD	(10 * SCORE_ENTRY_SIZE)

static int board_loaded_mode = -1;

static unsigned long score_checksum(buf, len)
unsigned char *buf;
int len;
{
    unsigned long sum = 2166136261UL;
    int i;

    for (i = 0; i < len; i++)
    {
	sum ^= buf[i];
	sum *= 16777619UL;
    }
    return sum;
}

static void score_load_board(void)
{
    unsigned char buf[16 + SCORE_PAYLOAD];
    int fd, len, i, j;
    unsigned long payload_len, sum;

    if (board_loaded_mode == score_mode())
	return;
    board_loaded_mode = score_mode();
    memset(top_ten, 0, sizeof(top_ten));
    fd = _dos_open(score_file(), 0);
    if (fd < 0)
	return;
    len = _dos_read(fd, (char *) buf, sizeof(buf));
    _dos_close(fd);
    if (len != (int) sizeof(buf) || memcmp(buf, "R52T", 4) != 0)
	return;
    if ((buf[4] | (buf[5] << 8)) != SCORE_VERSION ||
	(buf[6] | (buf[7] << 8)) != score_mode())
	return;
    payload_len = (unsigned long) buf[8] |
	((unsigned long) buf[9] << 8) |
	((unsigned long) buf[10] << 16) |
	((unsigned long) buf[11] << 24);
    sum = (unsigned long) buf[12] |
	((unsigned long) buf[13] << 8) |
	((unsigned long) buf[14] << 16) |
	((unsigned long) buf[15] << 24);
    if (payload_len != SCORE_PAYLOAD ||
	score_checksum(buf + 16, SCORE_PAYLOAD) != sum)
	return;
    for (i = 0; i < 10; i++)
    {
	unsigned char *e = buf + 16 + i * SCORE_ENTRY_SIZE;
	struct sc_ent *scp = &top_ten[i];

	for (j = 0; j < MAXSTR; j++)
	    scp->sc_name[j] = (char) e[j];
	scp->sc_name[MAXSTR - 1] = '\0';
	scp->sc_flags = e[80];
	scp->sc_monster = e[81];
	scp->sc_level = e[82] | (e[83] << 8);
	scp->sc_score = (int) ((unsigned long) e[84] |
	    ((unsigned long) e[85] << 8) |
	    ((unsigned long) e[86] << 16) |
	    ((unsigned long) e[87] << 24));
	/* a checksummed but implausible entry (written by a
	 * broken build, say) must not reach reason[] indexing:
	 * drop it */
	if (scp->sc_flags > 2 || scp->sc_score < 0)
	{
	    scp->sc_score = 0;
	    scp->sc_name[0] = '\0';
	}
    }
}

static void score_write_board(void)
{
    unsigned char buf[16 + SCORE_PAYLOAD];
    int fd, i, j;
    unsigned long sum;

    memset(buf, 0, sizeof(buf));
    memcpy(buf, "R52T", 4);
    buf[4] = SCORE_VERSION & 0xff;
    buf[5] = (SCORE_VERSION >> 8) & 0xff;
    buf[6] = score_mode() & 0xff;
    buf[7] = (score_mode() >> 8) & 0xff;
    buf[8] = SCORE_PAYLOAD & 0xff;
    buf[9] = (SCORE_PAYLOAD >> 8) & 0xff;
    buf[10] = (SCORE_PAYLOAD >> 16) & 0xff;
    buf[11] = (SCORE_PAYLOAD >> 24) & 0xff;
    for (i = 0; i < 10; i++)
    {
	unsigned char *e = buf + 16 + i * SCORE_ENTRY_SIZE;
	struct sc_ent *scp = &top_ten[i];

	for (j = 0; j < MAXSTR && scp->sc_name[j]; j++)
	    e[j] = (unsigned char) scp->sc_name[j];
	e[80] = (unsigned char) scp->sc_flags;
	e[81] = (unsigned char) scp->sc_monster;
	e[82] = scp->sc_level & 0xff;
	e[83] = (scp->sc_level >> 8) & 0xff;
	e[84] = scp->sc_score & 0xff;
	e[85] = (scp->sc_score >> 8) & 0xff;
	e[86] = (scp->sc_score >> 16) & 0xff;
	e[87] = (scp->sc_score >> 24) & 0xff;
    }
    sum = score_checksum(buf + 16, SCORE_PAYLOAD);
    buf[12] = sum & 0xff;
    buf[13] = (sum >> 8) & 0xff;
    buf[14] = (sum >> 16) & 0xff;
    buf[15] = (sum >> 24) & 0xff;

    fd = _dos_create(score_tmp(), 0x20);
    if (fd < 0)
	return;		/* board stays in memory for the session */
    if (_dos_write(fd, (char *) buf, sizeof(buf)) != (int) sizeof(buf) ||
	_dos_close(fd) < 0)
    {
	_dos_close(fd);
	_dos_delete(score_tmp());
	return;
    }
    _dos_delete(score_file());	/* may not exist; rename needs it gone */
    if (_dos_rename(score_tmp(), score_file()) < 0)
	_dos_delete(score_tmp());
}

static void show_board(struct sc_ent *sc2, int view_only);

/*
 * score:
 *	Figure score and post it.  The board is loaded from the
 *	score file on first use and written back when a new
 *	entry is inserted.  No same-name suppression
 *	(see the file header).  Display geometry: '>' marker
 *	at column 0,
 *	rank right-aligned in columns 1-2, score right-aligned
 *	in columns 6-11, name from column 15.
 *	flags: 0 = killed, 1 = quit, 2 = total winner.
 */
score(amount, flags, monst)
int amount, flags;
int monst;
{
    register struct sc_ent *scp;
    register struct sc_ent *sc2 = NULL;

    score_load_board();
    if (!noscore && amount > 0)
    {
	for (scp = top_ten; scp < &top_ten[10]; scp++)
	    if (amount > scp->sc_score)
		break;
	if (scp < &top_ten[10])
	{
	    sc2 = &top_ten[9];
	    while (sc2 > scp)
	    {
		*sc2 = sc2[-1];
		sc2--;
	    }
	    scp->sc_score = amount;
	    plat_strlcpy(scp->sc_name, MAXSTR, whoami);
	    scp->sc_flags = flags;
	    scp->sc_level = (flags == 2) ? max_level : level;
	    scp->sc_monster = monst;
	    sc2 = scp;
	}
    }
    if (sc2 != NULL)
	score_write_board();
    show_board(sc2, FALSE);
}

/*
 * show_board:
 *	Draw the ranking board and wait.  After a game
 *	(view_only false) SPACE/RETURN starts a new game and
 *	ESC/Q exits, recorded in x68k_restart.  View-only
 *	(--score at startup) just waits for SPACE and returns;
 *	no game is started and nothing is recorded.
 */
static void show_board(sc2, view_only)
struct sc_ent *sc2;
int view_only;
{
    register struct sc_ent *scp;
    int row;

    plat_pane_show(0);   /* full-screen text */
    plat_set_auto_map_cat(FALSE);
    wclear(hw);
    plat_wset_cat(hw, PLAT_CAT_PROMPT);
    mvwaddstr(hw, 1, 0, MESG(830));
    if (score_mode() != 0)
    {
	char modebuf[64];
	{
	    static const char *mode_names[4];
	    mode_names[0] = MESG(956);
	    mode_names[1] = MESG(957);
	    mode_names[2] = MESG(958);
	    mode_names[3] = MESG(959);
	    plat_format(modebuf, sizeof(modebuf), MESG(955),
		mode_names[score_mode()]);
	}
	waddstr(hw, modebuf);
    }
    mvwaddstr(hw, 2, 0, MESG(831));
    plat_wset_cat(hw, PLAT_CAT_LIST);
    row = 3;
    for (scp = top_ten; scp < &top_ten[10] && scp->sc_score; scp++, row++)
    {
	char prefix[MAXSTR];

	/* fixed-width prefix and free-form tail separately,
	 * separately (a long name must not overflow
	 * the line buffer) */
	plat_format(prefix, sizeof(prefix), MESG(832),
		    scp == sc2 ? '>' : ' ',
		    (int)(scp - top_ten) + 1, scp->sc_score);
	mvwaddstr(hw, row, 0, prefix);
	/* The tail from the name on is one full-sentence
	 * definition chosen by outcome, so a definition controls
	 * the whole word order (Japanese: "name wa chika n kai de
	 * X to tatakatte shinda.").  Arguments are %1$s name,
	 * %2$d level and, for deaths, %3$s cause name; quit and
	 * winner also receive the level (and an empty %3$s) so a
	 * definition may use it or omit it.  Death wording is
	 * split by kind of death: 917 monster, 918
	 * arrow/bolt/dart ('a'/'b'/'d'), 919 starvation ('s'),
	 * 920 God and any other code; 921 quit, 922 total
	 * winner.  A definition file without 917-922 falls back
	 * to the built-in English sentences for these lines
	 * only. */
	{
	    char *fmt;
	    char *cause = "";
	    if (scp->sc_flags == 1)
		fmt = MESG(921);
	    else if (scp->sc_flags == 2)
		fmt = MESG(922);
	    else {
		cause = killname((char)scp->sc_monster, TRUE);
		if (scp->sc_monster == 'a' || scp->sc_monster == 'b' ||
		    scp->sc_monster == 'd')
		    fmt = MESG(918);
		else if (scp->sc_monster == 's')
		    fmt = MESG(919);
		else if (scp->sc_monster < 'A' || scp->sc_monster > 'Z')
		    fmt = MESG(920);
		else
		    fmt = MESG(917);
	    }
	    wprintw(hw, fmt, scp->sc_name, scp->sc_level, cause);
	}
    }
    plat_wset_cat(hw, PLAT_CAT_PROMPT);
    mvwaddstr(hw, LINES - 2, 0,
	      view_only ? MESG(839) : MESG(835));
    touchwin(hw);
    wrefresh(hw);
    if (view_only)
    {
	wait_for(' ');
	clearok(curscr, TRUE);
	return;
    }
    for (;;)
    {
	int c = readchar();
	if (c == ' ' || c == '\n' || c == '\r')
	{
	    x68k_restart = TRUE;
	    break;
	}
	if (c == ESCAPE || c == 'Q' || c == 'q')
	{
	    x68k_restart = FALSE;
	    break;
	}
    }
    clearok(curscr, TRUE);
}

/*
 * x68k_show_ranking:
 *	--score at startup: show the board for the mode in
 *	force and return.  A missing or damaged score file
 *	shows an empty board (heading only), as after a game.
 *	Nothing is recorded and no game is started.
 */
void x68k_show_ranking(void)
{
    score_load_board();
    show_board(NULL, TRUE);
}

/*
 * Draw up to nlines centred lines of a multi-line
 * message (lines separated by '\n') starting at row, centred
 * on column 28 + dx (the tombstone centre).  strlen() is the
 * display width here: Shift_JIS fullwidth characters are two
 * bytes and two columns.  Missing lines draw nothing.
 */
static void
tomb_lines(buf, row, dx, nlines)
char *buf;
int row, dx, nlines;
{
    char *p = buf, *nl;
    int i;

    for (i = 0; i < nlines; i++) {
	nl = strchr(p, '\n');
	if (nl)
	    *nl = '\0';
	if (*p)
	    mvaddstr(row + i, 28 + dx - ((strlen(p) + 1) / 2), p);
	if (!nl)
	    break;
	p = nl + 1;
    }
}

static int
has_sjis(str)
char *str;
{
    unsigned char *p = (unsigned char *) str;

    while (*p) {
	if ((*p >= 0x81 && *p <= 0x9f) || (*p >= 0xe0 && *p <= 0xfc))
	    return TRUE;
	p++;
    }
    return FALSE;
}

/*
 * death:
 *	Do something really fun when he dies
 */
death(monst)
register char monst;
{
    register char **dp = rip, *killer;
    char buf[MAXSTR];
    char *article;
    int epitaph_text;
    /* Keep the original layout, shifted to sit
     * roughly centred in the wide 96x31 screen. */
    int dy = wide_mode ? 3 : 0;
    int dx = wide_mode ? 20 : 0;

    purse -= purse / 10;
    plat_pane_show(0);   /* full-screen text */
    plat_set_auto_map_cat(FALSE);
    clear();
    /* the name / gold / killer / year rows go on the
     * text face so a Japanese definition (and a Japanese
     * player name) does not turn into '?' on the ANK map face.
     * The tombstone art rows stay on the map face: its
     * mirrored backslash glyph does not exist on the text
     * face (ANK 0x5c is a yen sign there).
     * The cause of death is one two-line message
     * (912: %1$s killer, %2$s article " a"/" an"/"") whose
     * line order the definition chooses -- English "killed
     * by a / the hobgoblin", Japanese "hobgoblin / ni yori
     * shisu" -- so rows 16 and 17 are both text rows.  The
     * epitaph (913, up to three centred lines) replaces the
     * REST / IN / PEACE inside the art; when it contains
     * Shift_JIS its rows (10-12) also go on the text face.
     * The art's right slope cells alone stay on
     * the map face (plat_cell_mapface), so the slope keeps
     * its halfwidth 8-dot backslash glyph; on the text
     * face ANK 0x5c is a yen sign, and the fullwidth
     * backslash would double the slope steps and look
     * ragged.  An ASCII epitaph is drawn on the map face. */
    epitaph_text = has_sjis(MESG(913));
    plat_set_text_rows(stdscr,
	(1UL << (14 + dy)) | (1UL << (15 + dy)) |
	(1UL << (16 + dy)) | (1UL << (17 + dy)) |
	(1UL << (18 + dy)) |
	(epitaph_text ? ((1UL << (10 + dy)) | (1UL << (11 + dy)) |
			 (1UL << (12 + dy))) : 0UL));
    plat_wset_cat(stdscr, PLAT_CAT_LIST);
    {
	int row = 8 + dy;
	while (*dp)
	    mvprintw(row++, dx, MESG(836), *dp++);
    }
    /* clear the art interior the epitaph replaces; on the
     * text face redraw the right slope as halfwidth
     * backslash cells forced onto the map face (same
     * columns and 8-dot glyph as the ASCII art, so
     * the slope steps match the left slope and connect
     * with the rows above and below) */
    mvaddstr(10 + dy, 22 + dx, "            ");
    mvaddstr(11 + dy, 21 + dx, "              ");
    mvaddstr(12 + dy, 20 + dx, "                ");
    if (epitaph_text) {
	mvaddch(10 + dy, 34 + dx, '\\');
	plat_cell_mapface(stdscr, 10 + dy, 34 + dx);
	mvaddch(11 + dy, 35 + dx, '\\');
	plat_cell_mapface(stdscr, 11 + dy, 35 + dx);
	mvaddch(12 + dy, 36 + dx, '\\');
	plat_cell_mapface(stdscr, 12 + dy, 36 + dx);
    }
    plat_strlcpy(buf, sizeof(buf), MESG(913));
    tomb_lines(buf, 10 + dy, dx, 3);
    mvaddstr(14 + dy, 28 + dx - ((strlen(whoami)+1)/2), whoami);
    plat_format(buf, sizeof(buf), MESG(837), purse);
    mvaddstr(15 + dy, 28 + dx - ((strlen(buf)+1)/2), buf);
    killer = killname(monst, FALSE);
    /* article as in killname(): none for starvation / God */
    if (monst == 'a' || monst == 'b' || monst == 'd' ||
	(monst >= 'A' && monst <= 'Z'))
	article = *vowelstr(killer) ? " an" : " a";
    else
	article = "";
    plat_format(buf, sizeof(buf), MESG(912), killer, article);
    mvaddstr(16 + dy, 19 + dx, "                  ");
    tomb_lines(buf, 16 + dy, dx, 2);
    plat_format(buf, sizeof(buf), MESG(838), x68k_year());
    mvaddstr(18 + dy, 28 + dx - ((strlen(buf)+1)/2), buf);
    plat_wset_cat(stdscr, PLAT_CAT_PROMPT);
    mvaddstr(LINES - 1, 0, MESG(839));
    refresh();
    wait_for(' ');
    score(purse, 0, monst);
    x68k_game_over();
}

/*
 * total_winner:
 *	Code for a winner
 */
total_winner()
{
    register THING *obj;
    register int worth;
    register int row;
    register int oldpurse;

    /* The whole victory screen (banner, text and
     * the conversion list below) is drawn on the text face
     * so Japanese item names do not turn into '?'.  The
     * banner art has no backslash, so nothing is lost by
     * leaving the map face here. */
    plat_pane_show(0);   /* full-screen text */
    plat_set_auto_map_cat(FALSE);
    clear();
    plat_set_text_rows(stdscr, ~0UL);
    plat_wset_cat(stdscr, PLAT_CAT_LIST);
    standout();
    addstr(MESG(840));
    addstr(MESG(841));
    addstr(MESG(842));
    addstr(MESG(843));
    addstr(MESG(844));
    addstr(MESG(845));
    addstr(MESG(846));
    addstr(MESG(847));
    addstr(MESG(848));
    addstr(MESG(849));
    standend();
    addstr(MESG(850));
    addstr(MESG(851));
    addstr(MESG(852));
    mvaddstr(LINES - 1, 0, MESG(853));
    refresh();
    wait_for(' ');
    clear();			/* resets the text-row mask */
    plat_set_text_rows(stdscr, ~0UL);
    plat_wset_cat(stdscr, PLAT_CAT_LIST);
    mvaddstr(0, 0, MESG(854));
    oldpurse = purse;
    for (row = 1, obj = pack; obj != NULL; row++, obj = next(obj))
    {
	switch (obj->o_type)
	{
	    when FOOD:
		worth = 2 * obj->o_count;
	    when WEAPON:
		switch (obj->o_which)
		{
		    when MACE: worth = 8;
		    when SWORD: worth = 15;
		    when CROSSBOW: worth = 30;
		    when ARROW: worth = 1;
		    when DAGGER: worth = 2;
		    when TWOSWORD: worth = 75;
		    when DART: worth = 1;
		    when BOW: worth = 15;
		    when BOLT: worth = 1;
		    when SPEAR: worth = 5;
		}
		worth *= 3 * (obj->o_hplus + obj->o_dplus) + obj->o_count;
		obj->o_flags |= ISKNOW;
	    when ARMOR:
		switch (obj->o_which)
		{
		    when LEATHER: worth = 20;
		    when RING_MAIL: worth = 25;
		    when STUDDED_LEATHER: worth = 20;
		    when SCALE_MAIL: worth = 30;
		    when CHAIN_MAIL: worth = 75;
		    when SPLINT_MAIL: worth = 80;
		    when BANDED_MAIL: worth = 90;
		    when PLATE_MAIL: worth = 150;
		}
		worth += (9 - obj->o_ac) * 100;
		worth += (10 * (a_class[obj->o_which] - obj->o_ac));
		obj->o_flags |= ISKNOW;
	    when SCROLL:
		worth = s_magic[obj->o_which].mi_worth;
		worth *= obj->o_count;
		if (!s_know[obj->o_which])
		    worth /= 2;
		s_know[obj->o_which] = TRUE;
	    when POTION:
		worth = p_magic[obj->o_which].mi_worth;
		worth *= obj->o_count;
		if (!p_know[obj->o_which])
		    worth /= 2;
		p_know[obj->o_which] = TRUE;
	    when RING:
		worth = r_magic[obj->o_which].mi_worth;
		if (obj->o_which == R_ADDSTR || obj->o_which == R_ADDDAM ||
		    obj->o_which == R_PROTECT || obj->o_which == R_ADDHIT)
			if (obj->o_ac > 0)
			    worth += obj->o_ac * 100;
			else
			    worth = 10;
		if (!(obj->o_flags & ISKNOW))
		    worth /= 2;
		obj->o_flags |= ISKNOW;
		r_know[obj->o_which] = TRUE;
	    when STICK:
		worth = ws_magic[obj->o_which].mi_worth;
		worth += 20 * obj->o_charges;
		if (!(obj->o_flags & ISKNOW))
		    worth /= 2;
		obj->o_flags |= ISKNOW;
		ws_know[obj->o_which] = TRUE;
	    when AMULET:
		worth = 1000;
	}
	if (worth < 0)
	    worth = 0;
	mvprintw(row, 0, MESG(855), pack_char(obj), worth, inv_name(obj, FALSE));
	purse += worth;
    }
    mvprintw(row, 0, MESG(856), oldpurse);
    /* Wait before the ranking, so the conversion
     * list can be read */
    plat_wset_cat(stdscr, PLAT_CAT_PROMPT);
    mvaddstr(LINES - 1, 0, MESG(853));
    refresh();
    wait_for(' ');
    score(purse, 2, 0);
    x68k_game_over();
}

/*
 * killname:
 *	Convert a code to a monster name
 */
char *
killname(monst, doart)
register char monst;
bool doart;
{
    register char *sp;
    register bool article;

    sp = prbuf;
    article = TRUE;
    switch (monst)
    {
	when 'a':
	    sp = MESG(857);
	when 'b':
	    sp = MESG(858);
	when 'd':
	    sp = MESG(859);
	when 's':
	    sp = MESG(860);
	    article = FALSE;
	otherwise:
	    if (monst >= 'A' && monst <= 'Z')
		sp = monst_name_ch(monst);
	    else
	    {
		sp = MESG(861);
		article = FALSE;
	    }
    }
    if (doart && article)
	sprintf(prbuf, MESG(862), vowelstr(sp));
    else
	prbuf[0] = '\0';
    plat_strlcat(prbuf, 256, sp);
    return prbuf;
}
