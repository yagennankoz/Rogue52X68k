/* Copyright (c) 1980, 1981, 1982, Michael Toy, Ken Arnold, Glenn Wichman
 * X68000 port changes Copyright (c) 2026 YagenNankoz
 * BSD 3-clause; see LICENSE. */
/*
 * save and restore routines
 *
 * @(#)save.c	4.15 (Berkeley) 5/10/82
 *
 * X68000 port, save/restore in a Human68k file:
 *
 *   - Header (16 bytes): magic "R52S", version u16, flags u16,
 *     payload length u32, payload checksum u32 (FNV-1a).
 *     All multi-byte fields are little-endian with explicit widths;
 *     nothing is a raw struct image.
 *   - Payload: field-by-field serialisation of the game state.
 *     Pointers are index-encoded (room index, pack/lvl_obj list
 *     index, daemon function index); lists are written head-to-tail
 *     and rebuilt in the same order.
 *   - The file is written to a temporary name first and renamed
 *     over the save file, so an interrupted write never leaves a
 *     valid-looking save behind.
 *   - Restore is two-pass: a dry-run validation pass (checksum,
 *     structure boundaries, value ranges) that writes nothing,
 *     then an apply pass.  A damaged save is not deleted; the
 *     player is told and a new game starts.
 *   - Single-use semantics, as in the original: a successful
 *     restore deletes the save file.  Declining the restore offer
 *     (n/ESC) keeps it.
 *   - The screen canvas is saved as character + colour category +
 *     attributes per cell, so the restored screen matches the
 *     saved one under the current colour definition.
 *   - The pack objects' fixed letters
 *     (o_packch) are saved after the pack list, one byte per
 *     object in list order, so letters survive a save/restore
 *     exactly, gaps included.
 *
 * Design choices:
 *   - No XOR encryption (the original's encstr obfuscation
 *     is not used); the definition/option files are plain text
 *     and wizard mode has no password, so
 *     obfuscation would buy nothing.  The checksum still detects
 *     damage.  (Anti-cheat is therefore weaker than the original:
 *     a determined player can edit the file.  Wizard use still
 *     sets noscore, as in the original.)
 *   - The player name is saved (format version 2, appended at
 *     the end of the payload): an explicit name is stored as the
 *     string itself, while an unset name (playing under the
 *     definition's default) is stored as unset, so a restored
 *     game follows the definition in force at restore time,
 *     language switches included, exactly as a fresh default
 *     game would.  Restoring therefore resumes under the name
 *     the game was saved with, whatever the name option says
 *     now; the option file itself is not rewritten by a
 *     restore.  The name option and the current game's name
 *     are one value (editing it on the options screen renames
 *     the character), so a later options write-back persists
 *     the restored name, or drops the name line if the saved
 *     name was unset.  Version 1 saves carry no name and keep
 *     the old behaviour (the name option, or the definition
 *     default when unset).
 *   - fruit/file and the other options are not saved; they
 *     are owned by the option file and the current values
 *     apply to a restored game.
 *   - Generated names that depend on the message definition
 *     (potion colours, ring stones, stick materials, scroll names)
 *     are saved as the actual strings, so they keep the language
 *     they were generated in even if the definition file has since
 *     changed.  ws_type is saved as a wand/staff code and restored
 *     as the current definition's string (its identity is compared
 *     by pointer in sticks.c).
 */

#include <curses.h>
#include <x68k/dos.h>
#include "rogue.h"
#include "optfile.h"

/* Version 2 appends the player name at the end of the
 * payload; version 1 saves (no name) still load.  Bump
 * only when the format changes. */
#define SV_VERSION	2
#define SV_HEADER_SIZE	16
#define SV_MAX_FILE	262144
/* List caps.  These must stay above anything play can
 * produce: a pack can grow past its usual limit after a
 * restore (see the inpack note in sv_parse), floor items
 * and monsters are bounded only by the number of floor
 * cells (wide mode has under 3000), and a greedy monster
 * can collect every item dropped in its room.  The caps
 * exist only to bound allocation from a damaged file,
 * whose payload size already limits the object count. */
#define SV_MAX_PACK	1024
#define SV_MAX_LVL	4096
#define SV_MAX_MONST	4096

/* The header flags field records
 * the mode: bit 0 wide, bit 1 slime (the ranking
 * division the game started in; see rip.c).  A save
 * restores in its recorded mode whatever the wide/slime
 * options say; the options take over again at the next
 * new game.  Declining the offer (or a damaged save)
 * starts the new game in the options' mode and keeps the
 * save.  The sv_* values below describe the save being
 * parsed. */
static int sv_mode;
static int sv_version = SV_VERSION;
static int sv_nrooms = 9;
static int sv_cols = 80;
static int sv_rows = 24;

/* ---------------- writer ---------------- */

struct sv_writer {
    unsigned char *buf;
    int len;
    int cap;
    int err;
};

static void wr_bytes(struct sv_writer *w, const void *p, int n)
{
    if (w->err)
	return;
    if (w->len + n > w->cap) {
	int ncap = w->cap ? w->cap : 8192;
	unsigned char *nb;
	while (ncap < w->len + n)
	    ncap *= 2;
	nb = (unsigned char *) realloc(w->buf, ncap);
	if (nb == NULL) {
	    w->err = 1;
	    return;
	}
	w->buf = nb;
	w->cap = ncap;
    }
    memcpy(w->buf + w->len, p, n);
    w->len += n;
}

static void wr_u8(struct sv_writer *w, int v)
{
    unsigned char b = (unsigned char) v;
    wr_bytes(w, &b, 1);
}

static void wr_u16(struct sv_writer *w, int v)
{
    unsigned char b[2];
    b[0] = (unsigned char) v;
    b[1] = (unsigned char) (v >> 8);
    wr_bytes(w, b, 2);
}

static void wr_u32(struct sv_writer *w, unsigned long v)
{
    unsigned char b[4];
    b[0] = (unsigned char) v;
    b[1] = (unsigned char) (v >> 8);
    b[2] = (unsigned char) (v >> 16);
    b[3] = (unsigned char) (v >> 24);
    wr_bytes(w, b, 4);
}

#define wr_i8	wr_u8
#define wr_i16	wr_u16
#define wr_i32(w, v) wr_u32(w, (unsigned long) (v))

static void wr_str(struct sv_writer *w, const char *s)
{
    if (s == NULL) {
	wr_u16(w, 0xffff);
	return;
    }
    wr_u16(w, (int) strlen(s));
    wr_bytes(w, s, (int) strlen(s));
}

static void wr_coord(struct sv_writer *w, coord *cp)
{
    wr_i16(w, cp->x);
    wr_i16(w, cp->y);
}

/* ---------------- reader ---------------- */

struct sv_reader {
    const unsigned char *buf;
    int len;
    int pos;
    int err;
};

static int rd_u8(struct sv_reader *r)
{
    if (r->err || r->pos + 1 > r->len) {
	r->err = 1;
	return 0;
    }
    return r->buf[r->pos++];
}

static int rd_u16(struct sv_reader *r)
{
    int lo, hi;
    lo = rd_u8(r);
    hi = rd_u8(r);
    return lo | (hi << 8);
}

static int rd_i16(struct sv_reader *r)
{
    int v = rd_u16(r);
    return v >= 0x8000 ? v - 0x10000 : v;
}

static int rd_i8(struct sv_reader *r)
{
    int v = rd_u8(r);
    return v >= 0x80 ? v - 0x100 : v;
}

static unsigned long rd_u32(struct sv_reader *r)
{
    unsigned long v = 0;
    int i;
    for (i = 0; i < 4; i++)
	v |= (unsigned long) rd_u8(r) << (8 * i);
    return v;
}

static long rd_i32(struct sv_reader *r)
{
    return (long) rd_u32(r);
}

static void rd_bytes(struct sv_reader *r, void *p, int n)
{
    if (r->err || r->pos + n > r->len) {
	r->err = 1;
	return;
    }
    if (p != NULL)
	memcpy(p, r->buf + r->pos, n);
    r->pos += n;
}

