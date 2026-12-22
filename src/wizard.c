/* Copyright (c) 1980, 1981, 1982, Michael Toy, Ken Arnold, Glenn Wichman
 * X68000 port changes Copyright (c) 2026 YagenNankoz
 * BSD 3-clause; see LICENSE. */
/*
 * Special wizard commands (some of which are also non-wizard commands
 * under strange circumstances)
 *
 * @(#)wizard.c	4.14 (Berkeley) 1/26/82
 */

#include <curses.h>
#include <ctype.h>
#include "rogue.h"

/*
 * whatis:
 *	What a certin object is
 */
whatis(insist)
bool insist;
{
    register THING *obj;

    if (pack == NULL)
    {
	msg(MESG(865));
	return;
    }

    for (;;)
	if ((obj = get_item(MESG(866), 0)) == NULL && insist)
	    msg(MESG(867));
	else
	    break;

    if (!insist && obj == NULL)
	return;

    switch (obj->o_type)
    {
	when SCROLL:
	    s_know[obj->o_which] = TRUE;
	    if (s_guess[obj->o_which])
	    {
		free(s_guess[obj->o_which]);
		s_guess[obj->o_which] = NULL;
	    }
	when POTION:
	    p_know[obj->o_which] = TRUE;
	    if (p_guess[obj->o_which])
	    {
		free(p_guess[obj->o_which]);
		p_guess[obj->o_which] = NULL;
	    }
	when STICK:
	    ws_know[obj->o_which] = TRUE;
	    obj->o_flags |= ISKNOW;
	    if (ws_guess[obj->o_which])
	    {
		free(ws_guess[obj->o_which]);
		ws_guess[obj->o_which] = NULL;
	    }
	when WEAPON:
	case ARMOR:
	    obj->o_flags |= ISKNOW;
	when RING:
	    r_know[obj->o_which] = TRUE;
	    obj->o_flags |= ISKNOW;
	    if (r_guess[obj->o_which])
	    {
		free(r_guess[obj->o_which]);
		r_guess[obj->o_which] = NULL;
	    }
    }
    msg(inv_name(obj, FALSE));
}

#ifdef WIZARD
int discard();

/*
 * create_obj:
 *	Wizard command for getting anything he wants
 *
 * The type and which inputs are validated against the
 * per-type tables before use: an out-of-range which would
 * index past them (e.g. a scroll with which 18, 'i', reads
 * past s_names/s_magic).  Invalid input is rejected and
 * re-prompted; ESC or Ctrl-G cancels and nothing is
 * created.  Valid types are the nine item glyphs; the
 * which range is the per-type table size (food 0-1:
 * ration/fruit; amulet and gold take 0 only, their which
 * is unused).  The prompt says (0-f) for every type.
 */
static int
create_obj_max(type)
register int type;
{
    switch (type)
    {
	when SCROLL: return MAXSCROLLS;
	when POTION: return MAXPOTIONS;
	when WEAPON: return MAXWEAPONS;
	when ARMOR: return MAXARMORS;
	when RING: return MAXRINGS;
	when STICK: return MAXSTICKS;
	when FOOD: return 2;
	when AMULET: return 1;
	when GOLD: return 1;
	otherwise: return 0;
    }
}

