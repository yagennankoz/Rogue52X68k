/* Copyright (c) 1980, 1981, 1982, Michael Toy, Ken Arnold, Glenn Wichman
 * X68000 port changes Copyright (c) 2026 YagenNankoz
 * BSD 3-clause; see LICENSE. */
/*
 * Contains functions for dealing with things like potions, scrolls,
 * and other items.
 *
 * @(#)things.c	4.26 (Berkeley) 5/18/82
 */

#include <curses.h>
#include <ctype.h>
#include "rogue.h"

/*
 * inv_name:
 *	Return the name of something as it would appear in an
 *	inventory.
 */
char *
inv_name(obj, drop)
register THING *obj;
register bool drop;
{
    /* The whole item name is one template definition
     * (923-951), chosen by category and identification state,
     * with singular/plural variants where the English default
     * needs them.  Arguments are positional (%1$d is always the
     * count; see mesg.c for the rest), so a definition file
     * decides the word order (the Japanese definitions put
     * the count first: "n-hon no 'xxxx' to iu makimono"). */
    switch (obj->o_type)
    {
	when SCROLL:
	    if (s_know[obj->o_which])
		sprintf(prbuf, (obj->o_count == 1 ? MESG(925) : MESG(926)),
		    obj->o_count, s_magic[obj->o_which].mi_name);
	    else if (s_guess[obj->o_which])
		sprintf(prbuf, (obj->o_count == 1 ? MESG(927) : MESG(928)),
		    obj->o_count, s_guess[obj->o_which]);
	    else
		sprintf(prbuf, (obj->o_count == 1 ? MESG(923) : MESG(924)),
		    obj->o_count, s_names[obj->o_which]);
	when POTION:
	    if (p_know[obj->o_which])
		sprintf(prbuf, (obj->o_count == 1 ? MESG(931) : MESG(932)),
		    obj->o_count, p_magic[obj->o_which].mi_name,
		    p_colors[obj->o_which]);
	    else if (p_guess[obj->o_which])
		sprintf(prbuf, (obj->o_count == 1 ? MESG(933) : MESG(934)),
		    obj->o_count, p_guess[obj->o_which],
		    p_colors[obj->o_which]);
	    else
		sprintf(prbuf, (obj->o_count == 1 ? MESG(929) : MESG(930)),
		    obj->o_count, vowelstr(p_colors[obj->o_which]),
		    p_colors[obj->o_which]);
	when FOOD:
	    if (obj->o_which == 1)
		sprintf(prbuf, (obj->o_count == 1 ? MESG(935) : MESG(936)),
		    obj->o_count, vowelstr(fruit), fruit);
	    else
		sprintf(prbuf, (obj->o_count == 1 ? MESG(937) : MESG(938)),
		    obj->o_count);
	when WEAPON:
	    if (obj->o_flags & ISKNOW)
		sprintf(prbuf, (obj->o_count == 1 ? MESG(941) : MESG(942)),
		    obj->o_count, vowelstr(w_names[obj->o_which]),
		    num(obj->o_hplus, obj->o_dplus, WEAPON),
		    w_names[obj->o_which]);
	    else
		sprintf(prbuf, (obj->o_count == 1 ? MESG(939) : MESG(940)),
		    obj->o_count, vowelstr(w_names[obj->o_which]),
		    w_names[obj->o_which]);
	when ARMOR:
	    if (obj->o_flags & ISKNOW)
		sprintf(prbuf, MESG(944), obj->o_count,
		    num(a_class[obj->o_which] - obj->o_ac, 0, ARMOR),
		    a_names[obj->o_which],
		    terse ? "" : MESG(524), obj->o_ac);
	    else
		sprintf(prbuf, MESG(943), obj->o_count,
		    a_names[obj->o_which]);
	when AMULET:
	    sprintf(prbuf, MESG(945), obj->o_count);
	when STICK:
	    if (ws_know[obj->o_which])
		sprintf(prbuf, MESG(948), obj->o_count,
		    ws_magic[obj->o_which].mi_name, charge_str(obj),
		    ws_made[obj->o_which], ws_type[obj->o_which],
		    vowelstr(ws_type[obj->o_which]));
	    else if (ws_guess[obj->o_which])
		sprintf(prbuf, MESG(947), obj->o_count,
		    ws_guess[obj->o_which], ws_made[obj->o_which],
		    ws_type[obj->o_which],
		    vowelstr(ws_type[obj->o_which]));
	    else
		sprintf(prbuf, MESG(946), obj->o_count,
		    vowelstr(ws_made[obj->o_which]),
		    ws_made[obj->o_which], ws_type[obj->o_which]);
	when RING:
	    if (r_know[obj->o_which])
		sprintf(prbuf, MESG(951), obj->o_count, ring_num(obj),
		    r_magic[obj->o_which].mi_name,
		    r_stones[obj->o_which]);
	    else if (r_guess[obj->o_which])
		sprintf(prbuf, MESG(950), obj->o_count,
		    r_guess[obj->o_which], r_stones[obj->o_which]);
	    else
		sprintf(prbuf, MESG(949), obj->o_count,
		    vowelstr(r_stones[obj->o_which]),
		    r_stones[obj->o_which]);
#ifdef WIZARD
	otherwise:
	    debug(MESG(535), unctrl(obj->o_type));
	    sprintf(prbuf, MESG(536), unctrl(obj->o_type));
#endif
    }
    if (obj == cur_armor)
	plat_strlcat(prbuf, 256, MESG(537));
    if (obj == cur_weapon)
	plat_strlcat(prbuf, 256, MESG(538));
    if (obj == cur_ring[LEFT])
	plat_strlcat(prbuf, 256, MESG(539));
    else if (obj == cur_ring[RIGHT])
	plat_strlcat(prbuf, 256, MESG(540));
    /* ASCII only: a Shift_JIS lead byte is not a letter
     * here (and is negative as a signed char). */
    if (drop && prbuf[0] >= 'A' && prbuf[0] <= 'Z')
	prbuf[0] = tolower(prbuf[0]);
    else if (!drop && *prbuf >= 'a' && *prbuf <= 'z')
	*prbuf = toupper(*prbuf);
    return prbuf;
}

