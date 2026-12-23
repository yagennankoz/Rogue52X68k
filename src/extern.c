/* Copyright (c) 1980, 1981, 1982, Michael Toy, Ken Arnold, Glenn Wichman
 * X68000 port changes Copyright (c) 2026 YagenNankoz
 * BSD 3-clause; see LICENSE. */
/*
 * global variable initializaton
 *
 * @(#)extern.c	4.32 (Berkeley) 4/1/82
 */

#include <curses.h>
#include "rogue.h"

bool after;				/* True if we want after daemons */
bool noscore;				/* Was a wizard sometime */
bool s_know[MAXSCROLLS];		/* Does he know what a scroll does */
bool p_know[MAXPOTIONS];		/* Does he know what a potion does */
bool r_know[MAXRINGS];			/* Does he know what a ring does */
bool ws_know[MAXSTICKS];		/* Does he know what a stick does */
bool amulet = FALSE;			/* He found the amulet */
bool askme = TRUE;			/* Ask about unidentified things */
bool door_stop = FALSE;			/* Stop running when we pass a door */
bool slime_opt = FALSE;
int slime_mode = 0;		/* slime option as of this game's start (ranking) */		/* S slot is the PC Rogue slime */
bool firstmove = FALSE;			/* First move after setting door_stop */
bool in_shell = FALSE;			/* True if executing a shell */
bool jump = FALSE;
bool mono = FALSE;			/* True for monochrome display */			/* Show running as series of jumps */
bool passgo = TRUE;			/* Follow passages */
bool playing = TRUE;			/* True until he quits */
bool running = FALSE;			/* True if player is running */
bool save_msg = TRUE;			/* Remember last msg */
bool slow_invent = FALSE;		/* Inventory one line at a time */
bool terse = FALSE;			/* True if we should be short */
bool wizard = FALSE;			/* True if allows wizard commands */

char take;				/* Thing the rogue is taking */
char prbuf[256];			/* Buffer for sprintfs (plat_sprintf cap) */
char outbuf[BUFSIZ];			/* Output buffer for stdout */
char runch;				/* Direction player is running */
char *s_names[MAXSCROLLS];		/* Names of the scrolls */
char *p_colors[MAXPOTIONS];		/* Colors of the potions */
char *r_stones[MAXRINGS];		/* Stone settings of the rings */
char *w_names[MAXWEAPONS + 1] = {	/* Names of the various weapons */
    MESG(87),
    MESG(88),
    MESG(89),
    MESG(90),
    MESG(91),
    MESG(92),
    MESG(93),
    MESG(94),
    MESG(95),
    MESG(96),
    NULL				/* fake entry for dragon's breath */
};
char *a_names[MAXARMORS] = {		/* Names of armor types */
    MESG(97),
    MESG(98),
    MESG(99),
    MESG(100),
    MESG(101),
    MESG(102),
    MESG(103),
    MESG(104),
};
char *ws_made[MAXSTICKS];		/* What sticks are made of */
/* release is defined in vers.c */
char whoami[MAXSTR];			/* Name of player */
char fruit[MAXSTR];			/* Favorite fruit */
char huh[128];		/* wide messages reach 95 cols */			/* The last message printed */
char *s_guess[MAXSCROLLS];		/* Players guess at what scroll is */
char *p_guess[MAXPOTIONS];		/* Players guess at what potion is */
char *r_guess[MAXRINGS];		/* Players guess at what ring is */
char *ws_guess[MAXSTICKS];		/* Players guess at what wand is */
char *ws_type[MAXSTICKS];		/* Is it a wand or a staff */
char file_name[MAXSTR];			/* Save file name */
char mesg_file_name[MAXSTR];		/* Message definition file */
char color_file_name[MAXSTR];		/* Colour definition file */
char bg_file_name[MAXSTR];		/* Background image file */
char home[MAXSTR];			/* User's home directory */
char _level[MAXLINES*MAXCOLS];		/* Level map */
char _flags[MAXLINES*MAXCOLS];		/* Flags for each space on the map */
unsigned char _pnum[MAXLINES*MAXCOLS];	/* Passage numbers */
bool wide;				/* wide option (persisted) */
bool pane_opt;			/* pane display option (persisted;
				   display only, non-wide games) */
bool panebg_opt = FALSE;	/* auto-load background image (opt-in) */
int wide_mode;				/* current game's mode: 0 normal, 1 wide */
int nrooms = 9;				/* rooms on a level: 9 or 16 */
int grid_n = 3;				/* room grid: 3x3 or 4x4 */

