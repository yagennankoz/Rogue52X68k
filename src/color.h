/* Copyright (c) 2026 YagenNankoz
 * BSD 3-clause; see LICENSE. */
/* color.h - externalised colour definitions.
 *
 * A definition file has two sections:
 *
 *   [palette]
 *   0 = #000000          ; palette 0..15, #RRGGBB ...
 *   4 = 31,0,0           ; ... or exact 0..31 components (r,g,b)
 *
 *   [category]
 *   msg = 3              ; category -> palette index ...
 *   status = 2 bold      ; ... plus optional bold / reverse
 *   detected = 7 reverse
 *
 * RGB notation: #RRGGBB is the recommended form (familiar, colour
 * pickers produce it).  Each component is quantised to the X68000
 * palette's 5 bits (round(v * 31 / 255)); the hardware intensity
 * bit is fixed at 0, matching the built-in defaults.  The r,g,b
 * form (each 0..31) is accepted for exact 5-bit specification.
 * The default file's #RRGGBB values round-trip exactly to the
 * built-in 5-bit defaults.
 *
 * UI categories (msg/status/list/prompt) are drawn via
 * B_PUTMES and may only use palette 0..3; map categories
 * and the pane/log categories (log/pane_label/pane_value/
 * pane_sep/pane_warn, recoloured over all four text
 * planes after B_PUTMES draws them) may use 0..15.
 * Category attributes are ORed with the cell's own attributes
 * (standout etc.) at render time.
 */
#ifndef COLOR_H
#define COLOR_H

#include "plat.h"

/* Default definition file, looked up in the current directory.
 * The option system can select another file; this is
 * the built-in default value of the "color" option. */
#define COLOR_DEFAULT_FILE "COLOR.TXT"

/* Number of definable items: 16 palette entries + all categories. */
#define COLOR_ITEM_COUNT (16 + PLAT_CAT_MAX)

struct color_status {
    int applied;	/* definitions accepted from the file */
    int rejected;	/* definitions refused (parse/range/UI limit) */
    int unknown;	/* names not known to this build */
    int duplicate;	/* items defined more than once (last valid wins) */
    int missing;	/* definable items the file did not define */
};

/* Reset palette + category tables to the built-in defaults. */
void color_init(void);

/* Load a definition file by name.  The file is parsed into local
 * tables seeded with the built-in defaults, then committed at
 * once: a missing, malformed or out-of-range entry leaves that one
 * item at its built-in default, and the palette is applied and the
 * current screen fully redrawn, so an in-game reload takes effect
 * immediately.  Returns 0 on success, -1 if the file cannot be
 * opened (current colours are then kept, so switching to a bad
 * file name does not lose the current scheme).  Safe to call again
 * to reload / switch files. */
int color_load(const char *path);

/* Status of the most recent color_load() attempt. */
const struct color_status *color_last_status(void);

#endif /* COLOR_H */
