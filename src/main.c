/* Copyright (c) 1980, 1981, 1982, Michael Toy, Ken Arnold, Glenn Wichman
 * X68000 port changes Copyright (c) 2026 YagenNankoz
 * BSD 3-clause; see LICENSE. */
/*
 * Exploring the dungeons of doom
 * Copyright (C) 1981 by Michael Toy, Ken Arnold, and Glenn Wichman
 * All rights reserved
 *
 * @(#)main.c	4.26 (Berkeley) 2/4/82
 *
 * X68000 port:
 *   - Unix machinery omitted (signals, passwd/HOME/ROGUEOPTS/SEED
 *     environment, shell escape, setuid score file).
 *   - Options persist in ROGUE52.OPT: all nine original
 *     options plus mono and the mesg/color definition file names.
 *     Startup order is options -> definitions -> game.  The
 *     persisted name is shown as the editable default.
 *   - Seed/dungeon number come from the Human68k clock.  A numeric
 *     command-line argument fixes the seed for the first game
 *     (reproducibility; such a game is not scored, so a
 *     fixed seed cannot manufacture a ranking record).
 *   - Death/quit/win show the persistent ranking
 *     and can start a new game in-process (2nd run) via
 *     longjmp + state reset.
 *   - Waiting displays: a loading title from
 *     startup until the
 *     name prompt, and the greeting shown while the first
 *     level is generated.  Descent shows the dig message
 *     (io.c x68k_dig_wait).
 */

#include <curses.h>
#include <setjmp.h>
#include "rogue.h"
#include "optfile.h"

static jmp_buf game_over_jmp;
static unsigned long arg_seed;
static int have_arg_seed;

/* Initial mi_prob values, snapshotted before the first init_*()
 * accumulates them into cumulative probabilities; restored before
 * every game so a 2nd run does not double-accumulate.  The ring
 * mi_worth base values are snapshotted the same way: init_stones()
 * adds the stone value onto them every game. */
static shint prob_things[NUMTHINGS], prob_s[MAXSCROLLS],
    prob_p[MAXPOTIONS], prob_r[MAXRINGS], prob_ws[MAXSTICKS];
static short worth_r[MAXRINGS];

static void snapshot_probs(void)
{
    int i;

    for (i = 0; i < NUMTHINGS; i++) prob_things[i] = things[i].mi_prob;
    for (i = 0; i < MAXSCROLLS; i++) prob_s[i] = s_magic[i].mi_prob;
    for (i = 0; i < MAXPOTIONS; i++) prob_p[i] = p_magic[i].mi_prob;
    for (i = 0; i < MAXRINGS; i++) prob_r[i] = r_magic[i].mi_prob;
    for (i = 0; i < MAXSTICKS; i++) prob_ws[i] = ws_magic[i].mi_prob;
    for (i = 0; i < MAXRINGS; i++) worth_r[i] = r_magic[i].mi_worth;
}

static void restore_probs(void)
{
    int i;

    for (i = 0; i < NUMTHINGS; i++) things[i].mi_prob = prob_things[i];
    for (i = 0; i < MAXSCROLLS; i++) s_magic[i].mi_prob = prob_s[i];
    for (i = 0; i < MAXPOTIONS; i++) p_magic[i].mi_prob = prob_p[i];
    for (i = 0; i < MAXRINGS; i++) r_magic[i].mi_prob = prob_r[i];
    for (i = 0; i < MAXSTICKS; i++) ws_magic[i].mi_prob = prob_ws[i];
    for (i = 0; i < MAXRINGS; i++) r_magic[i].mi_worth = worth_r[i];
}

void x68k_game_over(void)
{
    longjmp(game_over_jmp, 1);
}

/*
 * x68k_apply_mode:
 *	Set the current game's mode and geometry.  The mode
 *	number matches the ranking division: bit 0 is wide
 *	(96x31 with a 4x4 grid instead of 80x24 with 3x3) and
 *	bit 1 is slime.  Called at every new-game boundary
 *	with the persisted wide/slime options, and by the save
 *	restore with the mode recorded in the save, so a
 *	restored game keeps the ranking division it started
 *	in even if the options have changed since.  The
 *	option values and the current mode are separate so
 *	that answering No to the restart question keeps the
 *	current game in its old mode while the option already
 *	holds the new one.  (The slime option itself still
 *	governs newly created monsters; only the ranking
 *	division is fixed at game start.)
 */
