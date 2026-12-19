/* Copyright (c) 2026 YagenNankoz
 * BSD 3-clause; see LICENSE. */
/* optfile.h - persistent options.
 *
 * Options live in a dedicated text file (ROGUE52.OPT in the
 * current directory), one "key = value" per line.  All
 * thirteen options are persisted: the original nine
 * (terse/flush/jump/step/askme/passgo, name/fruit/file), the
 * monochrome switch (mono), the message / colour definition
 * file names (mesg/color) and the wide mode switch (wide).
 *
 * Saving rewrites only the value part of known-key lines;
 * comments, unknown lines and line order are preserved, and
 * missing keys are appended.  A missing file is created with
 * every item.  Write failures are reported to the caller but
 * never stop the game.
 */
#ifndef OPTFILE_H
#define OPTFILE_H

#define OPTFILE_NAME "ROGUE52.OPT"
#define OPTFILE_TMP  "ROGUE52.TMP"

/* Snapshot of every option value, for change detection around
 * the options screen (and for reverting a definition file name
 * that cannot be opened). */
struct opt_snapshot {
    int terse, flush, jump, step, askme, passgo, mono, wide;
    char name[80];
    char fruit[80];
    char file[80];
    char mesg[80];
    char color[80];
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

/* Write the current option values back to ROGUE52.OPT, preserving
 * comments / unknown lines / order.  Returns 0 on success, -1 on
 * failure (the previous file is left in place where possible). */
int optfile_save(void);

#endif /* OPTFILE_H */
