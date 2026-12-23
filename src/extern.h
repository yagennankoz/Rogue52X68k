/* Copyright (c) 1980, 1981, 1982, Michael Toy, Ken Arnold, Glenn Wichman
 * X68000 port changes Copyright (c) 2026 YagenNankoz
 * BSD 3-clause; see LICENSE. */
/*
 * Defines for things used in mach_dep.c
 *
 * @(#)extern.h	4.3 (Berkeley) 4/2/82
 */

/*
 * Don't change the constants, since they are used for sizes in many
 * places in the program.
 */

#define MAXSTR		80	/* maximum length of strings */
#define MAXLINES	32	/* maximum number of screen lines used */
#define MAXCOLS		96	/* capacity (wide width);
				   effective COLS is 80 or 96 */

#define RN		(((seed = seed*11109+13849) >> 16) & 0xffff)

/*
 * Now all the global variables
 */

extern bool	after, amulet, askme, door_stop, slime_opt,
		firstmove, in_shell, jump, mono, noscore, p_know[], passgo,
		playing, r_know[], running, s_know[], save_msg,
		slow_invent, terse, wide, pane_opt, panebg_opt,
		wizard, ws_know[];

extern unsigned char _pnum[];	/* passage-number plane */
extern char	_flags[], _level[], *a_names[], bg_file_name[],
		color_file_name[],
		file_name[], fruit[], mesg_file_name[],
		home[], huh[], outbuf[], *p_colors[], *p_guess[],
		prbuf[], *r_guess[], *r_stones[], *release, runch,
		*s_guess[], *s_names[], take, *w_names[], whoami[],
		*ws_guess[], *ws_made[], *ws_type[];

extern int	a_chances[], a_class[], count, dnum, food_left,
		grid_n, nrooms, wide_mode, slime_mode,
		fung_hit, fd, group, hungry_state, inpack, lastscore,
		level, max_level, mpos, no_command, no_food, no_move,
		ntraps, purse, quiet, total;

extern unsigned long seed;

extern WINDOW	*hw;

/*
 * Function types (game-internal only; libc declarations come from
 * the standard headers included by rogue.h)
 */

char	*charge_str(), *inv_name(), *killname(), *monst_name(),
	*monst_name_ch(), *nothing(), *num(),
	*ring_num(), *tr_name(), *vowelstr();

int	auto_save(), doctor(), endit(), leave(), nohaste(), quit(),
	rollwand(), runners(), sight(), stomach(), swander(),
	turn_see(), unconfuse(), unsee();

/* Fixed pack letters */
void	pack_ch_clear(), pack_ch_assign(), pack_ch_release(),
	pack_ch_rebuild();
int	pack_char();
