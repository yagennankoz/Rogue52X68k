/* Copyright (c) 2026 YagenNankoz
 * BSD 3-clause; see LICENSE. */
/* optfile.h - persistent options.
 *
 * Options live in a dedicated text file (ROGUE52.OPT in the
 * current directory), one "key = value" per line.  All
 * sixteen options are persisted: the original nine
 * (terse/jump/step/askme/passgo, name/fruit/file), the
 * monochrome switch (mono), the message / colour definition
 * file names (mesg/color), the wide mode switch (wide),
 * the pane display switch (pane), and the background image
 * auto-load switch and image file name (panebg/bgfile).
 *
 * Saving rewrites only the value part of known-key lines;
 * comments, unknown lines and line order are preserved, and
 * missing keys are appended.  A missing file is created with
 * every item.  Write failures are reported to the caller but
 * never stop the game.
 *
 * The six string options are the exceptions: unless the
 * user set one explicitly (a line in the file, a change on
 * the options screen, or a name typed at the startup
 * prompt), no line is written for it and the built-in
 * default applies.  An unset fruit takes its default from
 * the message definition in force (MESG(2)), so switching
 * definitions also switches the default fruit; an unset
 * player name leaves the startup prompt without a default,
 * and accepting the prompt empty plays under the
 * definition's default name (MESG(5)) without persisting
 * it.  Unset file / mesg / color use the default file
 * names below.  An explicit value always wins and is never
 * overwritten by a definition switch.  Clearing a value
 * on the options screen (or an empty line in the file)
 * returns to the unset state, and saving then removes any
 * such line from the file.
 */
#ifndef OPTFILE_H
#define OPTFILE_H

#define OPTFILE_NAME "ROGUE52.OPT"
#define OPTFILE_TMP  "ROGUE52.TMP"

/* Default save file name (the mesg / color defaults are
 * MESG_DEFAULT_FILE / COLOR_DEFAULT_FILE /
 * PLAT_BG_DEFAULT_FILE). */
#define OPTFILE_DEFAULT_SAVE "rogue.sav"

/* Snapshot of every option value, for change detection around
 * the options screen (and for reverting a definition file name
 * that cannot be opened). */
struct opt_snapshot {
    int terse, slime, jump, step, askme, passgo, mono, wide, pane;
    int panebg;
    int fruit_explicit;
    int name_explicit;
    int file_explicit;
    int mesg_explicit;
    int color_explicit;
    int bgfile_explicit;
    char name[80];
    char fruit[80];
    char file[80];
    char mesg[80];
    char color[80];
    char bgfile[80];
};

void opt_snapshot_take(struct opt_snapshot *snap);

/* Non-zero if any current option value differs from snap. */
int opt_snapshot_changed(const struct opt_snapshot *snap);

/* Load ROGUE52.OPT into the option globals (which the caller has
 * first set to the built-in defaults).  Unknown keys, malformed
 * lines and unparsable values are ignored item by item, so a
 * broken file still starts the game.  If the file does not exist
 * it is created with the current (default) values.
 * Returns 0 = loaded, 1 = created, -1 = could not read/create
 * (defaults kept, game continues). */
int optfile_load(void);

/* Parse command-line startup parameters: [--]key=value for
 * any option (bare --key / --no-key for booleans), a bare
 * number for the fixed seed, -h/--help for usage.  Call
 * before the display comes up.  Returns 0 to run, 1 for
 * help, -1 for a bad argument; usage is printed either
 * way for the latter two.  The seed is reported through
 * seed_out / have_seed_out. */
int optfile_parse_args(int argc, char **argv,
		       unsigned long *seed_out, int *have_seed_out);

/* Apply the parsed command-line overrides over the loaded
 * option-file values.  They hold for this process only and
 * are kept out of optfile_save() write-backs unless the
 * player changes the option in game. */
void optfile_apply_cmdline(void);

/* Non-zero if --score / -s / --ranking was given: show the
 * ranking board for the wide/slime division in force and
 * exit without starting a game. */
int optfile_show_score(void);

/* Write the current option values back to ROGUE52.OPT, preserving
 * comments / unknown lines / order.  Returns 0 on success, -1 on
 * failure (the previous file is left in place where possible). */
int optfile_save(void);

/* Non-zero if the fruit name was set explicitly (option file or
 * options screen), so the definition-file default must not
 * replace it. */
int optfile_fruit_explicit(void);

/* Mark the fruit name as explicitly set (options screen edit). */
void optfile_fruit_mark_explicit(void);

/* Return the fruit name to the unset (definition-default) state;
 * the next save removes any fruit line from the file. */
void optfile_fruit_clear_explicit(void);

/* Non-zero if the player name was set explicitly (option file,
 * options screen, or typed at the startup prompt), so it is
 * persisted and offered as the prompt default. */
int optfile_name_explicit(void);

/* Mark the player name as explicitly set. */
void optfile_name_mark_explicit(void);

/* Return the player name to the unset state; the next save
 * removes any name line from the file. */
void optfile_name_clear_explicit(void);

/* Same explicit/unset tracking for the file, mesg and color
 * file names: while unset, the default file name applies
 * and no line is written back.  The mark/clear functions
 * take the new explicit state (non-zero = explicit), so a
 * failed definition reload can restore the snapshot state
 * together with the snapshot value. */
int optfile_file_explicit(void);
void optfile_file_set_explicit(int explicit);
int optfile_mesg_explicit(void);
void optfile_mesg_set_explicit(int explicit);
int optfile_color_explicit(void);
void optfile_color_set_explicit(int explicit);
int optfile_bgfile_explicit(void);
void optfile_bgfile_set_explicit(int explicit);

#endif /* OPTFILE_H */