/* Read a string into buf (NUL-terminated).  Returns 1 if present,
 * 0 if the null marker was read.  Sets err on truncation or if the
 * string exceeds maxlen. */
static int rd_str(struct sv_reader *r, char *buf, int maxlen)
{
    int n = rd_u16(r);
    if (r->err)
	return 0;
    if (n == 0xffff) {
	buf[0] = '\0';
	return 0;
    }
    if (n > maxlen || r->pos + n > r->len) {
	r->err = 1;
	return 0;
    }
    memcpy(buf, r->buf + r->pos, n);
    buf[n] = '\0';
    r->pos += n;
    return 1;
}

static void rd_coord(struct sv_reader *r, coord *cp)
{
    cp->x = (shint) rd_i16(r);
    cp->y = (shint) rd_i16(r);
}

static void sv_chk(struct sv_reader *r, int cond)
{
    if (!cond)
	r->err = 1;
}

static int sv_in(long v, long lo, long hi)
{
    return v >= lo && v <= hi;
}

static void sv_oom(void)
{
    msg(MESG(874), total);
    endwin();
    exit(1);
}

/* ---------------- string storage on restore ---------------- */

/* Strings that the game never frees (object damage strings, potion
 * colours, ...) are interned in this arena, reset on each restore.
 * Strings that reset_state() frees (scroll names, guesses) are
 * malloc'd instead. */
static char sv_arena[8192];
static int sv_arena_used;

static char *sv_intern(const char *s)
{
    int n = (int) strlen(s) + 1;
    char *p;
    if (sv_arena_used + n > (int) sizeof(sv_arena)) {
	p = (char *) malloc(n);
	if (p == NULL)
	    sv_oom();
	strcpy(p, s);
	return p;
    }
    p = sv_arena + sv_arena_used;
    sv_arena_used += n;
    strcpy(p, s);
    return p;
}

static char *sv_strdup(const char *s)
{
    char *p = (char *) malloc(strlen(s) + 1);
    if (p == NULL)
	sv_oom();
    strcpy(p, s);
    return p;
}

/* ---------------- index encoding ---------------- */

/* Unified room index: -1 = NULL, 0..nrooms-1 rooms,
 * nrooms.. passages.  The offset is the mode's room count
 * (9 normal, 16 wide), recorded via the header mode. */
static int sv_room_index(struct room *rp)
{
    if (rp == NULL)
	return -1;
    if (rp >= rooms && rp < rooms + nrooms)
	return (int) (rp - rooms);
    if (rp >= passages && rp < passages + MAXPASS)
	return nrooms + (int) (rp - passages);
    return -1;
}

static struct room *sv_room_ptr(int idx)
{
    if (idx < 0)
	return NULL;
    if (idx < sv_nrooms)
	return &rooms[idx];
    return &passages[idx - sv_nrooms];
}

static int sv_list_index(THING *head, THING *item)
{
    int i = 0;
    THING *tp;
    if (item == NULL)
	return -1;
    for (tp = head; tp != NULL; tp = next(tp), i++)
	if (tp == item)
	    return i;
    return -1;
}

/* t_dest encoding: 0 = NULL, 1 = &hero, 2 = room gold (index is a
 * unified room index), 3 = &lvl_obj[index].o_pos. */
static void sv_dest_encode(THING *tp, int *kind, int *idx)
{
    THING *obj;
    int i;
    *kind = 0;
    *idx = -1;
    if (tp->t_dest == NULL)
	return;
    if (tp->t_dest == &hero) {
	*kind = 1;
	return;
    }
    for (i = 0; i < nrooms; i++)
	if (tp->t_dest == &rooms[i].r_gold) {
	    *kind = 2;
	    *idx = i;
	    return;
	}
    for (i = 0; i < MAXPASS; i++)
	if (tp->t_dest == &passages[i].r_gold) {
	    *kind = 2;
	    *idx = nrooms + i;
	    return;
	}
    i = 0;
    for (obj = lvl_obj; obj != NULL; obj = next(obj), i++)
	if (tp->t_dest == &obj->o_pos) {
	    *kind = 3;
	    *idx = i;
	    return;
	}
    /* Unknown destination: fall back to chasing the hero, which is
     * what find_dest() would produce on the next chase anyway. */
    *kind = 1;
}

/* ---------------- serialisation ---------------- */

static void wr_stats(struct sv_writer *w, struct stats *st)
{
    wr_u32(w, (unsigned long) st->s_str);
    wr_i32(w, st->s_exp);
    wr_i16(w, st->s_lvl);
    wr_i16(w, st->s_arm);
    wr_i16(w, st->s_hpt);
    wr_str(w, st->s_dmg);
    wr_i16(w, st->s_maxhp);
}

static void wr_object(struct sv_writer *w, THING *obj)
{
    wr_i8(w, obj->o_type);
    wr_coord(w, &obj->o_pos);
    wr_str(w, obj->o_text);
    wr_i8(w, obj->o_launch);
    wr_str(w, obj->o_damage);
    wr_str(w, obj->o_hurldmg);
    wr_i16(w, obj->o_count);
    wr_i16(w, obj->o_which);
    wr_i16(w, obj->o_hplus);
    wr_i16(w, obj->o_dplus);
    wr_i16(w, obj->o_ac);
    wr_i16(w, obj->o_flags);
    wr_i16(w, obj->o_group);
}

static void wr_obj_list(struct sv_writer *w, THING *head)
{
    THING *tp;
    int n = 0;
    for (tp = head; tp != NULL; tp = next(tp))
	n++;
    wr_u16(w, n);
    for (tp = head; tp != NULL; tp = next(tp))
	wr_object(w, tp);
}

/* Snapshot of the screen taken before the save prompt, so the
 * restored screen does not show the prompt itself. */
struct sv_snapshot {
    struct plat_cell cell[PLAT_ROWS][PLAT_COLS];
    int cury, curx, cat, attr, auto_cat;
    char huh[128];
    int mpos;
};

