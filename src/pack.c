/* Copyright (c) 1980, 1981, 1982, Michael Toy, Ken Arnold, Glenn Wichman
 * X68000 port changes Copyright (c) 2026 YagenNankoz
 * BSD 3-clause; see LICENSE. */
/*
 * Routines to deal with the pack
 *
 * @(#)pack.c	4.15 (Berkeley) 4/6/82
 */

#include <curses.h>
#include <ctype.h>
#include "rogue.h"

/*
 * add_pack:
 *	Pick up an object and add it to the pack.  If the argument is
 *	non-null use it as the linked_list pointer instead of gettting
 *	it off the ground.
 */
add_pack(obj, silent)
register THING *obj;
bool silent;
{
    register THING *op, *lp;
    register bool from_floor;
    register char floor;

    if (obj == NULL)
    {
	from_floor = TRUE;
	if ((obj = find_obj(hero.y, hero.x)) == NULL)
	    return;
    }
    else
	from_floor = FALSE;
    /*
     * Link it into the pack with this ordering:
     * same-type objects form a block ordered by which, a new
     * type goes at the end of the pack, and food is not
     * pinned to the front.  The object takes a fixed letter
     * (pack_ch_assign) when it is actually linked in; one that
     * merges into an existing stack consumes no letter.  First
     * check to see if there is something in the same group and
     * if there is then increment the count (5.2's pre-merge,
     * kept where it is).
     */
    /* X68000: proom is still NULL when init_player() adds the
     * starting equipment (before new_level), and dereferencing it
     * is a user-mode bus error on XM6 (ix68k
     * tolerates the low-memory read).  floor is
     * only used when from_floor, when proom is always set. */
    floor = (proom != NULL && (proom->r_flags & ISGONE)) ? PASSAGE : FLOOR;
    if (obj->o_group)
    {
	for (op = pack; op != NULL; op = next(op))
	{
	    if (op->o_group == obj->o_group)
	    {
		/*
		 * Put it in the pack and notify the user
		 */
		op->o_count++;
		if (from_floor)
		{
		    detach(lvl_obj, obj);
		    mvaddch(hero.y, hero.x, floor);
		    chat(hero.y, hero.x) = floor;
		}
		discard(obj);
		obj = op;
		goto picked_up;
	    }
	}
    }
    /*
     * Check if there is room
     */
    if (inpack == MAXPACK-1)
    {
	msg(MESG(568));
	return;
    }
    /*
     * Check for and deal with scare monster scrolls
     */
    if (obj->o_type == SCROLL && obj->o_which == S_SCARE)
	if (obj->o_flags & ISFOUND)
	{
	    detach(lvl_obj, obj);
	    mvaddch(hero.y, hero.x, floor);
	    chat(hero.y, hero.x) = floor;
	    msg(MESG(569));
	    return;
	}
	else
	    obj->o_flags |= ISFOUND;

    inpack++;
    if (from_floor)
    {
	detach(lvl_obj, obj);
	mvaddch(hero.y, hero.x, floor);
	chat(hero.y, hero.x) = floor;
    }
    /*
     * Link it in with this scan: walk the pack
     * remembering the last object whose type differs (lp); at
     * the first object of the same type, walk its block for an
     * exact (type + which) match.  An exact match of a multiple
     * object just bumps the count; anything else is inserted
     * right after lp -- the end of its type block, or the end
     * of the pack for a new type -- and takes a fixed letter.
     * The group pre-merge above makes the in-scan group merge
     * unreachable in practice; it is kept so the scan stays a
     * faithful transcription (its inpack-- balances the
     * inpack++ above, the pre-merge's net zero).  The 5.2
     * inpack bookkeeping (an ISMULT exact merge keeps the
     * inpack++) is preserved.
     */
    if (pack == NULL)
    {
	pack = obj;
	obj->l_next = NULL;
	obj->l_prev = NULL;
	pack_ch_assign(obj);
    }
    else
    {
	lp = NULL;
	for (op = pack; op != NULL; op = next(op))
	{
	    if (op->o_type != obj->o_type)
	    {
		lp = op;
		continue;
	    }
	    while (op->o_type == obj->o_type && op->o_which != obj->o_which)
	    {
		lp = op;
		if (next(op) == NULL)
		    break;
		op = next(op);
	    }
	    if (op->o_type == obj->o_type && op->o_which == obj->o_which)
	    {
		if (ISMULT(obj->o_type))
		{
		    op->o_count++;
		    discard(obj);
		    obj = op;
		    goto picked_up;
		}
		else if (obj->o_group)
		{
		    lp = op;
		    while (op->o_type == obj->o_type
			&& op->o_which == obj->o_which
			&& op->o_group != obj->o_group)
		    {
			lp = op;
			if (next(op) == NULL)
			    break;
			op = next(op);
		    }
		    if (op->o_type == obj->o_type
			&& op->o_which == obj->o_which
			&& op->o_group == obj->o_group)
		    {
			op->o_count += obj->o_count;
			inpack--;
			discard(obj);
			obj = op;
			goto picked_up;
		    }
		}
		else
		    lp = op;
	    }
	    break;
	}
	/* lp is the insertion predecessor.  With a non-empty pack
	 * and no merge it is always set -- the scan either passes a
	 * differing object or enters the block -- so the NULL arm
	 * is a defensive head insert only. */
	if (lp == NULL)
	{
	    obj->l_next = pack;
	    obj->l_prev = NULL;
	    pack->l_prev = obj;
	    pack = obj;
	}
	else
	{
	    obj->l_next = next(lp);
	    obj->l_prev = lp;
	    if (next(obj) != NULL)
		obj->l_next->l_prev = obj;
	    lp->l_next = obj;
	}
	pack_ch_assign(obj);
    }
picked_up:
    /*
     * If this was the object of something's desire, that monster will
     * get mad and run at the hero
     */
    for (op = mlist; op != NULL; op = next(op))
	if (op->t_dest = &obj->o_pos)
	    op->t_dest = &hero;

    if (obj->o_type == AMULET)
	amulet = TRUE;
    /*
     * Notify the user
     */
    if (!silent)
    {
	if (!terse)
	    addmsg(MESG(570));
	msg(MESG(571), inv_name(obj, !terse), pack_char(obj));
    }
}