void x68k_apply_mode(int mode)
{
    wide_mode = (mode & 1) ? 1 : 0;
    slime_mode = (mode & 2) ? 1 : 0;
    grid_n = wide_mode ? 4 : 3;
    nrooms = grid_n * grid_n;
    /* pane is display only: it never enters the ranking
     * division or the save, and wide games keep the wide
     * geometry whether pane is on or not */
    plat_set_geometry(wide_mode ? PLAT_GEOM_WIDE
		      : pane_opt ? PLAT_GEOM_PANE
				 : PLAT_GEOM_NORMAL);
    plat_pane_show(0);   /* status() shows it in game */
}

/*
 * reset_state:
 *	Return all per-game state to its initial values so a new game
 *	can start in the same process.  Options (terse/jump/step/
 *	askme/passgo/slime), fruit, file_name and whoami survive; they
 *	are owned by the option file (ROGUE52.OPT).
 */
static void reset_state(void)
{
    register THING *tp, *next_tp;
    register int i;

    for (tp = mlist; tp != NULL; tp = next_tp)
    {
	next_tp = next(tp);
	free_list(tp->t_pack);
    }
    free_list(mlist);
    free_list(lvl_obj);
    free_list(pack);
    pack_ch_clear();	/* fixed pack letters */
    cur_armor = cur_weapon = NULL;
    cur_ring[LEFT] = cur_ring[RIGHT] = NULL;
    total = 0;

    for (i = 0; i < MAXSCROLLS; i++)
    {
	if (s_guess[i]) free(s_guess[i]);
	if (s_names[i]) free(s_names[i]);
	s_guess[i] = s_names[i] = NULL;
	s_know[i] = FALSE;
    }
    for (i = 0; i < MAXPOTIONS; i++)
    {
	if (p_guess[i]) free(p_guess[i]);
	p_guess[i] = NULL;
	p_know[i] = FALSE;
    }
    for (i = 0; i < MAXRINGS; i++)
    {
	if (r_guess[i]) free(r_guess[i]);
	r_guess[i] = NULL;
	r_know[i] = FALSE;
    }
    for (i = 0; i < MAXSTICKS; i++)
    {
	if (ws_guess[i]) free(ws_guess[i]);
	ws_guess[i] = NULL;
	ws_know[i] = FALSE;
    }

    memset(&player, 0, sizeof(player));
    memset(rooms, 0, MAXROOMS * sizeof(struct room));
    memset(passages, 0, MAXPASS * sizeof(struct room));
    memset(_pnum, 0, MAXLINES * MAXCOLS);
    for (i = 0; i < MAXPASS; i++)
	passages[i].r_flags = ISGONE | ISDARK;
    for (i = 0; i < MAXLINES * MAXCOLS; i++)
	_monst[i] = NULL;
    oldrp = NULL;
    oldpos.x = oldpos.y = delta.x = delta.y = 0;

    {
	static struct stats init_stats = { 16, 0, 1, 10, 12, "1d4", 12 };
	max_stats = init_stats;
    }
    strcpy(monsters['F' - 'A'].m_stats.s_dmg, "%%%d0");
    restore_probs();

    after = FALSE;
    amulet = FALSE;
    door_stop = FALSE;
    firstmove = FALSE;
    in_shell = FALSE;
    noscore = FALSE;
    playing = TRUE;
    running = FALSE;
    save_msg = TRUE;
    wizard = FALSE;
    take = 0;
    runch = 0;
    huh[0] = '\0';
    max_level = 0;
    ntraps = 0;
    level = 1;
    purse = 0;
    mpos = 0;
    no_move = 0;
    no_command = 0;
    inpack = 0;
    lastscore = -1;
    no_food = 0;
    count = 0;
    fung_hit = 0;
    quiet = 0;
    food_left = 0;
    group = 2;
    hungry_state = 0;
    fd = -1;

    x68k_monsters_reset();
    x68k_reset_daemons();
    x68k_daemons_reset();
    x68k_things_reset();
    x68k_command_reset();
    x68k_status_reset();
    x68k_input_reset();
    plat_set_auto_map_cat(TRUE);
}

/*
 * main:
 *	The main program, of course
 */
