# Rogue 5.2 for X68000

A port of **Rogue 5.2** (Toy / Arnold / Wichman, the 4.1BSD version from
around 1982) to the X68000. It runs as a Human68k `.X` executable.

Japanese README: [README.md](README.md) / Game manual: [MANUAL.en.md](MANUAL.en.md)

## Requirements

- X68000 (10 MHz, 1 MB RAM standard configuration assumed)
- Human68k
- Display: 80x24 in normal mode, 96x31 in wide mode (see below).
  The `pane` option gives non-wide games a 96x31 pane display
  (status panel at the right, message log at the bottom)

## Contents

The `bin/` directory holds the executable set.

| File | Description |
|---|---|
| `ROGUE52.X` | Executable (222,926 bytes, MD5 `9d44c1d190944ad06803c042b9203ea1`) |
| `MESG_E.TXT` | English message definitions |
| `MESG_J.TXT` | Japanese message definitions (Shift_JIS) |
| `COLOR.TXT` | Colour definitions |
| `PANEBG.MAG` | Background image (MAG format, 768x512, 16 colours), drawn for the pane areas: dark earth and rock for the map window, a slate tablet for the status, leather for the equipment, cloth for the item list area, wooden planks for the log |
| `PANEBG.PI` | Background image (Pi format), the same picture as `PANEBG.MAG`; select it with `bgfile` to use this one |
| `ROGUE52.OPT` | Sample option file with the defaults |

Put these in one directory and run `ROGUE52.X`. The game also runs
without the definition files, using the built-in defaults (English
messages and the default colour scheme). For Japanese, select
`MESG_J.TXT` as the message file on the options screen (`o`), or add a
`mesg = MESG_J.TXT` line to `ROGUE52.OPT`.

## How to play

Descend into the Dungeons of Doom, retrieve the Amulet of Yendor, and
bring it back to the surface. See [MANUAL.en.md](MANUAL.en.md) for the
command list, items, and monsters. Press `?` in game for help.

Key points:

- Movement: vi keys (h/j/k/l/y/u/b/n), cursor keys, and tenkey
- Shift+direction for a plain run, Ctrl+direction for a careful run
  (pressing another key during a run stops it and is consumed)
- In item-use commands, `*` opens a list you can select from directly
- Ctrl-P redisplays the last message, DEL redraws the screen
- On the ranking screen, SPACE starts a new game and ESC exits
- F10 toggles wizard mode (no password; using it disables scoring)

## Options

Press `o` for the options screen and select items by letter key.
Settings persist in `ROGUE52.OPT`. In addition to the nine original
options (terse / jump / step / askme / passgo / name / fruit / file;
the original flush option is dropped, as this port has no typeahead
queue for it to flush), this port adds:

- `mono`: monochrome display (ignores colour definitions)
- `mesg`: message definition file name
- `color`: colour definition file name
- `wide`: wide mode (96x31 display, 4x4 room grid)
- `pane`: pane display. Even in non-wide games the screen is
  96x31, with status (one item per row), the equipment
  (weapon, armour, both rings) fixed in the right 16 columns (candidate objects are listed
  there in short form while choosing an item), no message line at the top (the
  map starts at the top of the screen), a 7-line message log
  at the bottom left (the latest message sits at the bottom
  of the log from the start) and a prompt-only bottom line
  below it (ROLL UP/DOWN pages through past
  messages; no --More-- wait while messages fit in the log). The dungeon
  stays 3x3 and no ranking division is added; ignored in wide mode
- `panebg`: automatically load and show the background image
  (MAG or Pi format; off by default, as it is an extra -- enable it on the options screen or with `--panebg`). While enabled it is shown in normal,
  wide and pane display and on the full-screen text (name prompt,
  tombstone, ranking) alike; the bundled image is drawn for
  the pane areas (dark earth and rock for the map window, a slate
  tablet for the status, leather for the equipment, cloth for the
  item list area, wooden planks for the log), so those
  boundaries do not line up in the other geometries.
  It is not shown in monochrome display. A missing or unreadable
  file simply means no background; the game starts normally
  (leaving the options screen then reports the failed load)
