/* Copyright (c) 1980, 1981, 1982, Michael Toy, Ken Arnold, Glenn Wichman
 * X68000 port changes Copyright (c) 2026 YagenNankoz
 * BSD 3-clause; see LICENSE. */
/*
 * Read and execute the user commands
 *
 * @(#)command.c	4.31 (Berkeley) 4/6/82
 */

#include <curses.h>
#include <ctype.h>
#include "rogue.h"

/*
 * command:
 *	Process the user commands
 */
static char countch, direction, newcount = FALSE;
static long last_run_tick;

void x68k_command_reset(void)
{
    countch = direction = 0;
    newcount = FALSE;
    last_run_tick = 0;
}

command()
{
    register int ch;	/* int: X68K_KEY_F10 */
    register int ntimes = 1;			/* Number of player moves */

    /* Run/count cancel rule: a different key during run/count
     * cancels it and is consumed, without a turn.  The keep
     * key is the run direction, or for count the repeated
     * command (the saved direction for 'f'/Ctrl runs). */
    if (x68k_run_cancel(running ? runch :
			count ? (countch == 'f' ? direction : countch) : 0))
	return;
    /* Run pacing: one step per frame while
     * running (jump mode does not wait; count repetition is
     * not paced).  There is no vsync source in the library
     * headers, so a frame is approximated by a 20ms deadline
     * on the ONTIME centisecond clock. */
    if (running && !jump)
    {
	long now = plat_ticks();
	if (now - last_run_tick < 2)
	    x68k_delay_cs((int)(2 - (now - last_run_tick)));
	last_run_tick = plat_ticks();
    }
    if (on(player, ISHASTE))
	ntimes++;
    /*
     * Let the daemons start up
     */
    do_daemons(BEFORE);
    do_fuses(BEFORE);
    while (ntimes--)
    {
	/*
	 * these are illegal things for the player to be, so if any are
	 * set, someone's been poking in memeory
	 */
	if (on(player, ISSLOW|ISCANC|ISGREED|ISINVIS|ISMEAN|ISREGEN))
	    auto_save();

	look(TRUE);
	if (!running)
	    door_stop = FALSE;
	status();
	lastscore = purse;
	move(hero.y, hero.x);
	if (!((running || count) && jump))
	    refresh();			/* Draw screen */
	take = 0;
	after = TRUE;
	/*
	 * Read command or continue run
	 */
#ifdef WIZARD
	if (wizard)
	    noscore = TRUE;
#endif
	if (!no_command)
	{
	    if (running) ch = runch;
	    else if (count) ch = countch;
	    else
	    {
		x68k_log_seen();    /* pane log read up to here */
		ch = readchar();
		/* Erase the standing message, keeping it in
		 * the pane log.  Unconditional: mpos can be 0
		 * while a message still stands (prompt-answer
		 * paths clear it), and gating on it lost the
		 * latest message without recording it. */
		x68k_log_commit();
		msg(MESG(12));
	    }
	}
	else
	    ch = '.';
	if (no_command)
	{
	    if (--no_command == 0)
	    {
		player.t_flags |= ISRUN;
		msg(MESG(13));
	    }
	}
	else
	{
	    /*
	     * check for prefixes
	     */
	    if (ch < 128 && isdigit(ch))
	    {
		count = 0;
		newcount = TRUE;
		while (ch < 128 && isdigit(ch))
		{
		    count = count * 10 + (ch - '0');
		    ch = readchar();
		}
		countch = ch;
		/*
		 * turn off count for commands which don't make sense
		 * to repeat
		 */
		switch (ch) {
		    case 'h': case 'j': case 'k': case 'l':
		    case 'y': case 'u': case 'b': case 'n':
		    case 'H': case 'J': case 'K': case 'L':
		    case 'Y': case 'U': case 'B': case 'N':
		    case 'q': case 'r': case 's': case 'f':
		    case 't': case 'C': case 'I': case '.':
		    case 'z':
#ifdef WIZARD
		    case CTRL('D'): case CTRL('U'):
#endif
			break;
		    default:
			count = 0;
		}
	    }
	    switch (ch)
	    {
		when 'f':
		    if (!on(player, ISBLIND))
		    {
			door_stop = TRUE;
			firstmove = TRUE;
		    }
		    if (count && !newcount)
			ch = direction;
		    else
		    {
			x68k_dir_input(X68K_DIR_FPREFIX);
			ch = readchar();
			x68k_dir_input(FALSE);
		    }
		    switch (ch)
		    {
			case 'h': case 'j': case 'k': case 'l':
			case 'y': case 'u': case 'b': case 'n':
			    ch = toupper(ch);
		    }
		    direction = ch;
	    }
	    newcount = FALSE;
	    /*
	     * execute a command
	     */
	    if (count && !running)
		count--;
	    switch (ch)
	    {
		when '!': after = FALSE; msg(MESG(14));
		when 'h': do_move(0, -1);
		when 'j': do_move(1, 0);
		when 'k': do_move(-1, 0);
		when 'l': do_move(0, 1);
		when 'y': do_move(-1, -1);
		when 'u': do_move(-1, 1);
		when 'b': do_move(1, -1);
		when 'n': do_move(1, 1);
		when 'H': do_run('h');
		when 'J': do_run('j');
		when 'K': do_run('k');
		when 'L': do_run('l');
		when 'Y': do_run('y');
		when 'U': do_run('u');
		when 'B': do_run('b');
		when 'N': do_run('n');
		when 't':
		    if (!get_dir())
			after = FALSE;
		    else
			missile(delta.y, delta.x);
		when 'Q': after = FALSE; quit();
		when 'i': after = FALSE; inventory(pack, 0);
		when 'I': after = FALSE; picky_inven();
		when 'd': drop();
		when 'q': quaff();
		when 'r': read_scroll();
		when 'e': eat();
		when 'w': wield();
		when 'W': wear();
		when 'T': take_off();
		when 'P': ring_on();
		when 'R': ring_off();
		when 'o': option(); after = FALSE;
		when 'c': call(); after = FALSE;
		when '>': after = FALSE; d_level();
		when '<': after = FALSE; u_level();
		when '?': after = FALSE; help();
		when '/': after = FALSE; identify();
		when 's': search();
		when 'z':
		    if (get_dir())
			do_zap();
		    else
			after = FALSE;
		when 'D': after = FALSE; discovered();
		when CTRL('R') : after = FALSE; msg(huh);
		when '\177' :	/* DEL redraws; Ctrl-L is careful run east */
		    after = FALSE;
		    clearok(curscr,TRUE);
		    wrefresh(curscr);
		when 'v':
		    after = FALSE;
		    msg(MESG(15), release);
		when 'S':
		    after = FALSE;
		    save_game();
		when '.': ;			/* Rest command */
		when ' ': after = FALSE;	/* "Legal" illegal command */
		when '^':
		    after = FALSE;
		    if (get_dir()) {
			delta.y += hero.y;
			delta.x += hero.x;
			if (chat(delta.y, delta.x) != TRAP)
			    msg(MESG(16));
			else
			    msg(tr_name(flat(delta.y, delta.x) & F_TMASK));
		    }
		when CTRL('P') : after = FALSE; msg(huh);
#ifdef WIZARD
		when X68K_KEY_F10 :
		    after = FALSE;
		    if (wizard)
		    {
			wizard = FALSE;
			turn_see(TRUE);
			msg(MESG(17));
		    }
		    else
		    {
			/* X68000 port: wizard mode has no password.
			 * F10 toggles it, leaving Ctrl-P as the
			 * message recall; entering wizard mode is
			 * announced and sets noscore. */
			wizard = TRUE;
			noscore = TRUE;
			turn_see(FALSE);
			msg(MESG(18), dnum);
		    }
#endif
		when ESCAPE :	/* Escape */
		    door_stop = FALSE;
		    count = 0;
		    after = FALSE;
		otherwise :
		    after = FALSE;
#ifdef WIZARD
		    if (wizard) switch (ch)
		    {
			when '@': msg(MESG(19), hero.y, hero.x);
			when 'C': create_obj();
			when CTRL('I'): inventory(lvl_obj, 0);
			when CTRL('W'): whatis(FALSE);
			when CTRL('D'): level++; x68k_dig_wait(); new_level();
			when CTRL('U'):
			    /* do not go above level 1; the
			     * original let level reach 0 and below,
			     * where generation formulas assume a
			     * positive depth. */
			    if (level > 1)
			    {
				level--;
				x68k_dig_wait();
				new_level();
			    }
			when CTRL('F'): show_map();
			when CTRL('T'): teleport();
			when CTRL('E'): msg(MESG(20), food_left);
			when CTRL('A'): msg(MESG(21), inpack);
			when CTRL('C'): add_pass();
			when CTRL('X'): turn_see(on(player, SEEMONST));
			when CTRL('N'):
			{
			    register THING *item;

			    if ((item = get_item(MESG(22), STICK)) != NULL)
				item->o_charges = 10000;
			}
			when CTRL('H'):
			{
			    register int i;
			    register THING *obj;

			    for (i = 0; i < 9; i++)
				raise_level();
			    /*
			     * Give the rogue a sword (+1,+1)
			     */
			    obj = new_item();
			    obj->o_type = WEAPON;
			    obj->o_which = TWOSWORD;
			    init_weapon(obj, SWORD);
			    obj->o_hplus = 1;
			    obj->o_dplus = 1;
			    obj->o_count = 1;
			    obj->o_group = 0;
			    add_pack(obj, TRUE);
			    cur_weapon = obj;
			    /*
			     * And his suit of armor
			     */
			    obj = new_item();
			    obj->o_type = ARMOR;
			    obj->o_which = PLATE_MAIL;
			    obj->o_ac = -5;
			    obj->o_flags |= ISKNOW;
			    obj->o_count = 1;
			    obj->o_group = 0;
			    cur_armor = obj;
			    add_pack(obj, TRUE);
			}
			otherwise:
			    illcom(ch);
		    }
		    else
#endif
			illcom(ch);
	    }
	    /*
	     * turn off flags if no longer needed
	     */
	    if (!running)
		door_stop = FALSE;
	}
	/*
	 * If he ran into something to take, let him pick it up.
	 */
	if (take != 0)
	    pick_up(take);
	if (!running)
	    door_stop = FALSE;
	if (!after)
	    ntimes++;
    }
    do_daemons(AFTER);
    do_fuses(AFTER);
    if (ISRING(LEFT, R_SEARCH))
	search();
    else if (ISRING(LEFT, R_TELEPORT) && rnd(50) == 0)
	teleport();
    if (ISRING(RIGHT, R_SEARCH))
	search();
    else if (ISRING(RIGHT, R_TELEPORT) && rnd(50) == 0)
	teleport();
}

