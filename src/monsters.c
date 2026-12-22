/* Copyright (c) 1980, 1981, 1982, Michael Toy, Ken Arnold, Glenn Wichman
 * X68000 port changes Copyright (c) 2026 YagenNankoz
 * BSD 3-clause; see LICENSE. */
/*
 * File with various monster functions in it
 *
 * @(#)monsters.c	4.24 (Berkeley) 4/6/82
 */

#include <curses.h>
#include "rogue.h"
#include <ctype.h>

/*
 * List of monsters in rough order of vorpalness
 *
 * NOTE: This not initialized using strings so that xstr doesn't set up
 * the string not to be saved.  Otherwise genocide is lost through
 * saving a game.
 */
static char lvl_mons[] =  {
    'K', 'J', 'B', 'S', 'H', 'E', 'A', 'O', 'Z', 'G', 'L', 'C', 'R',
    'Q', 'N', 'Y', 'T', 'W', 'F', 'I', 'X', 'U', 'M', 'V', 'P', 'D',
    '\0'
};

static char wand_mons[] = {
    'K', 'J', 'B', 'S', 'H', ' ', 'A', 'O', 'Z', 'G', ' ', 'C', 'R',
    'Q', ' ', 'Y', 'T', 'W', ' ', 'I', 'X', 'U', ' ', 'V', 'P', ' ',
    '\0'
};

/*
 * randmonster:
 *	Pick a monster to show up.  The lower the level,
 *	the meaner the monster.
 */
randmonster(wander)
bool wander;
{
    register int d;
    register char *mons;
    register char c;

    mons = wander ? wand_mons : lvl_mons;
    if (slime_mode && lvl_mons[3] == 'S')
    {
	/*
	 * PC Rogue slime appearance: levels 2-11 only, most
	 * common on levels 6-7 (about 19% of picks, about
	 * 17-18% for wanderers).  The snake's slot in the
	 * table above would put it on levels 1-9 instead, so
	 * in slime mode the slime is drawn first with the
	 * per-level weight below and the remaining picks fall
	 * through to the usual table with 'S' excluded; the
	 * other monsters keep their relative proportions.
	 * The weights between the ends are a smooth ramp to
	 * the stated peak.  Genocide of 'S' (lvl_mons[3]
	 * blanked) disables the draw entirely.
	 */
	static char slime_pct[12] = {
	    0, 0, 6, 9, 12, 15, 19, 19, 15, 12, 9, 6
	};
	static char slime_wand_pct[12] = {
	    0, 0, 5, 8, 11, 14, 17, 18, 14, 11, 8, 5
	};

	if (level >= 2 && level <= 11
	    && rnd(100) < (wander ? slime_wand_pct[level]
				  : slime_pct[level]))
	    return 'S';
	do
	{
	    d = level + (rnd(10) - 5);
	    if (d < 1)
		d = rnd(5) + 1;
	    if (d > 26)
		d = rnd(5) + 22;
	    c = mons[--d];
	} while (c == ' ' || c == 'S');
	return c;
    }
    do
    {
	d = level + (rnd(10) - 5);
	if (d < 1)
	    d = rnd(5) + 1;
	if (d > 26)
	    d = rnd(5) + 22;
    } while (mons[--d] == ' ');
    return mons[d];
}

/*
 * new_monster:
 *	Pick a new monster and add it to the list
 */
