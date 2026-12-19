/* Copyright (c) 1980, 1981, 1982, Michael Toy, Ken Arnold, Glenn Wichman
 * X68000 port changes Copyright (c) 2026 YagenNankoz
 * BSD 3-clause; see LICENSE. */
/*
 * This file contains misc functions for dealing with armor
 *
 * @(#)armor.c	4.8 (Berkeley) 4/6/82
 */

#include <curses.h>
#include "rogue.h"

/*
 * wear:
 *	The player wants to wear something, so let him/her put it on.
 */
wear()
{
    register THING *obj;
    register char *sp;

    if (cur_armor != NULL)
    {
	addmsg(MESG(708));
	if (!terse)
	    addmsg(MESG(709));
	endmsg();
	after = FALSE;
	return;
    }
    if ((obj = get_item(MESG(710), ARMOR)) == NULL)
	return;
    if (obj->o_type != ARMOR)
    {
	msg(MESG(711));
	return;
    }
    waste_time();
    obj->o_flags |= ISKNOW;
    sp = inv_name(obj, TRUE);
    cur_armor = obj;
    if (!terse)
	addmsg(MESG(712));
    msg(MESG(713), sp);
}

/*
 * take_off:
 *	Get the armor off of the players back
 */
take_off()
{
    register THING *obj;

    if ((obj = cur_armor) == NULL)
    {
	after = FALSE;
	if (terse)
		msg(MESG(714));
	else
		msg(MESG(715));
	return;
    }
    if (!dropcheck(cur_armor))
	return;
    cur_armor = NULL;
    if (terse)
	addmsg(MESG(716));
    else
	addmsg(MESG(717));
    msg(MESG(718), pack_char(obj), inv_name(obj, TRUE));
}

/*
 * waste_time:
 *	Do nothing but let other things happen
 */
waste_time()
{
    do_daemons(BEFORE);
    do_fuses(BEFORE);
    do_daemons(AFTER);
    do_fuses(AFTER);
}
