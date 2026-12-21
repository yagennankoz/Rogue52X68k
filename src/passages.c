/* Copyright (c) 1980, 1981, 1982, Michael Toy, Ken Arnold, Glenn Wichman
 * X68000 port changes Copyright (c) 2026 YagenNankoz
 * BSD 3-clause; see LICENSE. */
/*
 * Draw the connecting passages
 *
 * @(#)passages.c	4.8 (Berkeley) 1/27/82
 */

#include <curses.h>
#include "rogue.h"

/*
 * do_passages:
 *	Draw all the passages on a level.
 */
do_passages()
{
    register struct rdes *r1, *r2;
    register int i, j;
    register int roomcount;
    static struct rdes
    {
	bool	conn[MAXROOMS];		/* possible to connect to room i? */
	bool	isconn[MAXROOMS];	/* connection been made to room i? */
	bool	ingraph;		/* this room in graph already? */
    } rdes[MAXROOMS];

    /* Adjacency is generated from grid coordinates
     * (3x3 normal reproduces the original hand-written table
     * exactly; 4x4 wide gives the 16-room grid graph). */
    for (i = 0; i < nrooms; i++)
    {
	int ix = i % grid_n, iy = i / grid_n;
	for (j = 0; j < nrooms; j++)
	{
	    int jx = j % grid_n, jy = j / grid_n;
	    rdes[i].conn[j] = (ix == jx && (iy - jy == 1 || jy - iy == 1)) ||
		(iy == jy && (ix - jx == 1 || jx - ix == 1));
	    rdes[i].isconn[j] = FALSE;
	}
	rdes[i].ingraph = FALSE;
    }

    /*
     * starting with one room, connect it to a random adjacent room and
     * then pick a new room to start with.
     */
    roomcount = 1;
    r1 = &rdes[rnd(nrooms)];
    r1->ingraph = TRUE;
    do
    {
	/*
	 * find a room to connect with
	 */
	j = 0;
	for (i = 0; i < nrooms; i++)
	    if (r1->conn[i] && !rdes[i].ingraph && rnd(++j) == 0)
		r2 = &rdes[i];
	/*
	 * if no adjacent rooms are outside the graph, pick a new room
	 * to look from
	 */
	if (j == 0)
	{
	    do
		r1 = &rdes[rnd(nrooms)];
	    until (r1->ingraph);
	}
	/*
	 * otherwise, connect new room to the graph, and draw a tunnel
	 * to it
	 */
	else
	{
	    r2->ingraph = TRUE;
	    i = r1 - rdes;
	    j = r2 - rdes;
	    conn(i, j);
	    r1->isconn[j] = TRUE;
	    r2->isconn[i] = TRUE;
	    roomcount++;
	}
    } while (roomcount < nrooms);

    /*
     * attempt to add passages to the graph a random number of times so
     * that there isn't always just one unique passage through it.
     */
    /* Balance: extra loop passages scale with
     * room count 9 -> 16 (x1.78): attempts rnd(5) avg 2
     * normal, rnd(8) avg 3.5 wide (x1.75). */
    for (roomcount = rnd(wide_mode ? 8 : 5); roomcount > 0; roomcount--)
    {
	r1 = &rdes[rnd(nrooms)];	/* a random room to look from */
	/*
	 * find an adjacent room not already connected
	 */
	j = 0;
	for (i = 0; i < nrooms; i++)
	    if (r1->conn[i] && !r1->isconn[i] && rnd(++j) == 0)
		r2 = &rdes[i];
	/*
	 * if there is one, connect it and look for the next added
	 * passage
	 */
	if (j != 0)
	{
	    i = r1 - rdes;
	    j = r2 - rdes;
	    conn(i, j);
	    r1->isconn[j] = TRUE;
	    r2->isconn[i] = TRUE;
	}
    }
    passnum();
}

/*
 * conn:
 *	Draw a corridor from a room in a certain direction.
 */