new_monster(tp, type, cp)
register THING *tp;
char type;
register coord *cp;
{
    register struct monster *mp;
    register int lev_add;

    if ((lev_add = level - AMULETLEVEL) < 0)
	lev_add = 0;
    attach(mlist, tp);
    tp->t_type = type;
    tp->t_disguise = type;
    tp->t_pos = *cp;
    tp->t_oldch = mvinch(cp->y, cp->x);
    tp->t_room = roomin(cp);
    moat(cp->y, cp->x) = tp;
    mp = &monsters[tp->t_type-'A'];
    tp->t_stats.s_lvl = mp->m_stats.s_lvl + lev_add;
    tp->t_stats.s_arm = mp->m_stats.s_arm - lev_add;
    if (type == 'S' && slime_mode)
    {
	/* PC Rogue slime in the snake's place: 2 hit dice,
	 * armor class 8 (8 on this game's scale), 1d3 damage,
	 * base experience 1.  Creation follows the current
	 * game's mode (fixed at game start / recorded in the
	 * save), not the option, so toggling the option
	 * mid-game or restoring under a different option
	 * never mixes snakes and slimes in one game.  The
	 * instance is still marked ISSLIME so its identity
	 * survives save/restore on its own. */
	tp->t_stats.s_lvl = 2 + lev_add;
	tp->t_stats.s_arm = 8 - lev_add;
    }
    tp->t_stats.s_maxhp = tp->t_stats.s_hpt = roll(tp->t_stats.s_lvl, 8);
    tp->t_stats.s_dmg = mp->m_stats.s_dmg;
    tp->t_stats.s_str = mp->m_stats.s_str;
    tp->t_stats.s_exp = ((type == 'S' && slime_mode) ? 1
			 : mp->m_stats.s_exp)
	+ lev_add * 10 + exp_add(tp);
    tp->t_flags = mp->m_flags;
    if (type == 'S' && slime_mode)
	tp->t_flags |= ISSLIME;
    tp->t_turn = TRUE;
    tp->t_pack = NULL;
    if (ISWEARING(R_AGGR))
	runto(cp, &hero);
    if (type == 'M')
	switch (rnd(level > 25 ? 9 : 8))
	{
	    when 0: tp->t_disguise = GOLD;
	    when 1: tp->t_disguise = POTION;
	    when 2: tp->t_disguise = SCROLL;
	    when 3: tp->t_disguise = STAIRS;
	    when 4: tp->t_disguise = WEAPON;
	    when 5: tp->t_disguise = ARMOR;
	    when 6: tp->t_disguise = RING;
	    when 7: tp->t_disguise = STICK;
	    when 8: tp->t_disguise = AMULET;
	}
}

/*
 * expadd:
 *	Experience to add for this monster's level/hit points
 */
exp_add(tp)
register THING *tp;
{
    register int mod;

    if (tp->t_stats.s_lvl == 1)
	mod = tp->t_stats.s_maxhp / 8;
    else
	mod = tp->t_stats.s_maxhp / 6;
    if (tp->t_stats.s_lvl > 9)
	mod *= 20;
    else if (tp->t_stats.s_lvl > 6)
	mod *= 4;
    return mod;
}

/*
 * monst_name / monst_name_ch:
 *	The display name of a monster.  An S-slot monster marked
 *	ISSLIME is a slime; otherwise it is a snake.  The letter
 *	form (identify, genocide, tombstone) follows the mode.
 */
char *
monst_name(tp)
register THING *tp;
{
    if (tp->t_type == 'S' && on(*tp, ISSLIME))
	return MESG(952);
    return monsters[tp->t_type-'A'].m_name;
}

char *
monst_name_ch(ch)
register char ch;
{
    if (ch == 'S' && slime_mode)
	return MESG(952);
    return monsters[ch-'A'].m_name;
}

/*
 * slime_split:
 *	A slime divides: a new slime appears on a free cell next
 *	to it (chosen uniformly among the candidates, scare
 *	monster scroll cells excluded), freshly generated at
 *	full hit points with the usual experience for its hit
 *	points; the parent is unchanged.  If the parent is
 *	boxed in with no free neighbouring cell, the division
 *	simply fails: in PC Rogue the search of a neighbouring
 *	slime's surroundings exists but its result is never
 *	used, so a boxed-in slime does not divide through its
 *	neighbours.  That behaviour is reproduced here on
 *	purpose -- fighting in a corridor, where free cells
 *	are few, keeps division in check.  Running out of
 *	memory for the child also fails silently, with no
 *	message.  Behaviour follows PC Rogue; this
 *	implementation is original to this port.
 */