create_obj()
{
    register THING *obj;
    register char ch, bless;
    register int which, max, bad;

    obj = new_item();
    bad = 0;
    for (;;)
    {
	if (bad)
	{
	    addmsg(MESG(23), unctrl(bad));
	    addmsg(" ");
	    bad = 0;
	}
	x68k_log_prompt();
	msg(MESG(868));
	ch = readchar();
	mpos = 0;
	if (ch == ESCAPE || ch == CTRL('G'))
	{
	    discard(obj);
	    x68k_log_discard();
	    msg("");
	    return;
	}
	if (create_obj_max(ch) > 0)
	    break;
	bad = ch;
    }
    obj->o_type = ch;
    max = create_obj_max(ch);
    for (;;)
    {
	if (bad)
	{
	    addmsg(MESG(23), unctrl(bad));
	    addmsg(" ");
	    bad = 0;
	}
	x68k_log_prompt();
	msg(MESG(869), obj->o_type);
	ch = readchar();
	mpos = 0;
	if (ch == ESCAPE || ch == CTRL('G'))
	{
	    discard(obj);
	    x68k_log_discard();
	    msg("");
	    return;
	}
	if (ch >= '0' && ch <= '9')
	    which = ch - '0';
	else if (ch >= 'a' && ch <= 'f')
	    which = ch - 'a' + 10;
	else if (ch >= 'A' && ch <= 'F')
	    which = ch - 'A' + 10;
	else
	    which = -1;
	if (which >= 0 && which < max)
	    break;
	bad = ch;
    }
    obj->o_which = which;
    obj->o_group = 0;
    obj->o_count = 1;
    mpos = 0;
    if (obj->o_type == WEAPON || obj->o_type == ARMOR)
    {
	x68k_log_prompt();
	msg(MESG(870));
	bless = readchar();
	mpos = 0;
	if (bless == '-')
	    obj->o_flags |= ISCURSED;
	if (obj->o_type == WEAPON)
	{
	    init_weapon(obj, obj->o_which);
	    if (bless == '-')
		obj->o_hplus -= rnd(3)+1;
	    if (bless == '+')
		obj->o_hplus += rnd(3)+1;
	}
	else
	{
	    obj->o_ac = a_class[obj->o_which];
	    if (bless == '-')
		obj->o_ac += rnd(3)+1;
	    if (bless == '+')
		obj->o_ac -= rnd(3)+1;
	}
    }
    else if (obj->o_type == RING)
	switch (obj->o_which)
	{
	    case R_PROTECT:
	    case R_ADDSTR:
	    case R_ADDHIT:
	    case R_ADDDAM:
		x68k_log_prompt();
		msg(MESG(871));
		bless = readchar();
		mpos = 0;
		if (bless == '-')
		    obj->o_flags |= ISCURSED;
		obj->o_ac = (bless == '-' ? -1 : rnd(2) + 1);
	    when R_AGGR:
	    case R_TELEPORT:
		obj->o_flags |= ISCURSED;
	}
    else if (obj->o_type == STICK)
	fix_stick(obj);
    else if (obj->o_type == GOLD)
    {
	x68k_log_prompt();
	msg(MESG(872));
	get_num(&obj->o_goldval, stdscr);
    }
    add_pack(obj, FALSE);
}
#endif

/*
 * telport:
 *	Bamf the hero someplace else
 */
teleport()
{
    register int rm;
    coord c;

    mvaddch(hero.y, hero.x, chat(hero.y, hero.x));
    do
    {
	rm = rnd_room();
	rnd_pos(&rooms[rm], &c);
    } until (step_ok(winat(c.y, c.x)));
    if (&rooms[rm] != proom)
    {
	leave_room(&hero);
	hero = c;
	enter_room(&hero);
    }
    else
    {
	hero = c;
	look(TRUE);
    }
    mvaddch(hero.y, hero.x, PLAYER);
    /*
     * turn off ISHELD in case teleportation was done while fighting
     * a Fungi
     */
    if (on(player, ISHELD)) {
	player.t_flags &= ~ISHELD;
	fung_hit = 0;
	strcpy(monsters['F'-'A'].m_stats.s_dmg, "000d0");
    }
    no_move = 0;
    count = 0;
    running = FALSE;
    return rm;
}

#ifdef WIZARD
/*
 * show_map:
 *	Print out the map for the wizard
 */
show_map()
{
    register int y, x, real;

    wclear(hw);
    plat_wset_cat(hw, PLAT_CAT_LIST);
    for (y = 1; y < LINES - 1; y++)
	for (x = 0; x < COLS; x++)
	{
	    if (!(real = flat(y, x) & F_REAL))
		wstandout(hw);
	    wmove(hw, y, x);
	    waddch(hw, chat(y, x));
	    if (!real)
		wstandend(hw);
	}
    show_win(hw, MESG(873));
}
#endif