/* Serialise the whole game state into w.  snap may be NULL. */
static void sv_serialise(struct sv_writer *w, struct sv_snapshot *snap)
{
    int i, j;
    unsigned long mask;
    THING *tp;
    char lvl[26], wand[26];

    wr_u32(w, seed);
    wr_i32(w, dnum);
    wr_i32(w, level);
    wr_i32(w, max_level);
    wr_i32(w, purse);
    wr_i32(w, food_left);
    wr_i32(w, hungry_state);
    wr_i32(w, no_food);
    wr_i32(w, group);
    wr_i32(w, inpack);
    wr_i32(w, ntraps);
    wr_i32(w, no_move);
    wr_i32(w, no_command);
    wr_i32(w, fung_hit);
    wr_i32(w, quiet);
    wr_i32(w, lastscore);
    wr_i32(w, snap ? snap->mpos : mpos);
    wr_i32(w, x68k_rollwand_get());
    wr_i32(w, x68k_got_genocide_get());

    mask = 0;
    if (after) mask |= 1UL << 0;
    if (amulet) mask |= 1UL << 1;
    if (door_stop) mask |= 1UL << 2;
    if (firstmove) mask |= 1UL << 3;
    if (noscore) mask |= 1UL << 4;
    if (save_msg) mask |= 1UL << 5;
    if (slow_invent) mask |= 1UL << 6;
    if (wizard) mask |= 1UL << 7;
    if (running) mask |= 1UL << 8;
    wr_u32(w, mask);
    wr_i8(w, runch);
    wr_i8(w, take);
    wr_str(w, snap ? snap->huh : huh);

    wr_stats(w, &max_stats);

    /* player (pack list itself is written below) */
    wr_coord(w, &player.t_pos);
    wr_u8(w, player.t_turn);
    wr_i8(w, player.t_type);
    wr_i8(w, player.t_disguise);
    wr_i8(w, player.t_oldch);
    wr_i16(w, player.t_flags);
    wr_stats(w, &player.t_stats);
    wr_i16(w, sv_room_index(player.t_room));

    wr_coord(w, &oldpos);
    wr_i16(w, sv_room_index(oldrp));

    wr_bytes(w, _level, MAXLINES * MAXCOLS);
    wr_bytes(w, _flags, MAXLINES * MAXCOLS);
    wr_bytes(w, _pnum, MAXLINES * MAXCOLS);

    for (i = 0; i < nrooms + MAXPASS; i++) {
	struct room *rp = i < nrooms ? &rooms[i]
				     : &passages[i - nrooms];
	wr_coord(w, &rp->r_pos);
	wr_coord(w, &rp->r_max);
	wr_coord(w, &rp->r_gold);
	wr_i32(w, rp->r_goldval);
	wr_i16(w, rp->r_flags);
	wr_i8(w, rp->r_nexits);
	for (j = 0; j < rp->r_nexits; j++)
	    wr_coord(w, &rp->r_exit[j]);
    }

    x68k_mons_get(lvl, wand);
    wr_bytes(w, lvl, 26);
    wr_bytes(w, wand, 26);
    wr_str(w, monsters['F' - 'A'].m_stats.s_dmg);

    for (i = 0; i < NUMTHINGS; i++) wr_i16(w, things[i].mi_prob);
    for (i = 0; i < MAXSCROLLS; i++) wr_i16(w, s_magic[i].mi_prob);
    for (i = 0; i < MAXPOTIONS; i++) wr_i16(w, p_magic[i].mi_prob);
    for (i = 0; i < MAXRINGS; i++) wr_i16(w, r_magic[i].mi_prob);
    for (i = 0; i < MAXSTICKS; i++) wr_i16(w, ws_magic[i].mi_prob);
    for (i = 0; i < MAXRINGS; i++) wr_i16(w, r_magic[i].mi_worth);

    for (i = 0; i < MAXSCROLLS; i++) wr_str(w, s_names[i]);
    for (i = 0; i < MAXPOTIONS; i++) wr_str(w, p_colors[i]);
    for (i = 0; i < MAXRINGS; i++) wr_str(w, r_stones[i]);
    for (i = 0; i < MAXSTICKS; i++) wr_str(w, ws_made[i]);
    for (i = 0; i < MAXSTICKS; i++)
	wr_u8(w, ws_type[i] == MESG(502) ? 1 : 0);

    for (i = 0; i < MAXSCROLLS; i++) wr_u8(w, s_know[i]);
    for (i = 0; i < MAXPOTIONS; i++) wr_u8(w, p_know[i]);
    for (i = 0; i < MAXRINGS; i++) wr_u8(w, r_know[i]);
    for (i = 0; i < MAXSTICKS; i++) wr_u8(w, ws_know[i]);

    for (i = 0; i < MAXSCROLLS; i++) wr_str(w, s_guess[i]);
    for (i = 0; i < MAXPOTIONS; i++) wr_str(w, p_guess[i]);
    for (i = 0; i < MAXRINGS; i++) wr_str(w, r_guess[i]);
    for (i = 0; i < MAXSTICKS; i++) wr_str(w, ws_guess[i]);

    wr_obj_list(w, pack);
    for (tp = pack; tp != NULL; tp = next(tp))
	wr_u8(w, (unsigned char) tp->o_packch);
    wr_i16(w, sv_list_index(pack, cur_armor));
    wr_i16(w, sv_list_index(pack, cur_weapon));
    wr_i16(w, sv_list_index(pack, cur_ring[LEFT]));
    wr_i16(w, sv_list_index(pack, cur_ring[RIGHT]));

    wr_obj_list(w, lvl_obj);

    {
	int n = 0;
	for (tp = mlist; tp != NULL; tp = next(tp))
	    n++;
	wr_u16(w, n);
	for (tp = mlist; tp != NULL; tp = next(tp)) {
	    int kind, idx;
	    wr_coord(w, &tp->t_pos);
	    wr_u8(w, tp->t_turn);
	    wr_i8(w, tp->t_type);
	    wr_i8(w, tp->t_disguise);
	    wr_i8(w, tp->t_oldch);
	    sv_dest_encode(tp, &kind, &idx);
	    wr_u8(w, kind);
	    wr_i16(w, idx);
	    wr_i16(w, tp->t_flags);
	    wr_stats(w, &tp->t_stats);
	    wr_i16(w, sv_room_index(tp->t_room));
	    wr_obj_list(w, tp->t_pack);
	}
    }

    wr_u16(w, x68k_daemon_count());
    for (i = 0; i < x68k_daemon_count(); i++) {
	int type, func, arg, time;
	x68k_daemon_get(i, &type, &func, &arg, &time);
	wr_i8(w, type);
	wr_i8(w, func);
	wr_i16(w, arg);
	wr_i16(w, time);
    }

    /* screen canvas: character + colour category + attributes */
    if (snap) {
	wr_i16(w, snap->cury);
	wr_i16(w, snap->curx);
	wr_u8(w, snap->cat);
	wr_u8(w, snap->attr);
	wr_u8(w, snap->auto_cat);
    } else {
	wr_i16(w, stdscr->_cury);
	wr_i16(w, stdscr->_curx);
	wr_u8(w, stdscr->cat);
	wr_u8(w, stdscr->attr);
	wr_u8(w, plat_auto_map_cat());
    }
    for (i = 0; i < LINES; i++)
	for (j = 0; j < COLS; j++) {
	    struct plat_cell *cell = snap ? &snap->cell[i][j]
					  : &stdscr->cell[i][j];
	    wr_u16(w, cell->ch);
	    wr_u8(w, cell->cat);
	    wr_u8(w, cell->attr);
	}

    /* Player name (version 2 trailer).  An explicit name is
     * stored verbatim; an unset name (definition default)
     * is stored as unset so the restored game follows the
     * definition in force then. */
    if (optfile_name_explicit()) {
	wr_u8(w, 1);
	wr_str(w, whoami);
    } else {
	wr_u8(w, 0);
	wr_str(w, NULL);
    }
}

static unsigned long sv_checksum(const unsigned char *buf, int len)
{
    unsigned long h = 2166136261UL;
    int i;
    for (i = 0; i < len; i++) {
	h ^= buf[i];
	h *= 16777619UL;
    }
    return h;
}

/* ---------------- parsing (validation / apply) ---------------- */

/* Pointers collected during the apply pass, for index resolution.
 * Counts are recorded in both passes for range validation. */
static THING *sv_pack_ptrs[SV_MAX_PACK];
static unsigned char sv_pack_types[SV_MAX_PACK];
static long sv_inpack_saved;
static THING *sv_lvl_ptrs[SV_MAX_LVL];
static int sv_pack_count;
static int sv_lvl_count;

static void rd_stats(struct sv_reader *r, struct stats *st, int apply)
{
    unsigned long str = rd_u32(r);
    long exp = rd_i32(r);
    int lvl = rd_i16(r);
    int arm = rd_i16(r);
    int hpt = rd_i16(r);
    char dmg[64];
    int present = rd_str(r, dmg, 31);
    int maxhp = rd_i16(r);

    sv_chk(r, present);
    /* s_lvl/s_arm/s_maxhp are char, s_hpt is short.  Deep
     * levels push monster values past +-100 and the char
     * fields wrap (a monster's s_maxhp is roll(s_lvl, 8)
     * truncated to char), so accept the full field width;
     * anything narrower rejects legitimate saves. */
    sv_chk(r, sv_in(lvl, -128, 127));
    sv_chk(r, sv_in(arm, -128, 127));
    sv_chk(r, sv_in(hpt, -32768, 32767));
    sv_chk(r, sv_in(maxhp, -128, 127));
    if (apply && !r->err) {
	st->s_str = (str_t) str;
	st->s_exp = exp;
	st->s_lvl = (shint) lvl;
	st->s_arm = (shint) arm;
	st->s_hpt = (short) hpt;
	st->s_dmg = sv_intern(dmg);
	st->s_maxhp = (shint) maxhp;
    }
}

