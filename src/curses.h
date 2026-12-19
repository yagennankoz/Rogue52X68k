/* Copyright (c) 2026 YagenNankoz
 * BSD 3-clause; see LICENSE. */
/* curses.h - minimal curses-compatible shim over plat.h.
 *
 * The game code includes <curses.h> in 29 files; pointing the
 * include path at this directory lets those files compile against
 * the X68000 platform layer without ncurses.  Only the subset
 * actually used is provided (move/mvaddch/
 * addch/addstr/mvaddstr/refresh/clear/clrtoeol/standout/standend,
 * w* variants for hw, clearok/touchwin/leaveok, inch/mvinch,
 * printw family, initscr/endwin/noecho, stdscr/curscr/hw via
 * newwin, LINES/COLS, getyx, curscr->_curx/_cury).
 */
#ifndef CURSES_H
#define CURSES_H

#include "plat.h"

#ifndef ERR
#define ERR (-1)
#endif
#ifndef OK
#define OK 0
#endif

#endif /* CURSES_H */