/*
 * drop:
 *	Put something down
 */
drop()
{
    register char ch;
    register THING *nobj, *op;

    ch = chat(hero.y, hero.x);
    if (ch != FLOOR && ch != PASSAGE)
    {
	after = FALSE;
	msg(MESG(541));
	return;
    }
    if ((op = get_item(MESG(542), 0)) == NULL)
	return;
    if (!dropcheck(op))
	return;
    /*
     * Take it out of the pack
     */
    if (op->o_count >= 2 && op->o_type != WEAPON)
    {
	op->o_count--;
	nobj = new_item();
	*nobj = *op;
	nobj->o_count = 1;
	nobj->o_packch = 0;	/* split copy has no letter */
	op = nobj;
	if (op->o_group != 0)
		inpack++;
    }
    else
    {
	pack_ch_release(op);	/* release its pack letter */
	detach(pack, op);
    }
    inpack--;
    /*
     * Link it into the level object list
     */
    attach(lvl_obj, op);
    chat(hero.y, hero.x) = op->o_type;
    flat(hero.y, hero.x) |= F_DROPPED;
    op->o_pos = hero;
    if (op->o_type == AMULET)
	amulet = FALSE;
    msg(MESG(543), inv_name(op, TRUE));
}

/*
 * dropcheck:
 *	Do special checks for dropping or unweilding|unwearing|unringing
 */
dropcheck(op)
register THING *op;
{
    if (op == NULL)
	return TRUE;
    if (op != cur_armor && op != cur_weapon
	&& op != cur_ring[LEFT] && op != cur_ring[RIGHT])
	    return TRUE;
    if (op->o_flags & ISCURSED)
    {
	msg(MESG(544));
	return FALSE;
    }
    if (op == cur_weapon)
	cur_weapon = NULL;
    else if (op == cur_armor)
    {
	waste_time();
	cur_armor = NULL;
    }
    else
    {
	cur_ring[op == cur_ring[LEFT] ? LEFT : RIGHT] = NULL;
	switch (op->o_which)
	{
	    case R_ADDSTR:
		chg_str(-op->o_ac);
		break;
	    case R_SEEINVIS:
		unsee();
		extinguish(unsee);
		break;
	}
    }
    return TRUE;
}

/*
 * new_thing:
 *	Return a new thing
 */
static bool got_genocide = FALSE;