main(argc, argv)
int argc;
char **argv;
{
    int first = TRUE;
    int have_seed = FALSE;

    /* Arguments: [--]key=value sets any option for this
     * process only (overriding ROGUE52.OPT, never written
     * back), a bare number is the fixed seed for the first
     * game, -h prints usage.  Parsed and validated before
     * the display comes up so errors reach the console;
     * applied after the option file is read, below. */
    {
	int rc = optfile_parse_args(argc, argv, &arg_seed, &have_seed);
	if (rc != 0)
	    return rc < 0 ? 1 : 0;
    }
    have_arg_seed = have_seed;
    /* Built-in defaults first, then the option file (created with
     * the defaults if missing), then the definition files the
     * options name.  A definition file that cannot be opened
     * leaves the built-in defaults in place (silent
     * fallback).  The fruit name starts as the built-in
     * default; an option-file fruit value overrides it, and
     * if the option file does not set one, the definition
     * file's value (MESG(2) after mesg_load) becomes the
     * default instead. */
    mesg_init();
    color_init();
    strcpy(fruit, MESG(2));
    strcpy(file_name, OPTFILE_DEFAULT_SAVE);
    strcpy(mesg_file_name, MESG_DEFAULT_FILE);
    strcpy(color_file_name, COLOR_DEFAULT_FILE);
    strcpy(bg_file_name, PLAT_BG_DEFAULT_FILE);
    home[0] = '\0';
    whoami[0] = '\0';
    /* bring the display up first and show the
     * loading title while the option/definition files are
     * read, instead of leaving Human68k console residue on
     * screen.  The title uses the built-in default text;
     * a definition file may restyle it for later redraws.
     * The save offer / name prompt overwrites it. */
    initscr();
    setup();
    hw = newwin(LINES, COLS, 0, 0);
    plat_wset_cat(stdscr, PLAT_CAT_PROMPT);
    mvaddstr(0, 0, MESG(890));
    refresh();
    optfile_load();
    /* command-line options override the option file for
     * this process (mode, definition files, name, ...);
     * they are not written back (see optfile.c) */
    optfile_apply_cmdline();
    /* geometry follows the wide option (and
     * the ranking division the slime option); redraw the
     * loading title in the new geometry.  A restored save
     * may still switch the mode to its own (see save.c);
     * declining it keeps the option mode. */
    x68k_apply_mode((wide ? 1 : 0) | (slime_opt ? 2 : 0));
    clear();
    plat_wset_cat(stdscr, PLAT_CAT_PROMPT);
    mvaddstr(0, 0, MESG(890));
    refresh();
    mesg_load(mesg_file_name);
    if (!optfile_fruit_explicit())
	strcpy(fruit, MESG(2));
    color_load(color_file_name);
    plat_set_monochrome(mono);
    (void)plat_bg_configure(panebg_opt, bg_file_name);
    snapshot_probs();

    /* --score: show the ranking board for the mode in
     * force (option file plus command-line wide/slime)
     * and exit without starting a game */
    if (optfile_show_score())
    {
	plat_pane_show(0);
	x68k_show_ranking();
	endwin();
	return 0;
    }

    for (;;)
    {
	int restored = FALSE;

	/* every new game takes the persisted wide/slime
	 * options (this is where a No answer at the options
	 * screen takes effect, and where a restored game in
	 * the other mode hands back to the options).  The
	 * first iteration may still be overridden by a
	 * restored save's recorded mode. */
	x68k_apply_mode((wide ? 1 : 0) | (slime_opt ? 2 : 0));
	x68k_log_clear();
	reset_state();
	if (first && have_arg_seed)
	    noscore = TRUE;	/* fixed seed, no record */

	/* offer to restore a saved game, once at startup.
	 * Declining keeps the save; a damaged save is reported and
	 * kept, and a new game starts either way. */
	if (first && x68k_save_offer() == 1)
	    restored = TRUE;
	if (restored && whoami[0] == '\0')
	    /* the save carried no explicit name (unset, or a
	     * version 1 save with no name option set) and
	     * there is no prompt on this path: use the
	     * definition's default for this game */
	    strcpy(whoami, MESG(5));

	if (!restored)
	{
	/* name input (previous name is the default on a 2nd run) */
	clear();
	plat_wset_cat(stdscr, PLAT_CAT_PROMPT);
	if (whoami[0])
	    mvprintw(0, 0, MESG(3), whoami);
	else
	    mvaddstr(0, 0, MESG(4));
	refresh();
	{
	    char old_name[MAXSTR];
	    strcpy(old_name, whoami);
	    get_str(whoami, stdscr);
	    if (whoami[0] == '\0') {
		/* nothing typed and no stored default: play
		 * under the definition's default name, but
		 * leave the option unset so the prompt asks
		 * again next time */
		strcpy(whoami, MESG(5));
	    } else if (strcmp(old_name, whoami) != 0) {
		/* the name is a persistent option: typing a
		 * different one at the prompt makes it
		 * explicit and writes it back (failure is
		 * silent here; the game continues) */
		optfile_name_mark_explicit();
		optfile_save();
	    }
	}

	if (first && have_arg_seed)
	    seed = arg_seed;
	else
	    seed = x68k_seed();
	dnum = (int)(seed & 0x7fffffff);

	/* Show the greeting while the level is generated,
	 * instead of leaving the name prompt frozen.  The same
	 * greeting is then posted as the first message below. */
	clear();
	plat_wset_cat(stdscr, PLAT_CAT_MSG);
	{
	    /* a user definition can make the greeting wider
	     * than the screen; cut it at the row width instead
	     * of wrapping it onto the map row */
	    char buf[97];
	    plat_format(buf, COLS, MESG(6), whoami);
	    mvaddstr(0, 0, buf);
	}
	refresh();
	init_player();
	init_things();
	init_names();
	init_colors();
	init_stones();
	init_materials();
	new_level();
	mpos = 0;
	msg(MESG(6), whoami);

	start_daemon(doctor, 0, AFTER);
	fuse(swander, 0, WANDERTIME, AFTER);
	start_daemon(stomach, 0, AFTER);
	start_daemon(runners, 0, AFTER);

	oldpos = hero;
	oldrp = roomin(&hero);
	}	/* if (!restored) */

	if (setjmp(game_over_jmp) == 0)
	{
	    while (playing)
		command();
	}
	first = FALSE;
	if (!x68k_restart)
	    break;
	x68k_restart = FALSE;
    }
    endwin();
    return 0;
}