int max_level;				/* Deepest player has gone */
int ntraps;				/* Number of traps on this level */
int dnum;				/* Dungeon number */
int level = 1;				/* What level rogue is on */
int purse = 0;				/* How much gold the rogue has */
int mpos = 0;				/* Where cursor is on top line */
int no_move = 0;			/* Number of turns held in place */
int no_command = 0;			/* Number of turns asleep */
int inpack = 0;				/* Number of things in pack */
int total = 0;				/* Total dynamic memory bytes */
int lastscore = -1;			/* Score before this turn */
int no_food = 0;			/* Number of levels without food */
int count = 0;				/* Number of times to repeat command */
int fung_hit = 0;			/* Number of time fungi has hit */
int quiet = 0;				/* Number of quiet turns */
int food_left;				/* Amount of food in hero's stomach */
int group = 2;				/* Current group number */
int hungry_state = 0;			/* How hungry is he */
int fd;					/* File descriptor for score file */
int a_chances[MAXARMORS] = {		/* Chance for each armor type */
    20,
    35,
    50,
    63,
    75,
    85,
    95,
    100
};
int a_class[MAXARMORS] = {		/* Armor class for each armor type */
    8,
    7,
    7,
    6,
    5,
    4,
    4,
    3,
};

unsigned long seed;				/* Random number seed */

coord oldpos;				/* Position before last look() call */
coord delta;				/* Change indicated to get_dir() */

THING player;				/* The rogue */
THING *cur_armor;			/* What a well dresssed rogue wears */
THING *cur_weapon;			/* Which weapon he is weilding */
THING *cur_ring[2];			/* Which rings are being worn */
THING *lvl_obj = NULL;			/* List of objects on this level */
THING *mlist = NULL;			/* List of monsters on the level */
THING *_monst[MAXLINES*MAXCOLS];	/* Pointers for monsters at each spot */

WINDOW *hw;				/* Used as a scratch window */

#define INIT_STATS { 16, 0, 1, 10, 12, "1d4", 12 }

struct stats max_stats = INIT_STATS;	/* The maximum for the player */

struct room *oldrp;			/* Roomin(&oldpos) */
struct room rooms[MAXROOMS];		/* One for each room -- A level */
struct room passages[MAXPASS];		/* One for each passage;
				   reset_state sets ISGONE|ISDARK */

#define ___ 1
#define XX 10
/* fungi damage string is rewritten in place (fight.c/wizard.c),
 * so it must not point at a string literal.  The buffer is
 * sized for the longest damage string a save can carry
 * (31 bytes, checked in save.c), so restoring one cannot
 * overflow it, and "%dd1" with a large fung_hit fits too. */
static char fungi_dmg[32] = "%%%d0";

struct monster monsters[26] =
{
	/* Name		 CARRY	FLAG    str, exp, lvl, amr, hpt, dmg */
	{ MESG(105),	 0,	ISMEAN,	{ XX,  9,   2,   3, ___, "1d6" } },
	{ MESG(106),	 0,	0,	{ XX,  1,   1,   3, ___, "1d2" } },
	{ MESG(107),	 15,	0,	{ XX, 15,   4,   4, ___, "1d6/1d6" } },
	{ MESG(108),	 100,	ISMEAN,	{ XX,6800, 10,  -1, ___, "1d8/1d8/3d10" } },
	{ MESG(109),0,	0,	{ XX,  5,   1,   9, ___, "0d0" } },
		/* NOTE: the damage is %%% so that xstr won't merge this */
		/* string with others, since it is written on in the program */
	{ MESG(110),0,	ISMEAN,	{ XX, 80,   8,   3, ___, fungi_dmg } },
	{ MESG(111),	 10,	0,	{ XX,  7,   1,   5, ___, "1d6" } },
	{ MESG(112),	 0,	ISMEAN,	{ XX,  3,   1,   5, ___, "1d8" } },
	{ MESG(113),0,ISINVIS,{ XX,120,   8,   3, ___, "4d4" } },
	{ MESG(114),	 0,	ISMEAN,	{ XX,  2,   1,   7, ___, "1d2" } },
	{ MESG(115),	 0,	ISMEAN,	{ XX,  1,   1,   7, ___, "1d4" } },
	{ MESG(116),	 0,	0,	{ XX, 10,   3,   8, ___, "1d1" } },
	{ MESG(117),	 30,	0,	{ XX,100,   7,   7, ___, "3d4" } },
	{ MESG(118),	 100,	0,	{ XX, 37,   3,   9, ___, "0d0" } },
	{ MESG(119),	 15,	ISGREED,{ XX,  5,   1,   6, ___, "1d8" } },
	{ MESG(120), 70,	0,	{ XX,4000, 15,   6, ___, "2d12/2d4" } },
	{ MESG(121),	 30,	ISMEAN,	{ XX, 32,   3,   2, ___, "1d2/1d2/1d4" } },
	{ MESG(122),0,	ISMEAN,	{ XX, 20,   5,   2, ___, "0d0/0d0" } },
	{ MESG(123),	 0,	ISMEAN,	{ XX,  2,   1,   5, ___, "1d3" } },
	{ MESG(124),	 50,	ISREGEN|ISMEAN,{ XX, 120, 6, 4, ___, "1d8/1d8/2d6" } },
	{ MESG(125),	 40,	ISMEAN,	{ XX,200,   8,   2, ___, "3d4/3d4/2d5" } },
	{ MESG(126),	 20,	ISREGEN|ISMEAN,{ XX,350,   8,   1, ___, "1d10" } },
	{ MESG(127),	 0,	0,	{ XX, 55,   5,   4, ___, "1d6" } },
	{ MESG(128),	 0,	ISMEAN,	{ XX,190,   7,  -2, ___, "1d3/1d3/1d3/4d6" } },
	{ MESG(129),	 30,	0,	{ XX, 50,   4,   6, ___, "1d6/1d6" } },
	{ MESG(130),	 0,	ISMEAN,	{ XX,  6,   2,   8, ___, "1d8" } }
};
#undef ___
#undef XX