THING *
new_thing()
{
    register THING *cur;
    register int j, k;

    cur = new_item();
    cur->o_hplus = cur->o_dplus = 0;
    cur->o_damage = cur->o_hurldmg = "0d0";
    cur->o_ac = 11;
    cur->o_count = 1;
    cur->o_group = 0;
    cur->o_flags = 0;
    /*
     * Decide what kind of object it will be
     * If we haven't had food for a while, let it be food.
     */
    switch (no_food > 3 ? 2 : pick_one(things, NUMTHINGS))
    {
	when 0:
	    cur->o_type = POTION;
	    cur->o_which = pick_one(p_magic, MAXPOTIONS);
	when 1:
	    cur->o_type = SCROLL;
	    cur->o_which = pick_one(s_magic, MAXSCROLLS);
	    /*
	     * Only one genocide scroll allowed per game, so if it's
	     * the second one, then turn it into a identify scroll
	     */
	    if (cur->o_which == S_GENOCIDE)
		if (got_genocide)
		    cur->o_which = S_IDENT;
		else
		    got_genocide = TRUE;
	when 2:
	    no_food = 0;
	    cur->o_type = FOOD;
	    if (rnd(10) != 0)
		cur->o_which = 0;
	    else
		cur->o_which = 1;
	when 3:
	    cur->o_type = WEAPON;
	    cur->o_which = rnd(MAXWEAPONS);
	    init_weapon(cur, cur->o_which);
	    if ((k = rnd(100)) < 10)
	    {
		cur->o_flags |= ISCURSED;
		cur->o_hplus -= rnd(3) + 1;
	    }
	    else if (k < 15)
		cur->o_hplus += rnd(3) + 1;
	when 4:
	    cur->o_type = ARMOR;
	    for (j = 0, k = rnd(100); j < MAXARMORS; j++)
		if (k < a_chances[j])
		    break;
#ifdef WIZARD
	    if (j == MAXARMORS)
	    {
		debug(MESG(545), k);
		j = 0;
	    }
#endif
	    cur->o_which = j;
	    cur->o_ac = a_class[j];
	    if ((k = rnd(100)) < 20)
	    {
		cur->o_flags |= ISCURSED;
		cur->o_ac += rnd(3) + 1;
	    }
	    else if (k < 28)
		cur->o_ac -= rnd(3) + 1;
	when 5:
	    cur->o_type = RING;
	    cur->o_which = pick_one(r_magic, MAXRINGS);
	    switch (cur->o_which)
	    {
		when R_ADDSTR:
		case R_PROTECT:
		case R_ADDHIT:
		case R_ADDDAM:
		    if ((cur->o_ac = rnd(3)) == 0)
		    {
			cur->o_ac = -1;
			cur->o_flags |= ISCURSED;
		    }
		when R_AGGR:
		case R_TELEPORT:
		    cur->o_flags |= ISCURSED;
	    }
	when 6:
	    cur->o_type = STICK;
	    cur->o_which = pick_one(ws_magic, MAXSTICKS);
	    fix_stick(cur);
#ifdef WIZARD
	otherwise:
	    debug(MESG(546));
	    wait_for(' ');
#endif
    }
    return cur;
}

/*
 * pick_one:
 *	Pick an item out of a list of nitems possible magic items
 */
pick_one(magic, nitems)
register struct magic_item *magic;
int nitems;
{
    register struct magic_item *end;
    register int i;
    register struct magic_item *start;

    start = magic;
    for (end = &magic[nitems], i = rnd(100); magic < end; magic++)
	if (i < magic->mi_prob)
	    break;
    if (magic == end)
    {
#ifdef WIZARD
	if (wizard)
	{
	    msg(MESG(547), i, nitems);
	    for (magic = start; magic < end; magic++)
		msg(MESG(548), magic->mi_name, magic->mi_prob);
	}
#endif
	magic = start;
    }
    return magic - start;
}

/*
 * discovered:
 *	list what the player has discovered in this game of a certain type
 */
static int line_cnt = 0;

static bool newpage = FALSE;

void x68k_things_reset(void)
{
    got_genocide = FALSE;
    line_cnt = 0;
    newpage = FALSE;
}

static char *lastfmt, *lastarg;

discovered()
{
    register char ch;
    register bool disc_list;

    do {
	disc_list = FALSE;
	x68k_log_prompt();
	if (!terse)
	    addmsg(MESG(549));
	addmsg(MESG(550));
	if (!terse)
	    addmsg(MESG(551));
	msg(MESG(552));
	ch = readchar();
	switch (ch)
	{
	    case ESCAPE:
		msg(MESG(553));
		return;
	    case POTION:
	    case SCROLL:
	    case RING:
	    case STICK:
	    case '*':
		disc_list = TRUE;
		break;
	    default:
		if (terse)
		    msg(MESG(554));
		else
		    msg(MESG(555), POTION, SCROLL, RING, STICK);
	}
    } while (!disc_list);
    if (ch == '*')
    {
	print_disc(POTION);
	add_line(MESG(556));
	print_disc(SCROLL);
	add_line(MESG(557));
	print_disc(RING);
	add_line(MESG(558));
	print_disc(STICK);
	end_line();
    }
    else
    {
	print_disc(ch);
	end_line();
    }
}

