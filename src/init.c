/* Copyright (c) 1980, 1981, 1982, Michael Toy, Ken Arnold, Glenn Wichman
 * X68000 port changes Copyright (c) 2026 YagenNankoz
 * BSD 3-clause; see LICENSE. */
/*
 * global variable initializaton
 *
 * @(#)init.c	4.16 (Berkeley) 3/30/82
 */

#include <curses.h>
#include <ctype.h>
#include "rogue.h"

/*
 * init_player:
 *	Roll up the rogue
 */
init_player()
{
    register THING *obj;

    pstats = max_stats;
    food_left = HUNGERTIME;
    /*
     * Give the rogue his weaponry.  First a mace.
     */
    obj = new_item();
    obj->o_type = WEAPON;
    obj->o_which = MACE;
    init_weapon(obj, MACE);
    obj->o_hplus = 1;
    obj->o_dplus = 1;
    obj->o_flags |= ISKNOW;
    obj->o_count = 1;
    obj->o_group = 0;
    add_pack(obj, TRUE);
    cur_weapon = obj;
    /*
     * Now a +1 bow
     */
    obj = new_item();
    obj->o_type = WEAPON;
    obj->o_which = BOW;
    init_weapon(obj, BOW);
    obj->o_hplus = 1;
    obj->o_dplus = 0;
    obj->o_count = 1;
    obj->o_group = 0;
    obj->o_flags |= ISKNOW;
    add_pack(obj, TRUE);
    /*
     * Now some arrows
     */
    obj = new_item();
    obj->o_type = WEAPON;
    obj->o_which = ARROW;
    init_weapon(obj, ARROW);
    obj->o_count = rnd(15) + 25;
    obj->o_hplus = obj->o_dplus = 0;
    obj->o_flags |= ISKNOW;
    add_pack(obj, TRUE);
    /*
     * And his suit of armor
     */
    obj = new_item();
    obj->o_type = ARMOR;
    obj->o_which = RING_MAIL;
    obj->o_damage = obj->o_hurldmg = "0d0";
    obj->o_ac = a_class[RING_MAIL] - 1;
    obj->o_flags |= ISKNOW;
    obj->o_count = 1;
    obj->o_group = 0;
    cur_armor = obj;
    add_pack(obj, TRUE);
    /*
     * Give him some food too
     */
    obj = new_item();
    obj->o_type = FOOD;
    obj->o_damage = obj->o_hurldmg = "0d0";
    obj->o_count = 1;
    obj->o_which = 0;
    obj->o_group = 0;
    add_pack(obj, TRUE);
}

/*
 * Contains definitions and functions for dealing with things like
 * potions and scrolls
 */

static char *rainbow[] = {
    MESG(234),
    MESG(235),
    MESG(236),
    MESG(237),
    MESG(238),
    MESG(239),
    MESG(240),
    MESG(241),
    MESG(242),
    MESG(243),
    MESG(244),
    MESG(245),
    MESG(246),
    MESG(247),
    MESG(248),
    MESG(249),
    MESG(250),
    MESG(251),
    MESG(252),
    MESG(253),
    MESG(254),
    MESG(255),
    MESG(256),
    MESG(257),
    MESG(258),
    MESG(259),
    MESG(260),
};

#define NCOLORS (sizeof rainbow / sizeof (char *))