/*
 * illcom:
 *	What to do with an illegal command
 */
illcom(ch)
char ch;
{
    save_msg = FALSE;
    count = 0;
    msg(MESG(23), unctrl(ch));
    save_msg = TRUE;
}

/*
 * search:
 *	Player gropes about him to find hidden things.
 */
search()
{
    register int y, x;
    register char *fp;
    register int ey, ex;

    if (on(player, ISBLIND))
	return;
    ey = hero.y + 1;
    ex = hero.x + 1;
    for (y = hero.y - 1; y <= ey; y++)
	for (x = hero.x - 1; x <= ex; x++)
	{
	    if (y == hero.y && x == hero.x)
		continue;
	    fp = &flat(y, x);
	    if (!(*fp & F_REAL))
		switch (chat(y, x))
		{
		    case '|':
		    case '-':
			if (rnd(5) != 0)
			    break;
			chat(y, x) = DOOR;
			*fp |= F_REAL;
			count = running = FALSE;
			break;
		    case FLOOR:
			if (rnd(2) != 0)
			    break;
			chat(y, x) = TRAP;
			*fp |= F_REAL;
			count = running = FALSE;
			msg(MESG(24), terse ? MESG(25) : MESG(26), tr_name(*fp & F_TMASK));
			break;
		}
	}
}