conn(r1, r2)
int r1, r2;
{
    register struct room *rpf, *rpt;
    register char rmt;
    register int distance, turn_spot, turn_distance, index;
    register int rm;
    register char direc;
    coord del, curr, turn_delta, spos, epos;

    /* Direction from grid coordinates.  The
     * original difference test (1 = right, else down) breaks
     * on a 4-wide grid, where a row-end room and the next
     * row's first room also differ by 1. */
    rm = r1 < r2 ? r1 : r2;
    direc = (r1 / grid_n == r2 / grid_n) ? 'r' : 'd';
    rpf = &rooms[rm];
    /*
     * Set up the movement variables, in two cases:
     * first drawing one down.
     */
    if (direc == 'd')
    {
	rmt = rm + grid_n;				/* room # of dest */
	rpt = &rooms[rmt];			/* room pointer of dest */
	del.x = 0;				/* direction of move */
	del.y = 1;
	spos.x = rpf->r_pos.x;			/* start of move */
	spos.y = rpf->r_pos.y;
	epos.x = rpt->r_pos.x;			/* end of move */
	epos.y = rpt->r_pos.y;
	if (!(rpf->r_flags & ISGONE))		/* if not gone pick door pos */
	{
	    spos.x += rnd(rpf->r_max.x - 2) + 1;
	    spos.y += rpf->r_max.y - 1;
	}
	if (!(rpt->r_flags & ISGONE))
	    epos.x += rnd(rpt->r_max.x - 2) + 1;
	distance = abs(spos.y - epos.y) - 1;	/* distance to move */
	turn_delta.y = 0;			/* direction to turn */
	turn_delta.x = (spos.x < epos.x ? 1 : -1);
	turn_distance = abs(spos.x - epos.x);	/* how far to turn */
	turn_spot = rnd(distance-1) + 1;		/* where turn starts */
    }
    else if (direc == 'r')			/* setup for moving right */
    {
	rmt = rm + 1;
	rpt = &rooms[rmt];
	del.x = 1;
	del.y = 0;
	spos.x = rpf->r_pos.x;
	spos.y = rpf->r_pos.y;
	epos.x = rpt->r_pos.x;
	epos.y = rpt->r_pos.y;
	if (!(rpf->r_flags & ISGONE))
	{
	    spos.x += rpf->r_max.x-1;
	    spos.y += rnd(rpf->r_max.y-2)+1;
	}
	if (!(rpt->r_flags & ISGONE))
	    epos.y += rnd(rpt->r_max.y-2)+1;
	distance = abs(spos.x - epos.x) - 1;
	turn_delta.y = (spos.y < epos.y ? 1 : -1);
	turn_delta.x = 0;
	turn_distance = abs(spos.y - epos.y);
	turn_spot = rnd(distance-1) + 1;
    }
#ifdef WIZARD
    else
	debug(MESG(812));
#endif
    /*
     * Draw in the doors on either side of the passage or just put #'s
     * if the rooms are gone.
     */
    if (!(rpf->r_flags & ISGONE))
	door(rpf, &spos);
    else
    {
	index = INDEX(spos.y, spos.x);
	_level[index] = PASSAGE;
	_flags[index] |= F_PASS;
    }
    if (!(rpt->r_flags & ISGONE))
	door(rpt, &epos);
    else
    {
	index = INDEX(epos.y, epos.x);
	_level[index] = PASSAGE;
	_flags[index] |= F_PASS;
    }
    /*
     * Get ready to move...
     */
    curr.x = spos.x;
    curr.y = spos.y;
    while (distance)
    {
	/*
	 * Move to new position
	 */
	curr.x += del.x;
	curr.y += del.y;
	/*
	 * Check if we are at the turn place, if so do the turn
	 */
	if (distance == turn_spot)
	    while (turn_distance--)
	    {
		index = INDEX(curr.y, curr.x);
		_level[index] = PASSAGE;
		_flags[index] |= F_PASS;
		curr.x += turn_delta.x;
		curr.y += turn_delta.y;
	    }
	/*
	 * Continue digging along
	 */
	index = INDEX(curr.y, curr.x);
	_level[index] = PASSAGE;
	_flags[index] |= F_PASS;
	distance--;
    }
    curr.x += del.x;
    curr.y += del.y;
    if (!ce(curr, epos))
	msg(MESG(813));
}

/*
 * door:
 *	Add a door or possibly a secret door.  Also enters the door in
 *	the exits array of the room.
 */