slime_split(parent)
register THING *parent;
{
    register int y, x, count;
    coord cand[8];
    register THING *tp;
    register THING *obj;
    register coord *cp;

    count = 0;
    for (y = parent->t_pos.y - 1; y <= parent->t_pos.y + 1; y++)
	for (x = parent->t_pos.x - 1; x <= parent->t_pos.x + 1; x++)
	{
	    if (y == parent->t_pos.y && x == parent->t_pos.x)
		continue;
	    if (y < 1 || y >= LINES - 1 || x < 0 || x >= COLS)
		continue;
	    if (y == hero.y && x == hero.x)
		continue;
	    if (moat(y, x) != NULL)
		continue;
	    if (!step_ok(winat(y, x)))
		continue;
	    if (chat(y, x) == SCROLL
		&& (obj = find_obj(y, x)) != NULL
		&& obj->o_which == S_SCARE)
		continue;
	    cand[count].y = y;
	    cand[count].x = x;
	    count++;
	}
    if (count == 0)
	return;
    cp = &cand[rnd(count)];
    /*
     * Allocate directly instead of new_item(): on failure
     * the division is abandoned with no message, whereas
     * new_item() reports the failure (and then dereferences
     * the null pointer).
     */
    if ((tp = calloc(1, sizeof *tp)) == NULL)
	return;
    total++;
    tp->l_next = tp->l_prev = NULL;
    {
	/* The child is a slime even if the parent came
	 * from a save whose recorded mode is not slime. */
	register int save_mode = slime_mode;
	slime_mode = 1;
	new_monster(tp, 'S', cp);
	slime_mode = save_mode;
    }
    tp->t_flags |= (ISSLIME | ISRUN | ISMEAN);
    /* new_monster() leaves t_dest NULL (a fresh monster is
     * not running yet and wake_monster()/runto() set the
     * destination later); a split child runs at once, so
     * it needs a destination now or do_chase() dereferences
     * NULL through roomin(). */
    tp->t_dest = &hero;
    tp->t_oldch = mvinch(cp->y, cp->x);
    if (cansee(cp->y, cp->x))
	mvaddch(cp->y, cp->x, 'S');
    msg(MESG(953));
}

/*
 * wanderer:
 *	Create a new wandering monster and aim it at the player
 */
wanderer()
{
    register int i;
    register struct room *rp;
    register THING *tp;
    coord cp;

    tp = new_item();
    do
    {
	i = rnd_room();
	if ((rp = &rooms[i]) == proom)
	    continue;
	rnd_pos(rp, &cp);
    } until (rp != proom && step_ok(winat(cp.y, cp.x)));
    new_monster(tp, randmonster(TRUE), &cp);
    runto(&tp->t_pos, &hero);
#ifdef WIZARD
    if (wizard)
	msg(MESG(647), monst_name(tp));
#endif
}

/*
 * wake_monster:
 *	What to do when the hero steps next to a monster
 */