/*
 * help:
 *	Give single character help, or the whole mess if he wants it
 */
help()
{
    register struct h_list *strp = helpstr;
    register int helpch;
    register int cnt;

    x68k_log_prompt();
    msg(MESG(27));
    helpch = readchar();
    mpos = 0;
    /*
     * If its not a *, print the right help string
     * or an error if he typed a funny character.
     */
    if (helpch != '*')
    {
	move(0, 0);
	while (strp->h_ch)
	{
	    if (strp->h_ch == helpch)
	    {
		msg(MESG(28), unctrl(strp->h_ch), strp->h_desc);
		break;
	    }
	    strp++;
	}
	if (strp->h_ch != helpch)
	    msg(MESG(29), unctrl(helpch));
	return;
    }
    /*
     * Here we print help for everything.
     * Then wait before we return to command mode
     */
    wclear(hw);
    plat_wset_cat(hw, PLAT_CAT_LIST);
    cnt = 0;
    while (strp->h_ch)
    {
	mvwaddstr(hw, cnt % (LINES - 1), cnt >= LINES - 1 ? COLS / 2 : 0,
		  unctrl(strp->h_ch));	/* current geometry */
	waddstr(hw, strp->h_desc);
	cnt++;
	strp++;
    }
    wmove(hw, LINES-1, 0);
    wprintw(hw, MESG(30));
    wrefresh(hw);
    wait_for(' ');
    clearok(stdscr, TRUE);
    refresh();
}