static int sv_obj_type_ok(int type)
{
    /* MAGIC is a display-only pseudo type (magic
     * detection); it never becomes a real object. */
    return type == POTION || type == SCROLL || type == FOOD ||
	type == WEAPON || type == ARMOR || type == RING ||
	type == STICK || type == GOLD || type == AMULET;
}

/* o_which indexes a per-type table wherever the object is
 * named or used, so it must stay inside that type's table.
 * The bounds are the ones generation and wizard creation
 * already enforce. */
static int sv_obj_which_ok(int type, int which)
{
    switch (type) {
    case POTION: return sv_in(which, 0, MAXPOTIONS - 1);
    case SCROLL: return sv_in(which, 0, MAXSCROLLS - 1);
    case FOOD:   return sv_in(which, 0, 1);
    case WEAPON: return sv_in(which, 0, MAXWEAPONS - 1);
    case ARMOR:  return sv_in(which, 0, MAXARMORS - 1);
    case RING:   return sv_in(which, 0, MAXRINGS - 1);
    case STICK:  return sv_in(which, 0, MAXSTICKS - 1);
    case GOLD:
    case AMULET: return which == 0;
    default:     return 0;
    }
}

/* Read one object.  In the apply pass returns the new THING. */
static THING *rd_object(struct sv_reader *r, int apply, int *type_out)
{
    int type = rd_i8(r);
    coord pos;
    char text[128], damage[64], hurldmg[64];
    int has_text, has_dmg, has_hurl;
    int launch, count, which, hplus, dplus, ac, flags, group;
    THING *obj = NULL;

    rd_coord(r, &pos);
    has_text = rd_str(r, text, 80);
    launch = rd_i8(r);
    has_dmg = rd_str(r, damage, 31);
    has_hurl = rd_str(r, hurldmg, 31);
    count = rd_i16(r);
    which = rd_i16(r);
    hplus = rd_i16(r);
    dplus = rd_i16(r);
    ac = rd_i16(r);
    flags = rd_i16(r);
    group = rd_i16(r);

    sv_chk(r, sv_obj_type_ok(type));
    sv_chk(r, sv_obj_which_ok(type, which));
    sv_chk(r, sv_in(pos.x, 0, sv_cols - 1));
    sv_chk(r, sv_in(pos.y, 0, sv_rows - 1));
    /* o_damage/o_hurldmg are NULL for food/armor/gold.
     * o_count/o_hplus/o_dplus/o_group are char and o_ac is
     * short: enchantment accumulates without limit, a
     * gold pile's amount (o_ac) can be set to any short
     * value by wizard creation, and o_group wraps through
     * negative values as the group counter passes 127.
     * Accept the full field widths. */
    sv_chk(r, sv_in(count, -128, 127));
    sv_chk(r, sv_in(hplus, -128, 127));
    sv_chk(r, sv_in(dplus, -128, 127));
    sv_chk(r, sv_in(ac, -32768, 32767));
    sv_chk(r, sv_in(group, -128, 127));

    if (type_out != NULL)
	*type_out = type;
    if (apply && !r->err) {
	obj = new_item();
	if (obj == NULL)
	    sv_oom();
	obj->o_type = (shint) type;
	obj->o_pos = pos;
	obj->o_text = has_text ? sv_intern(text) : NULL;
	obj->o_launch = (char) launch;
	obj->o_damage = has_dmg ? sv_intern(damage) : NULL;
	obj->o_hurldmg = has_hurl ? sv_intern(hurldmg) : NULL;
	obj->o_count = (shint) count;
	obj->o_which = (shint) which;
	obj->o_hplus = (shint) hplus;
	obj->o_dplus = (shint) dplus;
	obj->o_ac = (short) ac;
	obj->o_flags = (short) flags;
	obj->o_group = (shint) group;
    }
    return obj;
}

/* Read an object list.  In the apply pass, builds the list in the
 * saved order and returns its head; ptrs (if non-NULL) collects the
 * items for index resolution.  *count_out receives the count in
 * both passes. */
static THING *rd_obj_list(struct sv_reader *r, int apply, int maxn,
			  THING **ptrs, int *count_out,
			  unsigned char *types)
{
    int n = rd_u16(r);
    int i;
    THING *head = NULL, *tail = NULL;

    sv_chk(r, sv_in(n, 0, maxn));
    if (count_out != NULL)
	*count_out = n;
    if (r->err)
	return NULL;
    for (i = 0; i < n; i++) {
	int otype = 0;
	THING *obj = rd_object(r, apply, &otype);
	if (types != NULL && i < maxn)
	    types[i] = (unsigned char) otype;
	if (r->err)
	    return head;
	if (apply) {
	    if (ptrs != NULL)
		ptrs[i] = obj;
	    obj->l_next = NULL;
	    obj->l_prev = tail;
	    if (tail != NULL)
		tail->l_next = obj;
	    else
		head = obj;
	    tail = obj;
	}
    }
    return head;
}

/* Parse the payload.  apply=0: validation only, writes no game
 * state.  apply=1: fill the (already reset) game state.
 * Returns 0 on success, -1 if the payload is damaged. */