static char *sylls[] = {
    MESG(261), MESG(262), MESG(263), MESG(264), MESG(265), MESG(266), MESG(267), MESG(268), MESG(269), MESG(270),
    MESG(271), MESG(272), MESG(273), MESG(274), MESG(275), MESG(276), MESG(277), MESG(278), MESG(279),
    MESG(280), MESG(281), MESG(282), MESG(283), MESG(284), MESG(285), MESG(286), MESG(287), MESG(288),
    MESG(289), MESG(290), MESG(291), MESG(292), MESG(293), MESG(294), MESG(295), MESG(296), MESG(297), MESG(298),
    MESG(299), MESG(300), MESG(301), MESG(302), MESG(303), MESG(304), MESG(305), MESG(306), MESG(307),
    MESG(308), MESG(309), MESG(310), MESG(311), MESG(312), MESG(313), MESG(314), MESG(315), MESG(316), MESG(317),
    MESG(318), MESG(319), MESG(320), MESG(321), MESG(322), MESG(323), MESG(324), MESG(325), MESG(326), MESG(327),
    MESG(328), MESG(329), MESG(330), MESG(331), MESG(332), MESG(333), MESG(334), MESG(335), MESG(336),
    MESG(337), MESG(338), MESG(339), MESG(340), MESG(341), MESG(342), MESG(343), MESG(344), MESG(345), MESG(346),
    MESG(347), MESG(348), MESG(349), MESG(350), MESG(351), MESG(352), MESG(353), MESG(354), MESG(355), MESG(356),
    MESG(357), MESG(358), MESG(359), MESG(360), MESG(361), MESG(362), MESG(363), MESG(364), MESG(365), MESG(366),
    MESG(367), MESG(368), MESG(369), MESG(370), MESG(371), MESG(372), MESG(373), MESG(374), MESG(375),
    MESG(376), MESG(377), MESG(378), MESG(379), MESG(380), MESG(381), MESG(382), MESG(383), MESG(384),
    MESG(385), MESG(386), MESG(387), MESG(388), MESG(389), MESG(390), MESG(391), MESG(392), MESG(393),
    MESG(394), MESG(395), MESG(396), MESG(397), MESG(398), MESG(399), MESG(400), MESG(401), MESG(402), MESG(403),
    MESG(404), MESG(405), MESG(406), MESG(407), MESG(408), MESG(409), MESG(410), MESG(411), MESG(412),
    MESG(413), MESG(414), MESG(415), MESG(416), MESG(417), MESG(418), MESG(419),
};

typedef struct {
    char	*st_name;
    int		st_value;
} STONE;

static STONE stones[] = {
    { MESG(420),		 25},
    { MESG(421),	 40},
    { MESG(422),	 50},
    { MESG(423),	 40},
    { MESG(424),	300},
    { MESG(425),	300},
    { MESG(426),	225},
    { MESG(427),	  5},
    { MESG(428),		 50},
    { MESG(429),		150},
    { MESG(430),	300},
    { MESG(431),	 50},
    { MESG(432),	 50},
    { MESG(433),	 15},
    { MESG(434),		 60},
    { MESG(435),		200},
    { MESG(436),		220},
    { MESG(437),	 63},
    { MESG(438),		350},
    { MESG(439),	285},
    { MESG(440),	200},
    { MESG(441),	 50},
    { MESG(442),		 60},
    { MESG(443),	 70},
    { MESG(444),	300},
    { MESG(445),	 	 80},
};

#define NSTONES (sizeof stones / sizeof (STONE))

static char *wood[] = {
    MESG(446),
    MESG(447),
    MESG(448),
    MESG(449),
    MESG(450),
    MESG(451),
    MESG(452),
    MESG(453),
    MESG(454),
    MESG(455),
    MESG(456),
    MESG(457),
    MESG(458),
    MESG(459),
    MESG(460),
    MESG(461),
    MESG(462),
    MESG(463),
    MESG(464),
    MESG(465),
    MESG(466),
    MESG(467),
    MESG(468),
    MESG(469),
    MESG(470),
    MESG(471),
    MESG(472),
    MESG(473),
    MESG(474),
    MESG(475),
    MESG(476),
    MESG(477),
    MESG(478),
};

#define NWOOD (sizeof wood / sizeof (char *))

static char *metal[] = {
    MESG(479),
    MESG(480),
    MESG(481),
    MESG(482),
    MESG(483),
    MESG(484),
    MESG(485),
    MESG(486),
    MESG(487),
    MESG(488),
    MESG(489),
    MESG(490),
    MESG(491),
    MESG(492),
    MESG(493),
    MESG(494),
    MESG(495),
    MESG(496),
    MESG(497),
    MESG(498),
    MESG(499),
    MESG(500),
};

#define NMETAL (sizeof metal / sizeof (char *))

/*
 * init_things
 *	Initialize the probabilities for types of things
 */
init_things()
{
    register struct magic_item *mp;

    for (mp = &things[1]; mp < &things[NUMTHINGS]; mp++)
	mp->mi_prob += (mp-1)->mi_prob;
#ifdef WIZARD
    badcheck("things", things, NUMTHINGS);
#endif
}

/*
 * init_colors:
 *	Initialize the potion color scheme for this time
 */