/*
 * identify:
 *	Tell the player what a certain thing is.
 */
identify()
{
    register char ch, *str;

    x68k_log_prompt();
    msg(MESG(31));
    ch = readchar();
    mpos = 0;
    if (ch == ESCAPE)
    {
	msg(MESG(32));
	return;
    }
    if (isupper(ch))
	str = monst_name_ch(ch);
    else switch (ch)
    {
	case '|':
	case '-':
	    str = MESG(33);
	when GOLD: str = MESG(34);
	when STAIRS : str = MESG(35);
	when DOOR: str = MESG(36);
	when FLOOR: str = MESG(37);
	when PLAYER: str = MESG(38);
	when PASSAGE: str = MESG(39);
	when TRAP: str = MESG(40);
	when POTION: str = MESG(41);
	when SCROLL: str = MESG(42);
	when FOOD: str = MESG(43);
	when WEAPON: str = MESG(44);
	when ' ': str = MESG(45);
	when ARMOR: str = MESG(46);
	when AMULET: str = MESG(47);
	when RING: str = MESG(48);
	when STICK: str = MESG(49);
	otherwise: str = MESG(50);
    }
    msg(MESG(51), unctrl(ch), str);
}

/*
 * d_level:
 *	He wants to go down a level
 */
d_level()
{
    if (chat(hero.y, hero.x) != STAIRS)
	msg(MESG(52));
    else
    {
	level++;
	x68k_dig_wait();
	new_level();
    }
}

/*
 * u_level:
 *	He wants to go up a level
 */
u_level()
{
    if (chat(hero.y, hero.x) == STAIRS)
	if (amulet)
	{
	    level--;
	    if (level == 0)
		total_winner();
	    x68k_dig_wait();
	    new_level();
	    msg(MESG(53));
	}
	else
	    msg(MESG(54));
    else
	msg(MESG(55));
}

/*
 * call:
 *	Allow a user to call a potion, scroll, or ring something
 */
call()
{
    register THING *obj;
    register char **guess, *elsewise;
    register bool *know;
    
    obj = get_item(MESG(56), CALLABLE);
    /*
     * Make certain that it is somethings that we want to wear
     */
    if (obj == NULL)
	return;
    switch (obj->o_type)
    {
	when RING:
	    guess = r_guess;
	    know = r_know;
	    elsewise = (r_guess[obj->o_which] != NULL ?
			r_guess[obj->o_which] : r_stones[obj->o_which]);
	when POTION:
	    guess = p_guess;
	    know = p_know;
	    elsewise = (p_guess[obj->o_which] != NULL ?
			p_guess[obj->o_which] : p_colors[obj->o_which]);
	when SCROLL:
	    guess = s_guess;
	    know = s_know;
	    elsewise = (s_guess[obj->o_which] != NULL ?
			s_guess[obj->o_which] : s_names[obj->o_which]);
	when STICK:
	    guess = ws_guess;
	    know = ws_know;
	    elsewise = (ws_guess[obj->o_which] != NULL ?
			ws_guess[obj->o_which] : ws_made[obj->o_which]);
	otherwise:
	    msg(MESG(57));
	    return;
    }
    if (know[obj->o_which])
    {
	msg(MESG(58));
	return;
    }
    x68k_log_prompt();
    if (!terse)
	addmsg(MESG(59));
    msg(MESG(60), elsewise);
    x68k_log_prompt();
    if (terse)
	msg(MESG(61));
    else
	msg(MESG(62));
    strcpy(prbuf, elsewise);
    if (guess[obj->o_which] != NULL)
    {
	free(guess[obj->o_which]);
	guess[obj->o_which] = NULL;
    }
    if (get_str(prbuf, stdscr) == NORM)
    {
	guess[obj->o_which] = malloc((unsigned int) strlen(prbuf) + 1);
	strcpy(guess[obj->o_which], prbuf);
    }
    mpos = 0;   /* answered prompt closed */
}