THING *
wake_monster(y, x)
int y, x;
{
    register THING *tp;
    register struct room *rp;
    register char ch;

#ifdef WIZARD
    if ((tp = moat(y, x)) == NULL)
	msg(MESG(648));
#else
    tp = moat(y, x);
#endif
    ch = tp->t_type;
    /*
     * Every time he sees mean monster, it might start chasing him
     */
    if (!on(*tp, ISRUN) && rnd(3) != 0 && on(*tp, ISMEAN) && !on(*tp, ISHELD)
	&& !ISWEARING(R_STEALTH))
    {
	tp->t_dest = &hero;
	tp->t_flags |= ISRUN;
    }
    if (ch == 'U' && !on(player, ISBLIND) && !on(*tp, ISFOUND)
	&& !on(*tp, ISCANC) && on(*tp, ISRUN))
    {
	rp = proom;
	if ((rp != NULL && !(rp->r_flags & ISDARK))
	    || DISTANCE(y, x, hero.y, hero.x) < LAMPDIST)
	{
	    tp->t_flags |= ISFOUND;
	    if (!save(VS_MAGIC))
	    {
		if (on(player, ISHUH))
		    lengthen(unconfuse, rnd(20) + HUHDURATION);
		else
		    fuse(unconfuse, 0, rnd(20) + HUHDURATION, AFTER);
		player.t_flags |= ISHUH;
		msg(MESG(649));
	    }
	}
    }
    /*
     * Let greedy ones guard gold
     */
    if (on(*tp, ISGREED) && !on(*tp, ISRUN))
    {
	tp->t_flags |= ISRUN;
	if (proom != NULL && proom->r_goldval)
	    tp->t_dest = &proom->r_gold;
	else
	    tp->t_dest = &hero;
    }
    return tp;
}

/*
 * genocide:
 *	Wipe one monster out of existence (for now...)
 */
genocide()
{
    register THING *mp;
    register char c;
    register int i;
    register THING *nmp;

    x68k_log_prompt();
    addmsg(MESG(650));
    if (!terse)
	addmsg(MESG(651));
    msg(MESG(652));
    while (!isalpha(c = readchar()))
	if (c == ESCAPE)
	    return;
	else
	{
	    mpos = 0;
	    x68k_log_prompt();
	    msg(MESG(653));
	}
    mpos = 0;
    if (islower(c))
	c = toupper(c);
    for (mp = mlist; mp; mp = nmp)
    {
	nmp = next(mp);
	if (mp->t_type == c)
	    remove_mon(&mp->t_pos, mp, FALSE);
    }
    for (i = 0; i < 26; i++)
	if (lvl_mons[i] == c)
	{
	    lvl_mons[i] = ' ';
	    wand_mons[i] = ' ';
	    break;
	}
    if (!terse)
	addmsg(MESG(654));
    msg(MESG(655), monst_name_ch(c));
}

/*
 * give_pack:
 *	Give a pack to a monster if it deserves one
 */
give_pack(tp)
register THING *tp;
{
    if (rnd(100) < monsters[tp->t_type-'A'].m_carry)
	attach(tp->t_pack, new_thing());
}

/* X68000 port: genocide state (lvl_mons/wand_mons are
 * rewritten in place by genocide()) for save/restore.  It is
 * reset for each new game in-process, so a 2nd run does not
 * inherit the previous game's genocide. */
static char lvl_mons_init[] = {
    'K', 'J', 'B', 'S', 'H', 'E', 'A', 'O', 'Z', 'G', 'L', 'C', 'R',
    'Q', 'N', 'Y', 'T', 'W', 'F', 'I', 'X', 'U', 'M', 'V', 'P', 'D',
    '\0'
};
static char wand_mons_init[] = {
    'K', 'J', 'B', 'S', 'H', ' ', 'A', 'O', 'Z', 'G', ' ', 'C', 'R',
    'Q', ' ', 'Y', 'T', 'W', ' ', 'I', 'X', 'U', ' ', 'V', 'P', ' ',
    '\0'
};

void x68k_monsters_reset(void)
{
    memcpy(lvl_mons, lvl_mons_init, sizeof(lvl_mons));
    memcpy(wand_mons, wand_mons_init, sizeof(wand_mons));
}

/* Copy the 26 entries (no NUL) out / in. */
void x68k_mons_get(char *lvl, char *wand)
{
    memcpy(lvl, lvl_mons, 26);
    memcpy(wand, wand_mons, 26);
}

void x68k_mons_set(const char *lvl, const char *wand)
{
    memcpy(lvl_mons, lvl, 26);
    memcpy(wand_mons, wand, 26);
}