struct magic_item things[NUMTHINGS] = {
    { 0,			27 },	/* potion */
    { 0,			30 },	/* scroll */
    { 0,			17 },	/* food */
    { 0,			 8 },	/* weapon */
    { 0,			 8 },	/* armor */
    { 0,			 5 },	/* ring */
    { 0,			 5 },	/* stick */
};

struct magic_item s_magic[MAXSCROLLS] = {
    { MESG(131),	 8, 140 },
    { MESG(132),		 5, 150 },
    { MESG(133),		 3, 180 },
    { MESG(134),			 5,   5 },
    { MESG(135),		 8, 160 },
    { MESG(136),		27, 100 },
    { MESG(137),		 4, 200 },
    { MESG(138),		 4,  50 },
    { MESG(139),		 7, 165 },
    { MESG(140),		10, 150 },
    { MESG(141),		 5,  75 },
    { MESG(142),		 8, 105 },
    { MESG(143),	 4,  20 },
    { MESG(144),		 1,   5 },
    { MESG(145),		 1, 300 },
};

struct magic_item p_magic[MAXPOTIONS] = {
    { MESG(146),		 8,   5 },
    { MESG(147),		10,   5 },
    { MESG(148),			 8,   5 },
    { MESG(149),		15, 150 },
    { MESG(150),		 2, 100 },
    { MESG(151),		15, 130 },
    { MESG(152),	 6, 130 },
    { MESG(153),	 6, 105 },
    { MESG(154),		 2, 250 },
    { MESG(155),		 5, 200 },
    { MESG(156),		 4, 190 },
    { MESG(157),	14, 130 },
    { MESG(158),		 4,   5 },
    { MESG(159),	 1,   5 },
};

struct magic_item r_magic[MAXRINGS] = {
    { MESG(160),		 9, 400 },
    { MESG(161),		 9, 400 },
    { MESG(162),	 5, 280 },
    { MESG(163),		10, 420 },
    { MESG(164),		10, 310 },
    { MESG(165),		 1,  10 },
    { MESG(166),	10,  10 },
    { MESG(167),		 8, 440 },
    { MESG(168),	 8, 400 },
    { MESG(169),		 4, 460 },
    { MESG(170),		 9, 240 },
    { MESG(171),		 5,  30 },
    { MESG(172),		 7, 470 },
    { MESG(173),		 5, 380 },
};

struct magic_item ws_magic[MAXSTICKS] = {
    { MESG(174),			12, 250 },
    { MESG(175),		 9,  75 },
    { MESG(176),		 3, 330 },
    { MESG(177),			 3, 330 },
    { MESG(178),			 3, 330 },
    { MESG(179),		15, 310 },
    { MESG(180),		10, 170 },
    { MESG(181),		 9,   5 },
    { MESG(182),		11, 350 },
    { MESG(183),		 9, 300 },
    { MESG(184),		 1,   5 },
    { MESG(185),		 5, 340 },
    { MESG(186),		 5,  50 },
    { MESG(187),		 5, 280 },
};

struct h_list helpstr[] = {
    '?',	MESG(188),
    '/',	MESG(189),
    'h',	MESG(190),
    'j',	MESG(191),
    'k',	MESG(192),
    'l',	MESG(193),
    'y',	MESG(194),
    'u',	MESG(195),
    'b',	MESG(196),
    'n',	MESG(197),
    'H',	MESG(198),
    'J',	MESG(199),
    'K',	MESG(200),
    'L',	MESG(201),
    'Y',	MESG(202),
    'U',	MESG(203),
    'B',	MESG(204),
    'N',	MESG(205),
    't',	MESG(206),
    'f',	MESG(207),
    'z',	MESG(208),
    '^',	MESG(209),
    's',	MESG(210),
    '>',	MESG(211),
    '<',	MESG(212),
    '.',	MESG(213),
    'i',	MESG(214),
    'I',	MESG(215),
    'q',	MESG(216),
    'r',	MESG(217),
    'e',	MESG(218),
    'w',	MESG(219),
    'W',	MESG(220),
    'T',	MESG(221),
    'P',	MESG(222),
    'R',	MESG(223),
    'd',	MESG(224),
    'c',	MESG(225),
    'D',	MESG(226),
    'o',	MESG(227),
    '\177',	MESG(228),
    /* ^P (message recall) and F10 (wizard) are listed.
     * ^R (recall) and '!' (shell escape answer) work but are
     * not listed, keeping the list at 46 = 23 rows x
     * 2 columns on the 24-row screen. */
    CTRL('P'),	MESG(229),
    X68K_KEY_F10,	MESG(893),
    ESCAPE,	MESG(230),
    'S',	MESG(232),
    'Q',	MESG(233),
    0, 0
};