- `bgfile`: background image file name (default `PANEBG.MAG`). The
  format is judged by the file contents, not the name. 16-colour
  MAG and Pi images are accepted, including ones made for other
  machines. A MAG image is drawn at the position given in its
  header and a Pi image at the top-left, within 1024x1024; the
  top-left 768x512 is what shows on screen, and any part the image
  does not cover takes its palette colour 0. The top 5 bits of each
  palette component are used, and the aspect ratio of 200-line
  images is not corrected. A 256-colour image, a Pi image that is
  not 4 planes, or an image reaching beyond 1024x1024 simply means
  no background. The PIC format is not supported. The file is looked up in the current
  directory, like the definition files. Replacing the file under
  the same name takes effect on the next start (or after toggling
  the option off and on); after a failed load, placing the file
  and re-entering the options screen retries it
- `slime`: replace the S-slot snake with the PC Rogue (Epyx) slime,
  found on levels 2-11: 2 hit dice, armour class 8, 1d3 damage;
  sluggish (acts every other turn) unless next to you, and when
  your attack misses it, it
  divides with 74% probability (the child is a fresh slime on a
  free neighbouring cell; the parent keeps its hit points).  The
  Changing it asks whether to restart at once; answering No
  applies it from the next game (the current game keeps its
  monsters).  Rankings are kept separately for normal / wide /
  slime / wide+slime (judged by the mode at the start of the
  game; the mode is recorded in the save, so a restored game
  returns to its saved division)

askme and passgo default to on (an existing `ROGUE52.OPT` takes
precedence). Unless `fruit` is set explicitly, the fruit name comes
from the message definition (`slime-mold` in the English definition).
String options show their current value for editing, with a vertical caret bar shown between characters at the insertion point (cursor keys move, typing inserts, BS/DEL erase, HOME/CLR go to the start/end, Ctrl-U clears).
Erasing any string option (`name` / `fruit` / `file` / `mesg` / `color`) completely and pressing RETURN unsets it again: its line is removed from `ROGUE52.OPT` and the default returns
(the fruit returns to the definition default, the startup name prompt no longer offers a stored default, and `file` / `mesg` / `color` return to `rogue.sav` / `MESG_E.TXT` / `COLOR.TXT`). Unset string options are not written to `ROGUE52.OPT` at all. Leaving the options screen reloads both definition files,
so you can edit a file in place, enter and leave the options screen,
and see the change immediately.

Text input (name entry, call naming, string options) accepts
full-width (Shift_JIS) characters and halfwidth kana, via a FEP,
full-width input mode, or kana mode; BS/DEL and cursor movement work
one full-width character at a time.

Every option can also be given on the command line (`ROGUE52
--name=alice --wide --mesg=MESG_J.TXT`, `ROGUE52 --no-wide 12345`;
booleans bare, with `no-`, or as `=true` etc., strings as
`key=value`, an empty value unsets, and leading `--` is optional).
Command-line options override `ROGUE52.OPT` but are not written back
to it; they apply to that run only (changing such an option on the
options screen saves it as usual). Giving `wide`/`slime` starts in
that mode with no restart question, but a restored save resumes in
the mode recorded in the save. A bare number is a fixed seed, `-h` /
`--help` prints usage, and an invalid argument prints an error and
exits. `--score` (also `-s` / `--ranking`) shows the ranking board
only and exits without starting a game; the division follows the
wide/slime settings in force, so `--score --wide` shows the wide
board and `--score --no-wide --no-slime` the normal one. See "Command-line options" in the manual.

## Wide mode

A 96x31 screen with a 4x4 room grid instead of 3x3. Monster, item, and
trap counts scale with the room count. The ranking is separate from
normal mode (`ROGUE52W.SCR`). Changing the option (or `slime`)
asks whether to restart immediately.

## Save and ranking

- `S` saves the game (default file `rogue.sav`). Saves are single-use:
  a successful restore deletes the save file. Restore is offered at
  startup
- The player name is recorded in the save and resumes regardless of
  the `name` option (a game started under the definition's default
  name records "unset" and resumes under the default name in force
  at restore time; older saves without a recorded name still load
  and use the OPT name or the default, as before)
- Rankings persist in a separate file per mode combination
  (`ROGUE52.SCR` / `ROGUE52W.SCR` / `ROGUE52S.SCR` / `ROGUE5WS.SCR`).
  Multiple entries under the same name are allowed. Wizard use and a
  fixed seed given as an argument disable scoring