/*
 * inventory:
 *	List what is in the pack.  Pack members are shown under
 *	their fixed letters; other lists
 *	(the floor list of wizard CTRL('I')) keep the position
 *	letters they have always had.
 */
inventory(list, type)
THING *list;
int type;
{
    register char ch;
    register int n_objs;
    register int fixed;
    char inv_temp[MAXSTR];

    fixed = (list == pack);
    n_objs = 0;
    for (ch = 'a'; list != NULL; ch++, list = next(list))
    {
	if (type && type != list->o_type && !(type == CALLABLE &&
	    (list->o_type == SCROLL || list->o_type == POTION ||
	     list->o_type == RING || list->o_type == STICK)))
		continue;
	n_objs++;
	plat_format(inv_temp, sizeof(inv_temp), MESG(572),
		    fixed ? pack_char(list) : ch);
	add_line(inv_temp, inv_name(list, FALSE));
    }
    if (n_objs == 0)
    {
	if (terse)
	    msg(type == 0 ? MESG(573) :
			    MESG(574));
	else
	    msg(type == 0 ? MESG(575) :
			    MESG(576));
	return FALSE;
    }
    end_line();
    return TRUE;
}

/*
 * sel_match:
 *	Does a pack object belong in a get_item list of the
 *	given type?  The same filter inventory() applies.
 */
static
sel_match(op, type)
register THING *op;
int type;
{
    return !type || type == op->o_type || (type == CALLABLE &&
	(op->o_type == SCROLL || op->o_type == POTION ||
	 op->o_type == RING || op->o_type == STICK));
}