static int sv_parse(const unsigned char *buf, int len, int apply)
{
    struct sv_reader r;
    int i, j;
    char str[128];

    r.buf = buf;
    r.len = len;
    r.pos = 0;
    r.err = 0;
    sv_pack_count = 0;
    sv_lvl_count = 0;
    if (apply)
	sv_arena_used = 0;

    {
	unsigned long seed_v = rd_u32(&r);
	long dnum_v = rd_i32(&r);
	long level_v = rd_i32(&r);
	long max_level_v = rd_i32(&r);
	long purse_v = rd_i32(&r);
	long food_v = rd_i32(&r);
	long hungry_v = rd_i32(&r);
	long no_food_v = rd_i32(&r);
	long group_v = rd_i32(&r);
	long inpack_v = rd_i32(&r);
	long ntraps_v = rd_i32(&r);
	long no_move_v = rd_i32(&r);
	long no_cmd_v = rd_i32(&r);
	long fung_v = rd_i32(&r);
	long quiet_v = rd_i32(&r);
	long lastscore_v = rd_i32(&r);
	long mpos_v = rd_i32(&r);
	long rollwand_v = rd_i32(&r);
	long genocide_v = rd_i32(&r);
	unsigned long mask = rd_u32(&r);
	int runch_v = rd_i8(&r);
	int take_v = rd_i8(&r);
	int has_huh = rd_str(&r, str, 127);

	/* Validation must not be narrower than what play
	 * can produce.  Descent has no depth cap, purse can
	 * go negative (wizard-created gold of negative
	 * amount, dropped and picked up) and grows without
	 * limit, food_left grows without limit under
	 * digestion rings, and the turn counters below
	 * accumulate for as long as the game lasts, so
	 * those carry no upper bound here.  inpack is not
	 * checked at all: it is restored from the file
	 * (clamped at apply time, below), and a pack that
	 * grew through the restore path can legitimately
	 * hold a value outside the usual range. */
	sv_chk(&r, level_v >= 1);
	sv_chk(&r, max_level_v >= 0);
	sv_chk(&r, sv_in(hungry_v, 0, 3));
	sv_chk(&r, no_food_v >= 0);
	sv_chk(&r, group_v >= 0);
	sv_inpack_saved = inpack_v;
	sv_chk(&r, sv_in(ntraps_v, 0, 18));	/* wide cap */
	sv_chk(&r, no_move_v >= 0);
	sv_chk(&r, no_cmd_v >= 0);
	sv_chk(&r, fung_v >= 0);
	sv_chk(&r, quiet_v >= 0);
	sv_chk(&r, sv_in(mpos_v, 0, sv_cols));
	sv_chk(&r, sv_in(rollwand_v, 0, 1000));
	sv_chk(&r, genocide_v == 0 || genocide_v == 1);
	sv_chk(&r, (mask & ~0x1ffUL) == 0);
	sv_chk(&r, has_huh);

	if (apply && !r.err) {
	    seed = seed_v;
	    dnum = (int) dnum_v;
	    level = (int) level_v;
	    max_level = (int) max_level_v;
	    purse = (int) purse_v;
	    food_left = (int) food_v;
	    hungry_state = (int) hungry_v;
	    no_food = (int) no_food_v;
	    group = (int) group_v;
	    ntraps = (int) ntraps_v;
	    no_move = (int) no_move_v;
	    no_command = (int) no_cmd_v;
	    fung_hit = (int) fung_v;
	    quiet = (int) quiet_v;
	    lastscore = (int) lastscore_v;
	    mpos = (int) mpos_v;
	    x68k_rollwand_set((int) rollwand_v);
	    x68k_got_genocide_set((int) genocide_v);
	    after = (mask & (1UL << 0)) != 0;
	    amulet = (mask & (1UL << 1)) != 0;
	    door_stop = (mask & (1UL << 2)) != 0;
	    firstmove = (mask & (1UL << 3)) != 0;
	    noscore = (mask & (1UL << 4)) != 0;
	    save_msg = (mask & (1UL << 5)) != 0;
	    slow_invent = (mask & (1UL << 6)) != 0;
	    wizard = (mask & (1UL << 7)) != 0;
	    running = (mask & (1UL << 8)) != 0;
	    runch = (char) runch_v;
	    take = (char) take_v;
	    plat_strlcpy(huh, 128, str); /* huh[128] in extern.c */
	    playing = TRUE;
	    count = 0;
	}
    }

    rd_stats(&r, &max_stats, apply);

    {
	coord pos;
	int turn, type, disguise, oldch, flags, room_idx;
	rd_coord(&r, &pos);
	turn = rd_u8(&r);
	type = rd_i8(&r);
	disguise = rd_i8(&r);
	oldch = rd_i8(&r);
	flags = rd_i16(&r);
	rd_stats(&r, &player.t_stats, apply);
	room_idx = rd_i16(&r);
	sv_chk(&r, sv_in(pos.x, 0, sv_cols - 1));
	sv_chk(&r, sv_in(pos.y, 0, sv_rows - 1));
	sv_chk(&r, sv_in(room_idx, -1, sv_nrooms + MAXPASS - 1));
	if (apply && !r.err) {
	    player.t_pos = pos;
	    player.t_turn = (bool) turn;
	    player.t_type = (char) type;
	    player.t_disguise = (char) disguise;
	    player.t_oldch = (char) oldch;
	    player.t_flags = (short) flags;
	    player.t_room = sv_room_ptr(room_idx);
	    player.t_dest = NULL;
	}
    }

    {
	coord pos;
	int room_idx;
	rd_coord(&r, &pos);
	room_idx = rd_i16(&r);
	sv_chk(&r, sv_in(pos.x, 0, sv_cols - 1));
	sv_chk(&r, sv_in(pos.y, 0, sv_rows - 1));
	sv_chk(&r, sv_in(room_idx, -1, sv_nrooms + MAXPASS - 1));
	if (apply && !r.err) {
	    oldpos = pos;
	    oldrp = sv_room_ptr(room_idx);
	}
    }

    if (apply && !r.err) {
	memset(_level, 0, MAXLINES * MAXCOLS);
	memset(_flags, 0, MAXLINES * MAXCOLS);
	memset(_pnum, 0, MAXLINES * MAXCOLS);
    }
    rd_bytes(&r, apply ? _level : NULL, MAXLINES * MAXCOLS);
    /* _flags trap bits hold a trap type (0..NTRAPS-1) and
     * _pnum holds a passage number (< MAXPASS); both are
     * used as table indices, so check the raw bytes in
     * the validation pass before they are copied. */
    if (!r.err && r.pos + 2 * MAXLINES * MAXCOLS <= r.len) {
	int k;
	for (k = 0; k < MAXLINES * MAXCOLS; k++) {
	    sv_chk(&r, (r.buf[r.pos + k] & F_TMASK) < NTRAPS);
	    sv_chk(&r, r.buf[r.pos + MAXLINES * MAXCOLS + k]
		   < MAXPASS);
	}
    }
    rd_bytes(&r, apply ? _flags : NULL, MAXLINES * MAXCOLS);
    rd_bytes(&r, apply ? _pnum : NULL, MAXLINES * MAXCOLS);

    for (i = 0; i < sv_nrooms + MAXPASS; i++) {
	coord rpos, rmax, rgold;
	long goldval;
	int flags, nexits, nexits_file;
	coord exits[MAXEXIT];
	rd_coord(&r, &rpos);
	rd_coord(&r, &rmax);
	rd_coord(&r, &rgold);
	goldval = rd_i32(&r);
	flags = rd_i16(&r);
	nexits = rd_i8(&r);
	/* exactly nexits coords follow */
	nexits_file = nexits;
	sv_chk(&r, sv_in(nexits, 0, MAXEXIT));
	if (nexits_file < 0)
	    nexits_file = 0;
	if (nexits_file > MAXEXIT)
	    nexits_file = MAXEXIT;
	for (j = 0; j < nexits_file; j++)
	    rd_coord(&r, &exits[j]);
	sv_chk(&r, sv_in(rpos.x, 0, sv_cols));
	sv_chk(&r, sv_in(rpos.y, 0, sv_rows));
	/* gone rooms carry r_max.x = -LINES (do_rooms) */
	sv_chk(&r, sv_in(rmax.x, -sv_cols, sv_cols));
	sv_chk(&r, sv_in(rmax.y, -sv_rows, sv_rows));
	if (apply && !r.err) {
	    struct room *rp = sv_room_ptr(i);
	    rp->r_pos = rpos;
	    rp->r_max = rmax;
	    rp->r_gold = rgold;
	    rp->r_goldval = (int) goldval;
	    rp->r_flags = (short) flags;
	    rp->r_nexits = (shint) nexits;
	    for (j = 0; j < nexits_file; j++)
		rp->r_exit[j] = exits[j];
	}
    }

    {
	char lvl[26], wand[26];
	int present;
	rd_bytes(&r, lvl, 26);
	rd_bytes(&r, wand, 26);
	for (i = 0; i < 26; i++) {
	    sv_chk(&r, lvl[i] == ' ' ||
		   (lvl[i] >= 'A' && lvl[i] <= 'Z'));
	    sv_chk(&r, wand[i] == ' ' ||
		   (wand[i] >= 'A' && wand[i] <= 'Z'));
	}
	present = rd_str(&r, str, 31);
	sv_chk(&r, present);
	if (apply && !r.err) {
	    x68k_mons_set(lvl, wand);
	    strcpy(monsters['F' - 'A'].m_stats.s_dmg, str);
	}
    }

    {
	static struct magic_item *prob_tables[5];
	static int prob_counts[5];
	int t;
	prob_tables[0] = things;   prob_counts[0] = NUMTHINGS;
	prob_tables[1] = s_magic;  prob_counts[1] = MAXSCROLLS;
	prob_tables[2] = p_magic;  prob_counts[2] = MAXPOTIONS;
	prob_tables[3] = r_magic;  prob_counts[3] = MAXRINGS;
	prob_tables[4] = ws_magic; prob_counts[4] = MAXSTICKS;
	for (t = 0; t < 5; t++)
	    for (i = 0; i < prob_counts[t]; i++) {
		int v = rd_i16(&r);
		sv_chk(&r, sv_in(v, 0, 1000));
		if (apply && !r.err)
		    prob_tables[t][i].mi_prob = (shint) v;
	    }
	for (i = 0; i < MAXRINGS; i++) {
	    int v = rd_i16(&r);
	    /* mi_worth is reset to its base value before
	     * every game, but accept the full field width
	     * so saves written by older versions, where it
	     * accumulated a stone value per game, still
	     * load. */
	    sv_chk(&r, sv_in(v, -32768, 32767));
	    if (apply && !r.err)
		r_magic[i].mi_worth = (short) v;
	}
    }

    for (i = 0; i < MAXSCROLLS; i++) {
	int present = rd_str(&r, str, 80);
	sv_chk(&r, present);
	if (apply && !r.err)
	    s_names[i] = sv_strdup(str);
    }
    for (i = 0; i < MAXPOTIONS; i++) {
	int present = rd_str(&r, str, 80);
	sv_chk(&r, present);
	if (apply && !r.err)
	    p_colors[i] = sv_intern(str);
    }
    for (i = 0; i < MAXRINGS; i++) {
	int present = rd_str(&r, str, 80);
	sv_chk(&r, present);
	if (apply && !r.err)
	    r_stones[i] = sv_intern(str);
    }
    for (i = 0; i < MAXSTICKS; i++) {
	int present = rd_str(&r, str, 80);
	sv_chk(&r, present);
	if (apply && !r.err)
	    ws_made[i] = sv_intern(str);
    }
    for (i = 0; i < MAXSTICKS; i++) {
	int code = rd_u8(&r);
	sv_chk(&r, code == 0 || code == 1);
	if (apply && !r.err)
	    ws_type[i] = code ? MESG(502) : MESG(501);
    }

    /* The know arrays are bool, but the original code ORs a
     * count into p_know[P_MFIND] (potions.c: the number of
     * newly seen monsters from turn_see()), so a saved value
     * can be any nonzero byte, not just 1.  Accept any byte
     * and normalise to bool on apply; requiring 0/1 here
     * rejected legitimate saves as damaged. */
    for (i = 0; i < MAXSCROLLS; i++) {
	int v = rd_u8(&r);
	if (apply && !r.err)
	    s_know[i] = (bool) (v != 0);
    }
    for (i = 0; i < MAXPOTIONS; i++) {
	int v = rd_u8(&r);
	if (apply && !r.err)
	    p_know[i] = (bool) (v != 0);
    }
    for (i = 0; i < MAXRINGS; i++) {
	int v = rd_u8(&r);
	if (apply && !r.err)
	    r_know[i] = (bool) (v != 0);
    }
    for (i = 0; i < MAXSTICKS; i++) {
	int v = rd_u8(&r);
	if (apply && !r.err)
	    ws_know[i] = (bool) (v != 0);
    }

    /* Guesses: typed input is capped at 50 bytes, but
     * confirming an empty naming prompt keeps the stale
     * contents of the formatting buffer, which can hold a
     * longer item name.  Accept up to the buffer size. */
    for (i = 0; i < MAXSCROLLS; i++)
	if (rd_str(&r, str, 127) && apply && !r.err)
	    s_guess[i] = sv_strdup(str);
    for (i = 0; i < MAXPOTIONS; i++)
	if (rd_str(&r, str, 127) && apply && !r.err)
	    p_guess[i] = sv_strdup(str);
    for (i = 0; i < MAXRINGS; i++)
	if (rd_str(&r, str, 127) && apply && !r.err)
	    r_guess[i] = sv_strdup(str);
    for (i = 0; i < MAXSTICKS; i++)
	if (rd_str(&r, str, 127) && apply && !r.err)
	    ws_guess[i] = sv_strdup(str);

    {
	THING *head = rd_obj_list(&r, apply, SV_MAX_PACK,
				  sv_pack_ptrs, &sv_pack_count,
				  sv_pack_types);
	int cur_idx[4];
	/* Fixed pack letters, one byte per pack
	 * object in list order.  Nonzero letters must be unique
	 * 'a'..'z'; 0 is repaired with a first-free letter on
	 * apply. */
	if (!r.err)
	{
	    unsigned char seen[26];
	    int li;
	    for (li = 0; li < 26; li++)
		seen[li] = 0;
	    for (li = 0; li < sv_pack_count; li++)
	    {
		int lc = rd_u8(&r);
		sv_chk(&r, lc == 0 || (lc >= 'a' && lc <= 'z'));
		if (lc >= 'a' && lc <= 'z')
		{
		    sv_chk(&r, !seen[lc - 'a']);
		    seen[lc - 'a'] = 1;
		}
		if (apply && !r.err)
		    sv_pack_ptrs[li]->o_packch = (char) lc;
	    }
	}
	for (i = 0; i < 4; i++) {
	    cur_idx[i] = rd_i16(&r);
	    sv_chk(&r, sv_in(cur_idx[i], -1, sv_pack_count - 1));
	}
	/* Equipment slots must name distinct pack objects
	 * of the matching type, as wear/wield/ring code
	 * guarantees; anything else leaves a slot pointing
	 * at an object that drop/merge can free under it.
	 * The wielded slot (a == 1) is the exception:
	 * wield() refuses only armor, so a staff, potion,
	 * scroll, food or unworn ring can be held. */
	{
	    static const unsigned char want[4] =
		{ ARMOR, WEAPON, RING, RING };
	    int a, b;
	    for (a = 0; a < 4; a++) {
		if (cur_idx[a] < 0 ||
		    cur_idx[a] >= sv_pack_count)
		    continue;
		if (a == 1)
		    sv_chk(&r, sv_pack_types[cur_idx[a]] != ARMOR);
		else
		    sv_chk(&r, sv_pack_types[cur_idx[a]] == want[a]);
		for (b = a + 1; b < 4; b++)
		    sv_chk(&r, cur_idx[a] != cur_idx[b]);
	    }
	}
	if (apply && !r.err) {
	    int n = 0;
	    THING *tp;
	    pack = head;
	    cur_armor = cur_idx[0] >= 0 ? sv_pack_ptrs[cur_idx[0]] : NULL;
	    cur_weapon = cur_idx[1] >= 0 ? sv_pack_ptrs[cur_idx[1]] : NULL;
	    cur_ring[LEFT] = cur_idx[2] >= 0 ? sv_pack_ptrs[cur_idx[2]] : NULL;
	    cur_ring[RIGHT] = cur_idx[3] >= 0 ? sv_pack_ptrs[cur_idx[3]] : NULL;
	    /* inpack counts merged stack units as well as
	     * objects, so it cannot be rebuilt from the
	     * list alone: rebuilding it as the object count
	     * makes later split-drops drive it negative and
	     * eventually bypasses the pack-full check.
	     * Restore the saved value, clamped to at least
	     * the object count. */
	    for (tp = pack; tp != NULL; tp = next(tp))
		n++;
	    inpack = sv_inpack_saved > n
		? (int) sv_inpack_saved : n;
	    /* Rebuild letter occupancy from the restored
	     * letters. */
	    pack_ch_rebuild();
	}
    }

    {
	THING *head = rd_obj_list(&r, apply, SV_MAX_LVL,
				  sv_lvl_ptrs, &sv_lvl_count, NULL);
	if (apply && !r.err)
	    lvl_obj = head;
    }

    {
	int n = rd_u16(&r);
	THING *head = NULL, *tail = NULL;
	sv_chk(&r, sv_in(n, 0, SV_MAX_MONST));
	for (i = 0; i < n && !r.err; i++) {
	    coord pos;
	    int turn, type, disguise, oldch, kind, idx, flags, room_idx;
	    struct stats st;
	    THING *mpack;
	    THING *tp = NULL;
	    rd_coord(&r, &pos);
	    turn = rd_u8(&r);
	    type = rd_i8(&r);
	    disguise = rd_i8(&r);
	    oldch = rd_i8(&r);
	    kind = rd_u8(&r);
	    idx = rd_i16(&r);
	    flags = rd_i16(&r);
	    rd_stats(&r, &st, apply);
	    room_idx = rd_i16(&r);
	    mpack = rd_obj_list(&r, apply, SV_MAX_PACK, NULL, NULL, NULL);

	    sv_chk(&r, sv_in(pos.x, 0, sv_cols - 1));
	    sv_chk(&r, sv_in(pos.y, 0, sv_rows - 1));
	    sv_chk(&r, type >= 'A' && type <= 'Z');
	    sv_chk(&r, sv_in(kind, 0, 3));
	    if (kind == 2)
		sv_chk(&r, sv_in(idx, 0, sv_nrooms + MAXPASS - 1));
	    if (kind == 3)
		sv_chk(&r, sv_in(idx, 0, sv_lvl_count - 1));
	    sv_chk(&r, sv_in(room_idx, -1, sv_nrooms + MAXPASS - 1));

	    if (apply && !r.err) {
		tp = new_item();
		if (tp == NULL)
		    sv_oom();
		tp->t_pos = pos;
		tp->t_turn = (bool) turn;
		tp->t_type = (char) type;
		tp->t_disguise = (char) disguise;
		tp->t_oldch = (char) oldch;
		switch (kind) {
		case 1: tp->t_dest = &hero; break;
		case 2: tp->t_dest = &sv_room_ptr(idx)->r_gold; break;
		case 3: tp->t_dest = &sv_lvl_ptrs[idx]->o_pos; break;
		default: tp->t_dest = NULL; break;
		}
		tp->t_flags = (short) flags;
		tp->t_stats = st;
		tp->t_room = sv_room_ptr(room_idx);
		tp->t_pack = mpack;
		tp->l_next = NULL;
		tp->l_prev = tail;
		if (tail != NULL)
		    tail->l_next = tp;
		else
		    head = tp;
		tail = tp;
	    }
	}
	if (apply && !r.err) {
	    THING *tp;
	    mlist = head;
	    /* _monst plane rebuilt by reachability scan */
	    for (i = 0; i < MAXLINES * MAXCOLS; i++)
		_monst[i] = NULL;
	    for (tp = mlist; tp != NULL; tp = next(tp))
		moat(tp->t_pos.y, tp->t_pos.x) = tp;
	}
    }

    {
	int n = rd_u16(&r);
	sv_chk(&r, n == x68k_daemon_count());
	for (i = 0; i < n && !r.err; i++) {
	    int type = rd_i8(&r);
	    int func = rd_i8(&r);
	    int arg = rd_i16(&r);
	    int time = rd_i16(&r);
	    sv_chk(&r, sv_in(type, 0, 2));
	    sv_chk(&r, sv_in(func, -1, x68k_daemon_nfuncs() - 1));
	    sv_chk(&r, type == 0 ? func == -1 : func >= 0);
	    sv_chk(&r, sv_in(arg, -100, 100));
	    /* time has no upper bound: lengthen() adds to a
	     * running fuse on every repeated confusion, and
	     * an emptied slot keeps its stale value. */
	    if (apply && !r.err)
		x68k_daemon_set(i, type, func, arg, time);
	}
    }

    {
	int cury = rd_i16(&r);
	int curx = rd_i16(&r);
	int cat = rd_u8(&r);
	int attr = rd_u8(&r);
	int auto_cat = rd_u8(&r);
	sv_chk(&r, sv_in(cury, 0, sv_rows - 1));
	sv_chk(&r, sv_in(curx, 0, sv_cols - 1));
	sv_chk(&r, sv_in(cat, 0, PLAT_CAT_MAX - 1));
	sv_chk(&r, (attr & ~(PLAT_ATTR_REVERSE | PLAT_ATTR_BOLD)) == 0);
	sv_chk(&r, auto_cat == 0 || auto_cat == 1);
	for (i = 0; i < sv_rows; i++)
	    for (j = 0; j < sv_cols; j++) {
		int ch = rd_u16(&r);
		int ccat = rd_u8(&r);
		int cattr = rd_u8(&r);
		sv_chk(&r, sv_in(ccat, 0, PLAT_CAT_MAX - 1));
		sv_chk(&r, (cattr & ~(PLAT_ATTR_REVERSE |
				      PLAT_ATTR_BOLD |
				      PLAT_ATTR_MAPFACE)) == 0);
		if (apply && !r.err) {
		    stdscr->cell[i][j].ch = (unsigned short) ch;
		    stdscr->cell[i][j].cat = (unsigned char) ccat;
		    stdscr->cell[i][j].attr = (unsigned char) cattr;
		}
	    }
	if (apply && !r.err) {
	    stdscr->_cury = cury;
	    stdscr->_curx = curx;
	    stdscr->cat = cat;
	    stdscr->attr = attr;
	    plat_set_auto_map_cat(auto_cat);
	    plat_invalidate();
	}
    }

    /* Player name trailer (version 2; version 1 saves end
     * at the canvas and keep the name option / default).
     * whoami holds MAXSTR bytes, so an explicit name is at
     * most MAXSTR-1 bytes; an empty explicit string cannot
     * be produced by play (clearing unsets instead) but is
     * accepted and treated as unset rather than letting an
     * empty name reach the tombstone. */
    if (sv_version >= 2) {
	int explicit = rd_u8(&r);
	int present = rd_str(&r, str, MAXSTR - 1);
	sv_chk(&r, explicit == 0 || explicit == 1);
	sv_chk(&r, explicit ? present : !present);
	if (apply && !r.err) {
	    if (explicit && str[0] != '\0') {
		plat_strlcpy(whoami, MAXSTR, str);
		optfile_name_mark_explicit();
	    } else {
		/* unset: main() substitutes the current
		 * definition's default name */
		whoami[0] = '\0';
		optfile_name_clear_explicit();
	    }
	}
    }

    if (r.err || r.pos != r.len)
	return -1;
    return 0;
}

