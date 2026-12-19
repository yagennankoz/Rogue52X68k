/* Copyright (c) 1980, 1981, 1982, Michael Toy, Ken Arnold, Glenn Wichman
 * X68000 port changes Copyright (c) 2026 YagenNankoz
 * BSD 3-clause; see LICENSE. */
/*
 * Functions for dealing with linked lists of goodies
 *
 * @(#)list.c	4.7 (Berkeley) 12/19/81
 */

#include <curses.h>
#include "rogue.h"

/*
 * Fixed pack letters: an object
 * keeps the first free letter it was given when it entered the
 * pack for as long as it stays there.  pack_used[] is the
 * 'a'..'z' occupancy map; obj->o_packch is 0 while the object
 * is not in the hero's pack (floor / monster pack / split copy).
 * Letters are released at every pack detach site, cleared
 * wholesale on a fresh game, and rebuilt from the restored
 * letters on a save restore.
 */
static unsigned char pack_used[26];

void
pack_ch_clear()
{
    register int i;

    for (i = 0; i < 26; i++)
	pack_used[i] = 0;
}

void
pack_ch_release(item)
register THING *item;
{
    register unsigned char c;

    if (item == NULL)
	return;
    c = (unsigned char) item->o_packch;
    if (c >= 'a' && c <= 'z')
	pack_used[c - 'a'] = 0;
    item->o_packch = 0;
}

void
pack_ch_assign(item)
register THING *item;
{
    register int i;

    pack_ch_release(item);
    for (i = 0; i < 26; i++)
	if (!pack_used[i])
	{
	    pack_used[i] = 1;
	    item->o_packch = (char) ('a' + i);
	    return;
	}
    /* All 26 taken (only past MAXPACK by split drift): no
     * letter, pack_char() shows '?' and it cannot be
     * selected. */
    item->o_packch = 0;
}

/*
 * pack_ch_rebuild:
 *	Rebuild pack_used[] from the letters the pack objects
 *	already carry (save restore), giving a first-free letter
 *	to any object that has none (a duplicate letter is likewise
 *	re-assigned).
 */
void
pack_ch_rebuild()
{
    register THING *op;
    register unsigned char c;

    pack_ch_clear();
    for (op = pack; op != NULL; op = next(op))
    {
	c = (unsigned char) op->o_packch;
	if (c >= 'a' && c <= 'z' && !pack_used[c - 'a'])
	    pack_used[c - 'a'] = 1;
	else
	    op->o_packch = 0;
    }
    for (op = pack; op != NULL; op = next(op))
	if (op->o_packch == 0)
	    pack_ch_assign(op);
}

/*
 * detach:
 *	Takes an item out of whatever linked list it might be in
 */
_detach(list, item)
register THING **list, *item;
{
    if (*list == item)
	*list = next(item);
    if (prev(item) != NULL)
	item->l_prev->l_next = next(item);
    if (next(item) != NULL)
	item->l_next->l_prev = prev(item);
    item->l_next = NULL;
    item->l_prev = NULL;
}

/*
 * _attach:
 *	add an item to the head of a list
 */
_attach(list, item)
register THING **list, *item;
{
    if (*list != NULL)
    {
	item->l_next = *list;
	(*list)->l_prev = item;
	item->l_prev = NULL;
    }
    else
    {
	item->l_next = NULL;
	item->l_prev = NULL;
    }
    *list = item;
}

/*
 * _free_list:
 *	Throw the whole blamed thing away
 */
_free_list(ptr)
register THING **ptr;
{
    register THING *item;

    while (*ptr != NULL)
    {
	item = *ptr;
	*ptr = next(item);
	discard(item);
    }
}

/*
 * discard:
 *	Free up an item
 */
discard(item)
register THING *item;
{
    total--;
    free((char *) item);
}

/*
 * new_item
 *	Get a new item with a specified size
 */
THING *
new_item()
{
    register THING *item;

    if ((item = calloc(1, sizeof *item)) == NULL)
	msg(MESG(874), total);
    else
	total++;
    item->l_next = item->l_prev = NULL;
    return item;
}