door(rm, cp)
register struct room *rm;
register coord *cp;
{
    register int index;

    index = INDEX(cp->y, cp->x);
    if (rnd(10) + 1 < level && rnd(5) == 0)
    {
	_level[index] = (cp->y == rm->r_pos.y || cp->y == rm->r_pos.y + rm->r_max.y - 1) ? '-' : '|';
	_flags[index] &= ~F_REAL;
    }
    else
	_level[index] = DOOR;
    if (rm->r_nexits < MAXEXIT)	/* exit-list capacity guard */
	rm->r_exit[rm->r_nexits++] = *cp;
}

#ifdef WIZARD
/*
 * add_pass:
 *	Add the passages to the current window (wizard command)
 */
add_pass()
{
    register int y, x, ch;

    for (y = 1; y < LINES - 1; y++)
	for (x = 0; x < COLS; x++)
	    if ((ch = chat(y, x)) == DOOR || ch == PASSAGE)
		mvaddch(y, x, ch);
}
#endif

/*
 * passnum:
 *	Assign a number to each passageway
 */
static int pnum;
static bool newpnum;

passnum()
{
    register struct room *rp;
    register int i;

    pnum = 0;
    newpnum = FALSE;
    for (rp = passages; rp < &passages[MAXPASS]; rp++)
	rp->r_nexits = 0;
    for (rp = rooms; rp < &rooms[nrooms]; rp++)
	for (i = 0; i < rp->r_nexits; i++)
	{
	    newpnum++;
	    numpass(rp->r_exit[i].y, rp->r_exit[i].x);
	}
}

/*
 * numpass:
 *	Number a passageway square and its brethren.
 *	Iterative form of the original recursion (same
 *	depth-first order: down, up, right, left): a wide
 *	level can join hundreds of passage cells into one
 *	path, and the recursive form could overflow the
 *	32KB stack into .bss.  The explicit frame stack is
 *	bounded by the number of cells, since a cell is
 *	numbered before its neighbours are visited and is
 *	never expanded twice.
 */
numpass(y, x)
register int y, x;
{
    static struct {
	short y, x;
	char stage;
    } stack[MAXLINES * MAXCOLS];
    register int sp = 0;

    stack[sp].y = y;
    stack[sp].x = x;
    stack[sp].stage = 0;
    sp++;
    while (sp > 0)
    {
	register int cy = stack[sp - 1].y;
	register int cx = stack[sp - 1].x;

	if (stack[sp - 1].stage == 0)
	{
	    register char *fp;
	    register struct room *rp;
	    register char ch;

	    if (cy < 1 || cy > LINES - 2 || cx < 0 || cx >= COLS)
	    {
		sp--;	/* wide passages reach x = 95;
			   the original recursion had no bounds */
		continue;
	    }
	    fp = &flat(cy, cx);
	    if (pnumat(cy, cx) != 0)
	    {
		sp--;
		continue;
	    }
	    if (newpnum)
	    {
		pnum++;
		newpnum = FALSE;
	    }
	    /*
	     * check to see if it is a door or secret door, i.e., a new exit,
	     * or a numerable type of place
	     */
	    if ((ch = chat(cy, cx)) == DOOR ||
		(!(*fp & F_REAL) && ch != FLOOR))
	    {
		rp = &passages[pnum];
		if (rp->r_nexits < MAXEXIT) /* exit-list capacity guard */
		{
		    rp->r_exit[rp->r_nexits].y = cy;
		    rp->r_exit[rp->r_nexits++].x = cx;
		}
	    }
	    else if (!(*fp & F_PASS))
	    {
		sp--;
		continue;
	    }
	    pnumat(cy, cx) = (unsigned char) pnum;
	    stack[sp - 1].stage = 1;
	    continue;
	}
	if (stack[sp - 1].stage > 4)
	{
	    sp--;
	    continue;
	}
	switch (stack[sp - 1].stage++)
	{
	    case 1: y = cy + 1; x = cx; break;
	    case 2: y = cy - 1; x = cx; break;
	    case 3: y = cy; x = cx + 1; break;
	    default: y = cy; x = cx - 1; break;
	}
	if (sp < MAXLINES * MAXCOLS)
	{
	    stack[sp].y = y;
	    stack[sp].x = x;
	    stack[sp].stage = 0;
	    sp++;
	}
    }
}