/*
 * endit:
 *	Exit the program abnormally.
 */
endit()
{
    fatal(MESG(7));
}

/*
 * fatal:
 *	Exit the program, printing a message.
 */
fatal(s)
char *s;
{
    plat_set_auto_map_cat(FALSE);
    clear();
    plat_set_text_rows(stdscr, 1UL << (LINES - 2));
    move(LINES - 2, 0);
    printw(MESG(8), s);
    refresh();
    endwin();
    exit(0);
}

/*
 * rnd:
 *	Pick a very random number.
 */
rnd(range)
register int range;
{
    return range == 0 ? 0 : (int)(RN % (unsigned)range);
}

/*
 * roll:
 *	Roll a number of dice
 */
roll(number, sides)
register int number, sides;
{
    register int dtotal = 0;

    while (number--)
	dtotal += rnd(sides) + 1;
    return dtotal;
}

/*
 * quit:
 *	Have player make certain, then exit.
 */
quit()
{
    register int oy, ox;

    getyx(curscr, oy, ox);
    x68k_log_prompt();
    msg(MESG(9));
    if (readchar() == 'y')
    {
	plat_pane_show(0);   /* full-screen text, as in rip.c:
				otherwise the quit message lands
				on the map and the press-space
				line (logical status row) is
				skipped by the pane shift */
	plat_set_auto_map_cat(FALSE);
	clear();
	plat_set_text_rows(stdscr, 1UL << (LINES - 2));
	plat_wset_cat(stdscr, PLAT_CAT_LIST);
	mvprintw(LINES - 2, 0, MESG(10), purse);
	plat_wset_cat(stdscr, PLAT_CAT_PROMPT);
	mvaddstr(LINES - 1, 0, MESG(11));
	refresh();
	wait_for(' ');
	score(purse, 1, 0);
	x68k_game_over();
    }
    else
    {
	x68k_log_discard();
	msg("");	/* erase the prompt; do not log it */
	status();
	move(oy, ox);
	refresh();
	mpos = 0;
	count = 0;
    }
}

/*
 * leave:
 *	Leave quickly, but curteously
 */
leave()
{
    if (!_endwin)
	endwin();
    exit(0);
}