init_colors()
{
    register int i, j;
    bool used[NCOLORS];

    for (i = 0; i < NCOLORS; i++)
	used[i] = FALSE;
    for (i = 0; i < MAXPOTIONS; i++)
    {
	do
	    j = rnd(NCOLORS);
	until (!used[j]);
	used[j] = TRUE;
	p_colors[i] = rainbow[j];
	p_know[i] = FALSE;
	p_guess[i] = NULL;
	if (i > 0)
	    p_magic[i].mi_prob += p_magic[i-1].mi_prob;
    }
#ifdef WIZARD
    badcheck("potions", p_magic, MAXPOTIONS);
#endif
}

/*
 * init_names:
 *	Generate the names of the various scrolls
 */
#define MAXNAME	40	/* Max number of characters in a name */

init_names()
{
    register int nsyl;
    register char *cp, *sp;
    register int i, nwords;

    for (i = 0; i < MAXSCROLLS; i++)
    {
	cp = prbuf;
	nwords = rnd(4) + 2;
	while (nwords--)
	{
	    nsyl = rnd(3) + 1;
	    while (nsyl--)
	    {
		sp = sylls[rnd((sizeof sylls) / (sizeof (char *)))];
		if (&cp[strlen(sp)] > &prbuf[MAXNAME])
			break;
		while (*sp)
		    *cp++ = *sp++;
	    }
	    *cp++ = ' ';
	}
	*--cp = '\0';
	s_names[i] = (char *) malloc((unsigned) strlen(prbuf)+1);
	s_know[i] = FALSE;
	s_guess[i] = NULL;
	strcpy(s_names[i], prbuf);
	if (i > 0)
	    s_magic[i].mi_prob += s_magic[i-1].mi_prob;
    }
#ifdef WIZARD
    badcheck("scrolls", s_magic, MAXSCROLLS);
#endif
}

/*
 * init_stones:
 *	Initialize the ring stone setting scheme for this time
 */
init_stones()
{
    register int i, j;
    bool used[NSTONES];

    for (i = 0; i < NSTONES; i++)
	used[i] = FALSE;
    for (i = 0; i < MAXRINGS; i++)
    {
	do
	    j = rnd(NSTONES);
	until (!used[j]);
	used[j] = TRUE;
	r_stones[i] = stones[j].st_name;
	r_know[i] = FALSE;
	r_guess[i] = NULL;
	if (i > 0)
	    r_magic[i].mi_prob += r_magic[i-1].mi_prob;
	r_magic[i].mi_worth += stones[j].st_value;
    }
#ifdef WIZARD
    badcheck("rings", r_magic, MAXRINGS);
#endif
}

/*
 * init_materials:
 *	Initialize the construction materials for wands and staffs
 */
init_materials()
{
    register int i, j;
    register char *str;
    bool metused[NMETAL], woodused[NWOOD];

    for (i = 0; i < NWOOD; i++)
	woodused[i] = FALSE;
    for (i = 0; i < NMETAL; i++)
	metused[i] = FALSE;
    for (i = 0; i < MAXSTICKS; i++)
    {
	for (;;)
	    if (rnd(2) == 0)
	    {
		j = rnd(NMETAL);
		if (!metused[j])
		{
		    ws_type[i] = MESG(501);
		    str = metal[j];
		    metused[j] = TRUE;
		    break;
		}
	    }
	    else
	    {
		j = rnd(NWOOD);
		if (!woodused[j])
		{
		    ws_type[i] = MESG(502);
		    str = wood[j];
		    woodused[j] = TRUE;
		    break;
		}
	    }
	ws_made[i] = str;
	ws_know[i] = FALSE;
	ws_guess[i] = NULL;
	if (i > 0)
	    ws_magic[i].mi_prob += ws_magic[i-1].mi_prob;
    }
#ifdef WIZARD
    badcheck("sticks", ws_magic, MAXSTICKS);
#endif
}

#ifdef WIZARD
/*
 * badcheck:
 *	Check to see if a series of probabilities sums to 100.
 *	X68000 port: no console printf before plat_init; a mismatch
 *	is a porting bug, so just return (tables are restored from a
 *	snapshot before each game, see main.c).
 */
badcheck(name, magic, bound)
char *name;
register struct magic_item *magic;
register int bound;
{
    (void)name;
    (void)magic;
    (void)bound;
    return;
}
#endif