/*
 * inventory_sel:
 *	The live list behind get_item's '*': the filtered
 *	pack is
 *	shown in the hw window and the key pressed on the
 *	list is the answer -- a letter selects at once, ESC
 *	(or CTRL('G')) cancels the prompt, '*' redraws from
 *	the first page, and any other key turns to the next
 *	page or, on the last page, closes the list back to
 *	the prompt.  Paging is LINES-1 rows per page and the
 *	list always uses the window form, slow_invent
 *	notwithstanding.
 *
 *	Letters are the objects' fixed pack letters,
 *	so a list row carries exactly the letter
 *	inventory() shows and get_item() resolves, including
 *	gaps where the filter skipped an object or a letter is
 *	currently unassigned.  A letter outside the filtered
 *	rows is
 *	still the answer: get_item()
 *	resolves it against the whole pack and the caller
 *	scolds a type mismatch.
 *
 *	Returns the selecting letter, ESCAPE for a cancel,
 *	0 when the list closed with no selection, or -1 when
 *	nothing matched (the refusal has been printed, in
 *	inventory()'s words).
 */
static
inventory_sel(type)
int type;
{
    register THING *op;
    register int row;
    register int ch;
    int n_objs;

    n_objs = 0;
    for (op = pack; op != NULL; op = next(op))
	if (sel_match(op, type))
	    n_objs++;
    if (n_objs == 0)
    {
	if (terse)
	    msg(type == 0 ? MESG(573) : MESG(574));
	else
	    msg(type == 0 ? MESG(575) : MESG(576));
	return -1;
    }
    for (;;)
    {
	op = pack;
	for (;;)
	{
	    wclear(hw);
	    plat_wset_cat(hw, PLAT_CAT_LIST);
	    row = 0;
	    while (op != NULL && row < LINES - 1)
	    {
		if (sel_match(op, type))
		    mvwprintw(hw, row++, 0, MESG(583),
			      pack_char(op), inv_name(op, FALSE));
		op = next(op);
	    }
	    plat_wset_cat(hw, PLAT_CAT_PROMPT);
	    mvwaddstr(hw, LINES - 1, 0, op != NULL ?
		MESG(888) : MESG(884));
	    wrefresh(hw);
	    ch = readchar();
	    clearok(curscr, TRUE);
	    wclear(hw);
	    plat_wset_cat(hw, PLAT_CAT_LIST);
	    if (ch == ESCAPE || ch == CTRL('G'))
		return ESCAPE;
	    if (ch >= 'a' && ch <= 'z')
		return ch;
	    if (ch == '*')
		break;		/* redraw from the first page */
	    if (op == NULL)
		return 0;	/* closed on the last page */
	    /* anything else turns to the next page */
	}
    }
}

/*
 * pick_up:
 *	Add something to characters pack.
 */
pick_up(ch)
char ch;
{
    register THING *obj;

    switch (ch)
    {
	case GOLD:
	    if ((obj = find_obj(hero.y, hero.x)) == NULL)
		return;
	    money(obj->o_goldval);
	    detach(lvl_obj, obj);
	    discard(obj);
	    proom->r_goldval = 0;
	    break;
	default:
#ifdef WIZARD
	    debug(MESG(577), unctrl(ch));
#endif
	case ARMOR:
	case POTION:
	case FOOD:
	case WEAPON:
	case SCROLL:
	case AMULET:
	case RING:
	case STICK:
	    add_pack(NULL, FALSE);
	    break;
    }
}

/*
 * picky_inven:
 *	Allow player to inventory a single item
 */
picky_inven()
{
    register THING *obj;
    register char mch;

    if (pack == NULL)
	msg(MESG(578));
    else if (next(pack) == NULL)
	msg(MESG(583), pack_char(pack), inv_name(pack, FALSE));
    else
    {
	x68k_log_prompt();
	msg(terse ? MESG(580) : MESG(581));
	mpos = 0;
	if ((mch = readchar()) == ESCAPE)
	{
	    msg(MESG(582));
	    return;
	}
	for (obj = pack; obj != NULL; obj = next(obj))
	    if (obj->o_packch != 0 && obj->o_packch == mch)
	    {
		msg(MESG(583), mch, inv_name(obj, FALSE));
		return;
	    }
	msg(MESG(584), unctrl(mch));
    }
}

