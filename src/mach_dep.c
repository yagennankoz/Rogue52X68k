/* Copyright (c) 1980, 1981, 1982, Michael Toy, Ken Arnold, Glenn Wichman
 * X68000 port changes Copyright (c) 2026 YagenNankoz
 * BSD 3-clause; see LICENSE. */
/*
 * Various installation dependent routines
 *
 * @(#)mach_dep.c	4.23 (Berkeley) 5/19/82
 *
 * X68000 port: the Unix installation-dependent machinery of the
 * original (signals, setuid score file, load-average/user-count
 * checks, lock file, termcap/sgtty handling) is omitted by design.
 * What remains is screen setup, typeahead flushing, and reading
 * the Human68k clock for the dungeon seed and tombstone year.
 * The ranking is kept in ROGUE52.SCR / ROGUE52W.SCR (rip.c).
 */

#include <curses.h>
#include <x68k/dos.h>
#include "rogue.h"

/*
 * setup:
 *	Get starting setup for all games
 */
setup()
{
    if (LINES > MAXLINES)
	LINES = MAXLINES;
    if (COLS > MAXCOLS)
	COLS = MAXCOLS;
    noecho();
}

/*
 * flush_type:
 *	Flush typeahead for traps, etc.
 */
flush_type()
{
    if (fight_flush)
	plat_key_flush();
}

/*
 * Human68k clock.  _GETDATE/_GETTIME return DOS-format packed
 * values: date = ((year-1980)<<9)|(month<<5)|day,
 * time = (hour<<11)|(minute<<5)|(second/2).
 */
int
x68k_year(void)
{
    return ((_dos_getdate() >> 9) & 0x7f) + 1980;
}

unsigned long
x68k_seed(void)
{
    unsigned long s;

    s = (unsigned long)_dos_getdate() * 65536UL +
	(unsigned long)_dos_gettime();
    s ^= (unsigned long)plat_ticks() * 2654435761UL >> 16;
    return s ? s : 1;
}