## Definition files

### Message definitions (MESG_E.TXT / MESG_J.TXT)

911 messages are externally definable (numbered up to 994, with
unused numbers left as gaps), in section-plus-number form:

```
[section]
123 = "string with %s"
```

- Numbers are stable and shared between languages
- Format specifiers: `%s` / `%d` / `%c` / `%ld` / `%%`, width, and
  positional forms `%1$s`, `%2$d`, `%2$*1$d` (positional width) to
  reorder arguments. Reusing the same argument positionally is not
  allowed (positions up to 16)
- The ranking sentences (917-922) and item-name templates
  (923-951) use named placeholders such as `%{name}s`,
  `%{count}d`, and `%{cause}s`, so it is clear what each value
  means. The available names are listed in the comments on each
  entry in the definition files, and the same name may be reused.
  An unknown name, or mixing named placeholders with positional or
  sequential forms, falls back to the built-in default for that
  entry only
- An entry whose argument types/count differ from the built-in
  default, or that exceeds its fixed slot capacity, falls back to the
  built-in default for that entry only
- The scroll-name syllable table, potion colours, ring stones, stick
  materials, and monster names are also defined here. Already
  generated scroll names keep the old language for the current game
- The Japanese file is Shift_JIS. The parser is not Shift_JIS aware,
  so a definition containing a character whose second byte is 0x5C
  is rejected

The Japanese translation master is `bin/MESG_J.TXT` itself; edit that
file directly to change the translation.

The definition files (`MESG_E.TXT` / `MESG_J.TXT` / `COLOR.TXT`) and
`ROGUE52.OPT` use CR,LF line endings, following the Human68k
convention. Older LF-only files still load (`ROGUE52.OPT` is
normalised to CR,LF when written back).

### Colour definitions (COLOR.TXT)

A 16-colour palette plus 28 categories (wall, floor, passage, door,
monster, item types, ...). Room floor and passage are separate
categories.

```
[palette]
12 = #505050
[category]
floor   = 12
passage = 13
```

- Palette entries are `#RRGGBB` (quantised to 5 bits) or `r,g,b`
  (each 0-31)
- Text categories (msg/status/list/prompt) may only use palette 0-3; log (the pane log), pane_label (right pane item names), pane_value (the values), pane_sep (the separator lines) and pane_warn (the HP (at or below a quarter) / hunger warning, in the pane, normal and wide status alike) may use palette 0-15
- Missing or invalid entries fall back to the built-in defaults

## Renamed monsters

Nine AD&D-derived monster names were renamed (initial letters kept):

| Letter | Original | New name |
|---|---|---|
| E | floating eye | evil eye |
| F | violet fungi | flytrap |
| I | invisible stalker | incorpreaper |
| M | mimic | mockling |
| P | purple worm | primewyrm |
| Q | quasit | quillimp |
| R | rust monster | rust-beetle |
| U | umber hulk | ur-vile |
| X | xorn | xenophage |

## Known limitations

- Input polls the key matrix, so short taps during processing and
  fast pasting can be dropped (no typeahead)

## Building

Requires the elf2x68k cross toolchain (verified with m68k-xelf-gcc
13.5.0): https://github.com/yunkya2/elf2x68k/

```
cd src
make TOOLCHAIN=/path/to/elf2x68k/m68k-xelf/bin
```

Plain `make` works if `m68k-xelf-gcc` is on PATH. Python 3 is needed
at link time (elf2x68k.py). The resulting `ROGUE52.X` is MD5-identical
to the bundled `ROGUE52.X`.

## Lineage and licence

- Original: Rogue 5.2 (Michael Toy / Ken Arnold / Glenn Wichman,
  Berkeley)
- This port is based on the RogueForge reconstruction, which compiles
  with a modified 4.1BSD toolchain to a byte-exact copy of the 4.1BSD
  binary from the CSRG Archive CD-ROM (identifier names, comments,
  and whitespace were inferred from other Rogue sources)
- See [LICENSE](LICENSE) (BSD 3-clause). The porting work is
  distributed under the same terms
- See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for third-party
  components. No ROM, Human68k, or font data is bundled