/*
 * get_item:
 *	Pick something out of a pack for a purpose
 */
static THING *
get_item2(purpose, type)
char *purpose;
int type;
{
    register THING *obj;
    register char ch;
    int need_prompt;    /* message prompt rule */
    int sel;		/* inventory_sel() result */

    if (pack == NULL)
	msg(MESG(586));
    else
    {
	/* The prompt is issued once (and again after a '*'
	 * list closed with no selection); an invalid letter
	 * leaves its error standing while the next key is
	 * read, instead of putting the error behind a
	 * --More-- and a re-prompt.  '*' opens the live list
	 * (inventory_sel): a letter pressed on the list falls
	 * into the very same resolution below, so selecting
	 * from the list and typing the letter are identical,
	 * the same way. */
	need_prompt = TRUE;
	for (;;)
	{
	    if (need_prompt)
	    {
		x68k_log_prompt();
		if (!terse)
		    addmsg(MESG(587));
		addmsg(purpose);
		if (terse)
		    addmsg(MESG(588));
		msg(MESG(589));
		need_prompt = FALSE;
	    }
	    ch = readchar();
	    mpos = 0;
	    /*
	     * Give the poor player a chance to abort the command
	     */
	    if (ch == ESCAPE || ch == CTRL('G'))
	    {
		after = FALSE;
		x68k_log_discard();
		msg("");
		return NULL;
	    }
	    if (ch == '*')
	    {
		mpos = 0;
		sel = inventory_sel(type);
		if (sel == -1)
		{
		    after = FALSE;
		    return NULL;
		}
		if (sel == ESCAPE)
		{
		    after = FALSE;
		    x68k_log_discard();
		    msg("");
		    return NULL;
		}
		if (sel == 0)
		{
		    need_prompt = TRUE;
		    continue;
		}
		ch = (char) sel;	/* the list key is the answer */
	    }
	    for (obj = pack; obj != NULL; obj = next(obj))
		if (obj->o_packch != 0 && obj->o_packch == ch)
		    break;
	    if (obj == NULL)
	    {
		x68k_log_prompt(); /* error stands as prompt */
		msg(MESG(889), unctrl(ch));
		continue;
	    }
	    else
		return obj;
	}
    }
    return NULL;
}

/*
 * get_item / get_item_throw: get_item2 with the pane
 * candidate list up for the duration of the prompt.
 * The throw form lists missile weapons only (arrow,
 * dagger, dart, bolt, spear), apart from the wielded
 * weapon; other commands list their object type.
 */
THING *
get_item(purpose, type)
char *purpose;
int type;
{
    THING *obj;
    x68k_pane_list(purpose, type, FALSE);
    obj = get_item2(purpose, type);
    x68k_pane_list_clear();
    return obj;
}

THING *
get_item_throw(purpose)
char *purpose;
{
    THING *obj;
    x68k_pane_list(purpose, WEAPON, TRUE);
    obj = get_item2(purpose, WEAPON);
    x68k_pane_list_clear();
    return obj;
}

/*
 * pack_char:
 *	Return a pack object's fixed letter (assigned by
 *	pack_ch_assign() when the object
 *	entered the pack, stable while it stays there).  '?'
 *	when the object owns no letter.
 */
pack_char(obj)
register THING *obj;
{
    if (obj == NULL || obj->o_packch == 0)
	return '?';
    return obj->o_packch;
}

/*
 * money:
 *	Add or subtract gold from the pack
 */
money(value)
register int value;
{
    register char floor;

    floor = (proom->r_flags & ISGONE) ? PASSAGE : FLOOR;
    purse += value;
    mvaddch(hero.y, hero.x, floor);
    chat(hero.y, hero.x) = floor;
    if (value > 0)
    {
	if (!terse)
	    addmsg(MESG(592));
	msg(MESG(593), value);
    }
}