/* ---------------- file I/O ---------------- */

/* Temporary name for the atomic replace: same directory as the
 * save file, extension replaced with .TMP (Human68k 8.3 names). */
static void sv_tmp_name(const char *path, char *out, int outsize)
{
    int i, n = (int) strlen(path);
    int dot = -1, slash = -1;
    for (i = 0; i < n; i++) {
	if (path[i] == '/' || path[i] == '\\' || path[i] == ':')
	    slash = i;
	if (path[i] == '.')
	    dot = i;
    }
    if (dot > slash)
	n = dot;
    if (n > outsize - 5)
	n = outsize - 5;
    memcpy(out, path, n);
    strcpy(out + n, ".TMP");
}

static int sv_write_all(int fd, const unsigned char *buf, int len)
{
    while (len > 0) {
	int n = _dos_write(fd, (char *) buf, len);
	if (n <= 0)
	    return -1;
	buf += n;
	len -= n;
    }
    return 0;
}

/* Write header+payload via a temporary file, then rename over the
 * save file.  Returns 0 on success. */
static int sv_write_file(const unsigned char *payload, int len)
{
    char tmp[MAXSTR + 8];
    unsigned char header[SV_HEADER_SIZE];
    int fd;

    sv_tmp_name(file_name, tmp, sizeof(tmp));
    memcpy(header, "R52S", 4);
    header[4] = SV_VERSION & 0xff;
    header[5] = (SV_VERSION >> 8) & 0xff;
    header[6] = (wide_mode | (slime_mode << 1)) & 0xff; /* mode */
    header[7] = 0;
    header[8] = (unsigned char) len;
    header[9] = (unsigned char) (len >> 8);
    header[10] = (unsigned char) (len >> 16);
    header[11] = (unsigned char) (len >> 24);
    {
	unsigned long sum = sv_checksum(payload, len);
	header[12] = (unsigned char) sum;
	header[13] = (unsigned char) (sum >> 8);
	header[14] = (unsigned char) (sum >> 16);
	header[15] = (unsigned char) (sum >> 24);
    }

    fd = _dos_create(tmp, 0x20);
    if (fd < 0)
	return -1;
    if (sv_write_all(fd, header, SV_HEADER_SIZE) < 0 ||
	sv_write_all(fd, payload, len) < 0) {
	_dos_close(fd);
	_dos_delete(tmp);
	return -1;
    }
    if (_dos_close(fd) < 0) {
	_dos_delete(tmp);
	return -1;
    }
    _dos_delete(file_name);	/* may not exist; rename needs it gone */
    if (_dos_rename(tmp, file_name) < 0)
	return -1;	/* tmp left behind for manual recovery */
    return 0;
}