/*
 * print_disc:
 *	Print what we've discovered of type 'type'
 */

#define MAX(a,b,c,d)	(a > b ? (a > c ? (a > d ? a : d) : (c > d ? c : d)) : (b > c ? (b > d ? b : d) : (c > d ? c : d)))

print_disc(type)
char type;
{
    register bool *know;
    register char **guess;
    register int i, maxnum, num_found;
    static THING obj;
    static short order[MAX(MAXSCROLLS, MAXPOTIONS, MAXRINGS, MAXSTICKS)];

    switch (type)
    {
	case SCROLL:
	    maxnum = MAXSCROLLS;
	    know = s_know;
	    guess = s_guess;
	    break;
	case POTION:
	    maxnum = MAXPOTIONS;
	    know = p_know;
	    guess = p_guess;
	    break;
	case RING:
	    maxnum = MAXRINGS;
	    know = r_know;
	    guess = r_guess;
	    break;
	case STICK:
	    maxnum = MAXSTICKS;
	    know = ws_know;
	    guess = ws_guess;
	    break;
    }
    set_order(order, maxnum);
    obj.o_count = 1;
    obj.o_flags = 0;
    num_found = 0;
    for (i = 0; i < maxnum; i++)
	if (know[order[i]] || guess[order[i]])
	{
	    obj.o_type = type;
	    obj.o_which = order[i];
	    add_line(MESG(559), inv_name(&obj, FALSE));
	    num_found++;
	}
    if (num_found == 0)
	add_line(nothing(type));
}

/*
 * set_order:
 *	Set up order for list
 */
set_order(order, numthings)
short *order;
int numthings;
{
    register int i, r, t;

    for (i = 0; i< numthings; i++)
	order[i] = i;

    for (i = numthings; i > 0; i--)
    {
	r = rnd(i);
	t = order[i - 1];
	order[i - 1] = order[r];
	order[r] = t;
    }
}

/*
 * add_line:
 *	Add a line to the list of discoveries
 */
/* VARARGS1 */
add_line(fmt, arg)
char *fmt, *arg;
{
    if (line_cnt == 0)
    {
	    wclear(hw);
	    plat_wset_cat(hw, PLAT_CAT_LIST);
	    if (slow_invent)
		mpos = 0;
    }
    if (slow_invent)
    {
	if (*fmt != '\0')
	    msg(fmt, arg);
	line_cnt++;
    }
    else
    {
	if (line_cnt >= LINES - 1 || fmt == NULL)
	{
	    mvwaddstr(hw, LINES - 1, 0, MESG(560));
	    wrefresh(hw);
	    wait_for(' ');
	    clearok(curscr, TRUE);
	    wclear(hw);
	    plat_wset_cat(hw, PLAT_CAT_LIST);
	    newpage = TRUE;
	    line_cnt = 0;
	}
	if (fmt != NULL && !(line_cnt == 0 && *fmt == '\0'))
	{
	    mvwprintw(hw, line_cnt++, 0, fmt, arg);
	    lastfmt = fmt;
	    lastarg = arg;
	}
    }
}

/*
 * end_line:
 *	End the list of lines
 */
end_line()
{
    if (!slow_invent)
	if (line_cnt == 1 && !newpage)
	{
	    mpos = 0;
	    msg(lastfmt, lastarg);
	}
	else
	    add_line(NULL);
    line_cnt = 0;
    newpage = FALSE;
}

/*
 * nothing:
 *	Set up prbuf so that message for "nothing found" is there
 */
char *
nothing(type)
register char type;
{
    register char *sp, *tystr;

    if (terse)
	sprintf(prbuf, MESG(561));
    else
	sprintf(prbuf, MESG(562));
    if (type != '*')
    {
	sp = &prbuf[strlen(prbuf)];
	switch (type)
	{
	    when POTION: tystr = MESG(563);
	    when SCROLL: tystr = MESG(564);
	    when RING: tystr = MESG(565);
	    when STICK: tystr = MESG(566);
	}
	plat_format(sp, (int)(256 - (sp - prbuf)), MESG(567), tystr);
    }
    return prbuf;
}

/* X68000 port: genocide-scroll state for save/restore. */
int x68k_got_genocide_get(void) { return got_genocide; }
void x68k_got_genocide_set(int v) { got_genocide = v; }