/* Read the whole save file.  Returns a malloc'd buffer and its
 * length, or NULL if the file cannot be opened / is too large. */
static unsigned char *sv_read_file(int *len_out)
{
    int fd = _dos_open(file_name, 0);
    unsigned char *buf;
    int len = 0, cap = 32768;

    if (fd < 0)
	return NULL;
    buf = (unsigned char *) malloc(cap);
    if (buf == NULL) {
	_dos_close(fd);
	return NULL;
    }
    for (;;) {
	int n;
	if (len == cap) {
	    unsigned char *nb;
	    if (cap >= SV_MAX_FILE) {
		free(buf);
		_dos_close(fd);
		return NULL;
	    }
	    cap *= 2;
	    nb = (unsigned char *) realloc(buf, cap);
	    if (nb == NULL) {
		free(buf);
		_dos_close(fd);
		return NULL;
	    }
	    buf = nb;
	}
	n = _dos_read(fd, (char *) (buf + len), cap - len);
	if (n < 0) {
	    free(buf);
	    _dos_close(fd);
	    return NULL;
	}
	if (n == 0)
	    break;
	len += n;
    }
    _dos_close(fd);
    *len_out = len;
    return buf;
}

/* ---------------- entry points ---------------- */

/*
 * save_game:
 *	Implement the "save game" command.  Asks for confirmation
 *	(the file name comes from the "file" option), writes the
 *	save, and exits, as in the original.  A failed write leaves
 *	the game running.
 */
save_game()
{
    struct sv_snapshot *snap;
    struct sv_writer w;
    int ch;

    snap = (struct sv_snapshot *) malloc(sizeof(*snap));
    if (snap == NULL) {
	msg(MESG(883), file_name);
	return FALSE;
    }
    memcpy(snap->cell, stdscr->cell, sizeof(snap->cell));
    snap->cury = stdscr->_cury;
    snap->curx = stdscr->_curx;
    snap->cat = stdscr->cat;
    snap->attr = stdscr->attr;
    snap->auto_cat = plat_auto_map_cat();
    strcpy(snap->huh, huh);
    snap->mpos = mpos;

    /* Prompt issued once; an invalid key leaves its error
     * standing while the next key is read (message
     * rule, as in get_item). */
    mpos = 0;
    x68k_log_prompt();
    msg(MESG(880), file_name);
    for (;;) {
	ch = readchar();
	mpos = 0;
	if (ch == ESCAPE || ch == 'n' || ch == 'N') {
	    free(snap);
	    x68k_log_discard();
	    msg("");
	    return FALSE;
	}
	if (ch == 'y' || ch == 'Y')
	    break;
	x68k_log_prompt(); /* error stands as prompt */
	msg(MESG(887));
    }

    w.buf = NULL;
    w.len = 0;
    w.cap = 0;
    w.err = 0;
    sv_serialise(&w, snap);
    free(snap);
    if (w.err || sv_write_file(w.buf, w.len) < 0) {
	free(w.buf);
	mpos = 0;	/* prompt answered: no --More-- before the error */
	msg(MESG(883), file_name);
	return FALSE;
    }
    free(w.buf);

    /* Saved: exit the process, as the original did. */
    endwin();
    exit(0);
    return FALSE;
}

/*
 * auto_save:
 *	Signals are omitted in this port; this is only reached
 *	from the original's memory-poking sanity check in
 *	command(), so treat it as fatal.
 */
auto_save()
{
    fatal(MESG(864));
    return FALSE;
}

/*
 * x68k_save_offer:
 *	Called once at startup, before the name prompt, with the game
 *	state already reset.  If a save file exists, offer to restore
 *	it.  Returns 1 if restored (caller skips new-game setup),
 *	0 if there is no save or the player declined (save kept),
 *	-1 if the save is damaged (message shown, save kept, caller
 *	starts a new game).
 *
 *	Wizard/noscore state is part of the save, so a wizard game
 *	restores as a wizard game and stays unscored, as in the
 *	original.  The original's restore anti-cheat checks (link
 *	count / inode games) are omitted with the rest of the Unix
 *	machinery; single-use deletion is the remaining guard.
 */
int x68k_save_offer(void)
{
    unsigned char *buf;
    int len;
    int version;
    unsigned long payload_len, sum;
    const unsigned char *payload;
    int ch;

    buf = sv_read_file(&len);
    if (buf == NULL)
	return 0;

    if (len < SV_HEADER_SIZE || memcmp(buf, "R52S", 4) != 0) {
	free(buf);
	goto damaged;
    }
    version = buf[4] | (buf[5] << 8);
    payload_len = (unsigned long) buf[8] |
	((unsigned long) buf[9] << 8) |
	((unsigned long) buf[10] << 16) |
	((unsigned long) buf[11] << 24);
    sum = (unsigned long) buf[12] |
	((unsigned long) buf[13] << 8) |
	((unsigned long) buf[14] << 16) |
	((unsigned long) buf[15] << 24);
    if (version < 1 || version > SV_VERSION ||
	payload_len != (unsigned long) (len - SV_HEADER_SIZE)) {
	free(buf);
	goto damaged;
    }
    sv_version = version;
    payload = buf + SV_HEADER_SIZE;
    /* Mode from the header.
     * The offer prompt itself is shown in the option's
     * geometry; the mode switches only on a validated
     * restore, below. */
    sv_mode = buf[6] | (buf[7] << 8);
    if (sv_mode < 0 || sv_mode > 3) {
	free(buf);
	goto damaged;
    }
    sv_nrooms = (sv_mode & 1) ? 16 : 9;
    sv_cols = (sv_mode & 1) ? 96 : 80;
    sv_rows = (sv_mode & 1) ? 31 : 24;

    clear();
    plat_wset_cat(stdscr, PLAT_CAT_PROMPT);
    mvaddstr(0, 0, MESG(881));
    refresh();
    for (;;) {
	ch = readchar();
	if (ch == 'y' || ch == 'Y' || ch == 'n' || ch == 'N' ||
	    ch == ESCAPE)
	    break;
    }
    if (ch != 'y' && ch != 'Y') {
	free(buf);
	return 0;
    }

    if (sv_checksum(payload, (int) payload_len) != sum ||
	sv_parse(payload, (int) payload_len, 0) < 0) {
	free(buf);
	goto damaged;
    }
    /* Validation passed; apply.  Switch mode/geometry to
     * the save's recorded mode first, so the
     * restored canvas and dungeon match.  The state was
     * reset by the caller, so lists/names are built from
     * scratch and total/inpack/_monst are rebuilt by
     * reachability in sv_parse(). */
    x68k_apply_mode(sv_mode);
    clear();
    if (sv_parse(payload, (int) payload_len, 1) < 0) {
	/* Cannot happen after a clean validation pass. */
	free(buf);
	goto damaged;
    }
    free(buf);
    _dos_delete(file_name);	/* single use, as in the original */
    x68k_status_reset();
    plat_invalidate();
    refresh();
    return 1;

damaged:
    plat_set_auto_map_cat(FALSE);
    clear();
    /* Row 2 is a map row; put the prompt on the
     * text face so the Japanese definition does not garble */
    plat_set_text_rows(stdscr, 1UL << 2);
    plat_wset_cat(stdscr, PLAT_CAT_PROMPT);
    mvaddstr(0, 0, MESG(882));
    mvaddstr(2, 0, MESG(11));
    refresh();
    wait_for(' ');
    plat_set_text_rows(stdscr, 0);
    plat_set_auto_map_cat(TRUE);
    return -1;
}

/*
 * restore:
 *	Original entry point (file argument from the command line).
 *	Not used in this port; x68k_save_offer() above is the path.
 */
restore(file, envp)
char *file;
char **envp;
{
    (void)file;
    (void)envp;
    return FALSE;
}
