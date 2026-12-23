# Rogue 5.2 for X68000 - Manual

Japanese manual: [MANUAL.md](MANUAL.md)

Rogue 5.2 is the version of Rogue written by Michael Toy, Ken Arnold, and Glenn Wichman at Berkeley around 1982 (the 4.1BSD version). This is a port of that game to the X68000, running as a Human68k `.X` executable. The dungeon, the items, the monsters, and the rules are those of the original; what this port adds is a colour display, an optional wide mode, redefinable messages and colours, persistent options and rankings, and a few keyboard conveniences described below. Nine monster names that came from AD&D have been changed (see "Monsters"); their abilities are unchanged.

## The goal

You are an adventurer entering the Dungeons of Doom. Deep below lies the **Amulet of Yendor**; your task is to find it and bring it back to the surface.

- Each level of the dungeon is generated at random. Go down the staircase (`%`) to descend. The amulet is placed on level 26 and on every level below that, one per level, for as long as you do not already carry it.
- Once you hold the amulet you may climb stairs upward (`<`). Climbing from level 1 takes you out of the dungeon and wins the game.
- If your hit points reach zero you die, and the game is over. Saving is only a way to stop and resume later; there is no going back after death (see "Saving and restoring").
- At startup you are asked `Your name: `, or `Your name (rogue): ` with your stored name shown in parentheses. Press RETURN to accept the name shown; type a name to use a different one. A name you type is remembered as the `name` option, so it is offered again next time, and it is the name carved on the tombstone and entered in the ranking. If no name is stored and you press RETURN without typing, you play under the message definition's default name ("rogue" in English), but that name is not stored and you are asked again next time. Erasing `name` completely on the options screen and pressing RETURN unsets it and removes its line from `ROGUE52.OPT`. If a saved game is restored, you are not asked for a name: the name recorded in the save is used (a game started under the definition's default name records "unset", so it resumes under the default name of the definition in force at restore time; see "Saving and restoring"). Full-width (Shift_JIS) characters and halfwidth kana can be typed in name entry, call naming, and string options, via a FEP, full-width input mode, or kana mode; BS, DEL, and cursor movement work one full-width character at a time.

You start with 12 hit points (12/12), strength 16, and experience level 1. Your pack holds a +1/+1 mace already in hand (item letter `a`), a +1/+0 short bow (`b`), 25 to 39 arrows (`c`), ring mail of armour class 6 already worn (`d`), and one ration of food (`e`).

## Starting the game

Put `ROGUE52.X` and the definition files (`MESG_E.TXT`, `MESG_J.TXT`, `COLOR.TXT`, and `ROGUE52.OPT`) in one directory and run `ROGUE52.X`. A 10 MHz machine with 1 MB of memory is assumed. The game also runs without the definition files, using built-in defaults (English messages and the default colours). To play in Japanese, set the `mesg` option to `MESG_J.TXT` on the options screen (`o`), or add a `mesg = MESG_J.TXT` line to `ROGUE52.OPT`.

- If a saved game exists, you are first asked `Restore your last game? ` (see "Saving and restoring"). Declining leads on to the name prompt.
- After you enter your name, `Hello <name>, welcome to the dungeon of doom...` is shown while the first level is generated; a similar message appears while later levels are generated. Keys pressed during generation are not accepted.
- When a game ends - by death, victory, or quitting - the ranking is shown. There, SPACE starts a new game and ESC exits the program back to Human68k.
- Giving a number as a command-line argument fixes the random seed for the first game. A fixed-seed game is not entered in the ranking.

### Command-line options

Every option can also be given on the command line: `ROGUE52 [options] [seed]`. Option names are the same keys as in `ROGUE52.OPT` (case-insensitive).

```
ROGUE52 --name=alice --wide --mesg=MESG_J.TXT
ROGUE52 terse=on askme=off fruit=apple
ROGUE52 --no-wide 12345
ROGUE52 --score --wide
```

- Boolean options (`terse`, `slime`, `jump`, `step`, `askme`, `passgo`, `mono`, `wide`, `pane`, `panebg`) can be given bare (`--wide` means on, `--no-wide` means off) or with a value (`wide=true`; values are `true`/`false`, `yes`/`no`, `on`/`off`, `t`/`f`, `1`/`0`).
- String options (`name`, `fruit`, `file`, `mesg`, `color`) take the `name=alice` form. An empty value (`--name=`) unsets the option for this run, restoring the default name or file name.
- Leading `--` or `-` is optional. If an option is given more than once, the last one wins.
- **Command-line options override `ROGUE52.OPT` but are not written back to it**; they apply to this run only. Changing such an option on the options screen saves the change to the OPT file as usual.
- Giving `wide` or `slime` starts the game in that mode with no restart question. A restored save still resumes in the mode recorded in the save; the command-line mode applies from the next new game.
- A bare number is a fixed seed (unscored). `-h` / `--help` prints usage and exits. An invalid argument (unknown option, bad value) prints an error and exits.
- `--score` (also `-s` / `--ranking`) shows the ranking board only, without starting a game; press SPACE to exit. The division shown follows the `wide` / `slime` settings in force (the options file combined with command-line options): if wide is on in the options file, plain `--score` shows the wide board, and `--score --no-wide --no-slime` shows the normal one. `mesg` / `color` / `mono` also affect the display. Combining it with a fixed seed is an error. A division with no score file shows the heading only.

## The screen

The normal screen is 80x24 characters; wide mode (see "Options") is 96x31, with a 4x4 grid of rooms instead of 3x3 and correspondingly more monsters, items, and traps. In both modes the top line is the message line, the dungeon occupies the middle, and the bottom line is the status line. With the `pane` option, a non-wide game also uses a 96x31 screen: the dungeon stays 3x3 in the left 80 columns, status (one item per row) and the equipment (weapon, armour and both rings, without pack letters) are fixed, with only "?:help" on the bottom row, and the empty right-pane area lists the candidate objects (short form, with pack letter and count) while an item-choice command (quaff, read, throw, zap, wield, ...) is prompting in the right 16 columns, there is no message line at the top -- the map starts at the top of the screen, a 7-line message log sits at the bottom left (the latest message is at the bottom of the log from the start and does not move on the next keypress), and the bottom line below the log is for prompts only (direction, item choice, --More--) (ROLL UP/DOWN pages through past messages, and there is no --More-- wait while messages fit in the log). Pane is display only -- no ranking division is added -- and is ignored in wide mode. The display is in colour; the `mono` option switches to monochrome with reverse video and bold only, ignoring the colour definitions.

### Map symbols

| Symbol | Meaning |
|---|---|
| `@` | You |
| `A`-`Z` | A monster (the letter says which kind; see the monster table) |
| `.` | Room floor |
| `-` / `\|` | Room wall |
| `#` | Passage |
| `+` | Door |
| `%` | Staircase |
| `^` | A trap you have found |
| `*` | A pile of gold |
| `:` | Food |
| `,` | The Amulet of Yendor |
| `?` | Scroll |
| `!` | Potion |
| `/` | Wand or staff |
| `)` | Weapon |
| `]` | Armour |
| `=` | Ring |

- While you stand in a lit room, the whole room is visible. In a dark room, and in passages, you see only your immediate surroundings. Terrain you have seen stays drawn for the rest of the level, but when you leave a room its floor is no longer shown (walls, doors, and objects remain).
- Monsters and items are drawn only while they are within sight, with exceptions noted under the individual monsters and effects.
- The `/` command explains any symbol: press `/`, then the character you want identified.

### The status line

Example: `Level: 1  Gold: 0  Hp: 12(12)  Str: 16(16)  Ac: 6  Exp: 1/0`

| Field | Meaning |
|---|---|
| `Level:` | The dungeon level you are on (your depth), not your experience level |
| `Gold:` | Gold carried; the basis of your final score |
| `Hp:` | Current hit points, with the maximum in parentheses |
| `Str:` | Strength, with its maximum in parentheses. The current value includes ring bonuses |
| `Ac:` | Armour class of the armour you wear. **Lower is tougher**; with no armour it is 10 |
| `Exp:` | Experience level / experience points |
| Trailing word | Your hunger state: `Hungry`, then `Weak`, then `Faint` (see "Hunger and food") |

### Messages and --More--

- Events are reported in words on the top line. The language follows the message definition file selected by the `mesg` option: `MESG_E.TXT` for English, `MESG_J.TXT` for Japanese, applied immediately when you leave the options screen (see "Definition files").
- When a new message arrives before you have had a chance to read the previous one, `--More--` appears and the game waits. For about the first 0.4 seconds only SPACE acknowledges it; after that, any freshly pressed key does. A key already held down does not count - release it and press again - so holding a key or tapping rapidly cannot skip messages unread. A run in progress stops at `--More--`; a count prefix (see below) resumes after the acknowledgement.
- The key that acknowledges `--More--` is consumed there and never leaks into the next prompt.
- Small corrections inside a prompt - for example, typing the letter of an item you do not have - are shown in place without `--More--`, and the prompt stays open for another answer. Answered prompts disappear from the line.
- Ctrl-P redisplays the last message. DEL redraws the whole screen.

### Reading the inventory

- `i` lists your pack. Each line is a lowercase letter, `)`, and a description; the letter is that item's identifying letter, typed to select it in commands.
- The list is grouped by kind of object, and within a kind by type (weapons, for instance, run mace, long sword, bow, arrow, dagger, and so on). New kinds are appended at the end.
- **Item letters are fixed.** When you pick something up it takes the first free letter, and it keeps that letter while you carry it; picking up or dropping other items never shifts the letters of the rest. Letters are also preserved across saving and restoring.
- How descriptions are written:
  - Weapons, once identified, show both bonuses first: `+1, +1 mace` is +1 to hit and +1 damage. Unidentified weapons hide the numbers.
  - Armour, once identified, shows its bonus relative to the plain type and its armour class: `+1 ring mail [armor class 6]`.
  - Wands and staves, once identified, show their remaining charges: `[4 charges]`.
  - Things in use are marked `(being wielded)`, `(being worn)`, `(on left hand)`, or `(on right hand)`.
- `I` shows a single item of your choice. `D` lists everything you have identified or named so far - potions, scrolls, rings, and sticks - kind by kind.
- You can carry at most 22 items (see "Pack limit"). Trying to pick up more gives `you can't carry anything else` and leaves the object on the floor.

## Controls

Press `?` in the game for help. You are asked `character you want help for (* for all): `; `*` shows the full command list in two columns (press SPACE at `--Press space to continue--` to return), and any other key shows just that command's explanation.

### Moving and fighting

- Move in eight directions with the vi keys `h` (left), `j` (down), `k` (up), `l` (right), and the diagonals `y u b n`. The tenkey (1-9) also moves, with tenkey `5` resting and tenkey `0` treated as a digit, since it has no direction. The cursor keys move orthogonally.
- Moving into a monster attacks it with the weapon in your hand.
- Diagonal movement is restricted: both of the orthogonally adjacent squares beside the diagonal must be passable. You cannot cut the corner of a wall diagonally.
- Stepping onto an object picks it up automatically.
- On a staircase, `>` goes down and `<` goes up. Without the amulet, magic prevents you from climbing up. Pressing either key away from a staircase does nothing.

### Running

Holding a modifier with a direction makes you keep moving that way until something stops you. In every kind of run, pressing any key other than the running direction stops the run, and that key is consumed - it is not then treated as a command; the next key is read normally. Pressing the running direction again does not stop you.

- **Shift + direction (or the capital letter) = plain run**: you run until you hit a wall, attack a monster, or are attacked. With the `passgo` option on, a plain run also follows turnings in passageways automatically.
- **Ctrl + direction = careful run**: in addition to the plain-run stopping conditions, you stop when a monster, item, staircase, or found trap comes near, when a door is orthogonally adjacent, and at passage junctions. These extra stops do not work while you are blind.
- **`f` + direction = run until something is found**: the original game's form, stopping under much the same conditions as a careful run.
- Holding a movement or rest key (or the cursor keys, BS, or DEL while editing text) repeats it. The repeat delay and interval follow the OS (SWITCH.X) key-repeat settings.
- Shift and Ctrl also work with the cursor keys and the tenkey, giving plain and careful runs respectively, and direction keys of every kind are accepted wherever the game asks for a direction.

### Count prefixes

Typing a number on the main keyboard (not the tenkey) before a command repeats that command that many times - most usefully searching (`10s` searches ten times) and resting (`.`). ESC cancels a count before the command. During the repetition, pressing any key other than the repeated command stops it at once; as with running, that key is consumed and does not become a command.

### Command list

| Key | Action |
|---|---|
| `h j k l` / `y u b n` | Move (tenkey 1-9 and cursor keys also work; moving into a monster attacks) |
| Shift / capital + direction | Plain run (Shift+cursor and Shift+tenkey also work) |
| Ctrl + direction | Careful run (Ctrl+cursor and Ctrl+tenkey also work) |
| `f` + direction | Run until something is found |
| `.` / tenkey `5` | Rest for one turn |
| `0-9` + command | Count prefix (repeat the command) |
| `>` / `<` | Go down / up a staircase (up requires the amulet) |
| `i` / `I` | Inventory / inventory a single item |
| `D` | List what has been discovered |
| `d` | Drop an object |
| `t` + direction | Throw (direction first, then the item) |
| `z` + direction | Zap a wand or staff (direction first, then the stick) |
| `q` | Quaff a potion |
| `r` | Read a scroll |
| `e` | Eat food |
| `w` / `W` / `T` | Wield a weapon / wear armour / take armour off |
| `P` / `R` | Put on / remove a ring (you are asked which hand) |
| `c` | Call (name) an object |
| `s` | Search for hidden doors, passages, and traps |
| `^` + direction | Identify the found trap in that direction |
| `/` | Identify a character on the screen |
| `o` | Options screen |
| Ctrl-P | Repeat the last message |
| DEL | Redraw the screen |
| `?` | Help (command list) |
| `S` | Save the game and exit |
| `Q` | Quit (asks `really quit?`; answer `y`) |
| F10 | Toggle wizard mode (no password; disables scoring) |
| ESC | Cancel the current command |

An unrecognised key gives `Illegal command`.

### Answering prompts

- Item commands ask, for example, `which object do you want to quaff? (* for list): `. Type the item's letter to choose it directly, or press `*` to open a list of the relevant items and select from the list by letter - the selection takes effect immediately, without returning to the prompt. The foot of the list shows `-- letter: use it, ESC: cancel --`. Only items of the relevant kind are listed (drop and identify list everything). If the list runs over one screen, SPACE or another non-letter key moves to the next page; on the last page a non-letter key returns to the prompt, and `*` goes back to the first page. ESC cancels. Prompts do not filter by what you actually carry. If you press `q` with no potion in your pack, the prompt still appears, and choosing the wrong kind of object is refused in words: `Yuk! Why would you want to drink that?` for drinking, `There is nothing on it to read` for reading, `It would be difficult to wrap that around a finger` for rings.
- Typing a letter you do not carry gives `'x' is not a valid item` and asks again. Where a direction is asked for, any movement key, tenkey key, or cursor key answers; `.` (or tenkey `5`) means "on the spot".
- In name entry and similar text input, a vertical caret bar between characters marks the insertion point and the left/right cursor keys move it for mid-line insertion; BS deletes left of the cursor and DEL deletes at the cursor. HOME/Ctrl-A and Ctrl-E go to the start/end of the line, and Ctrl-U clears it.

## Items

Stepping onto an item picks it up. Identical scrolls, potions, food, and ammunition stack into a single pack entry. Objects found on the floor are potions 27% of the time, scrolls 30%, food 17%, weapons 8%, armour 8%, rings 5%, and sticks 5%.

The "Message on use" columns below quote the default message definitions. `%s` and `%c` are replaced by an item or monster name, the fruit name, or a pack letter. Where the wording depends on the `terse` option, on whether a target is present, or on success or failure, the condition is noted.

### Identification and naming

- Potions, scrolls, sticks, and rings start unidentified. A potion is shown by its colour (`a blue potion`), a scroll by its title (`a scroll titled 'foo barf rech'`, a string of invented syllables), a stick by its material and kind (`a steel wand`; metal sticks are wands, wooden ones staves), and a ring by its stone (`a diamond ring`). **The pairing of appearance to true nature is randomised every game.** Using a potion or scroll identifies that appearance for the rest of the game. Sticks and rings are not identified by use; a scroll of identify identifies them.
- With `c` (call) you can attach your own guess-name to an unidentified item, shown as `a potion called xxx` and listed by `D`. With the `askme` option on (the default), you are automatically asked for a name after using an unidentified item. Weapons and armour reveal their bonuses as soon as you wield or wear them.
- A cursed item, once equipped, cannot be taken off (`you can't.  It appears to be cursed`), nor can a cursed equipped item be thrown. A scroll of remove curse lifts curses.

### Weapons (10 kinds)

Damage is given as "wielded / thrown". An identified weapon's two numbers, as in `+1, +1 mace`, are its to-hit bonus and its damage bonus.

Wielding any weapon shows `you are now wielding %s (%c)` (`wielding %s (%c)` when terse). Choosing armour instead gives `you can't wield armor`.

| Weapon | Damage (wielded / thrown) | Notes | Message on use |
| --- | --- | --- | --- |
| mace | 2d4 / 1d3 | Your starting weapon is +1, +1 | As above |
| long sword | 3d4 / 1d2 |  | As above |
| short bow | 1d1 / 1d1 | For shooting arrows; your starting bow is +1, +0 | As above |
| arrow | 1d1 / 2d3 | Shot from a matching bow; found in bundles of 8-15 | As above |
| dagger | 1d6 / 1d4 | A throwing weapon | As above |
| two handed sword | 4d4 / 1d2 |  | As above |
| dart | 1d1 / 1d3 | A throwing weapon; bundles of 8-15 | As above |
| crossbow | 1d1 / 1d1 | For shooting bolts | As above |
| crossbow bolt | 1d2 / 2d5 | Shot from a matching crossbow; bundles of 8-15 | As above |
| spear | 2d3 / 1d6 | A throwing weapon | As above |

- A weapon found on the floor has a 10% chance of being cursed (to-hit -1 to -3) and a 5% chance of being blessed (to-hit +1 to +3); otherwise its to-hit bonus is +0. The damage bonus is always 0 when a weapon is generated; reading a scroll of enchant weapon raises either the to-hit or the damage bonus of the weapon you are wielding by 1.
- When you shoot an arrow, the to-hit and damage bonuses of the short bow you are wielding are added to the arrow's own bonuses. Bolts and crossbows work the same way. A bow's bonuses are fixed for that individual bow and, once identified, show in your pack list, as in `+1, +0 short bow` (your starting bow is +1, +0 and already identified). A +0, +0 bow, on the other hand, adds nothing: shooting with it is no better in to-hit or damage than throwing the arrow by hand, and throwing an arrow without wielding a bow gets no bow bonus either.

### Armour (8 kinds)

Armour class - the `Ac` on the status line - is **lower when tougher**. Wearing armour identifies it.

Wearing any armour shows `you are now wearing %s` (`wearing %s` when terse). Taking it off shows `you used to be  wearing %c) %s` (`was wearing %c) %s` when terse). If you are already wearing armour, `you are already wearing some.  You'll have to take it off first`; choosing a non-armour item gives `you can't wear that`; trying to take off armour when wearing none gives `not wearing armor` when terse, otherwise `you aren't wearing any armor`.

| Armour | Armour class | Frequency | Message on use |
| --- | --- | --- | --- |
| leather armor | 8 | 20% | As above |
| ring mail | 7 | 15% | As above |
| studded leather armor | 7 | 15% | As above |
| scale mail | 6 | 13% | As above |
| chain mail | 5 | 12% | As above |
| splint mail | 4 | 10% | As above |
| banded mail | 4 | 10% | As above |
| plate mail | 3 | 5% | As above |

- Armour found on the floor has roughly a 20% chance of being cursed (armour class worsened by 1-3) and about 8% of being blessed (improved by 1-3). Your starting ring mail is one point better than plain, at class 6.
- **Leather armor never rusts, but studded leather armor does.** Every other kind is degraded by a rust-beetle's touch and other rusting effects (see "Monsters"). There is no scroll of protect armour in this version, but a ring of maintain armor prevents rust.

### Potions (14 kinds)

Quaff with `q`. Drinking identifies that kind. Choosing a non-potion gives `that's undrinkable` when terse, otherwise `yuk! Why would you want to drink that?`.

| Potion | Frequency | Effect | Message on use |
| --- | --- | --- | --- |
| of confusion | 8% | Confused for about 20-40 turns | `wait, what's going on here. Huh? What? Who?` (no new message if already confused) |
| of paralysis | 10% | Unable to move for a few turns | `you can't move` |
| of poison | 8% | Strength falls by 1-3 (a ring of sustain strength prevents this) | `you feel very sick now`; with a ring of sustain strength, `you feel momentarily sick` |
| of gain strength | 15% | Strength rises by 1, and so does its maximum | `you feel stronger, now.  What bulging muscles!` |
| of see invisible | 2% | Invisible monsters become visible for about 850 turns | `this potion tastes like %s juice` (`%s` is the fruit name, taken from the message definition by default (`slime-mold` in the English definition); shown even if you can already see invisible) |
| of healing | 15% | Restores experience level x d4 hit points; any excess raises maximum hit points by 1 | `you begin to feel better` |
| of monster detection | 6% | For about 20 turns every monster on the level shows in reverse video | No dedicated message if monsters are present (they are shown in reverse video); if none, `you have a strange feeling for a moment` |
| of magic detection | 6% | Shows where the magic items on this level are | If magic items are present, the display is headed `You sense the presence of magic on this level.--More--`; otherwise `you have a strange feeling for a moment, then it passes` |
| of raise level | 2% | Experience level rises by 1 | `you suddenly feel much more skillful`, followed by `welcome to level %d` |
| of extra healing | 5% | Restores experience level x d8 hit points; a large excess raises the maximum by 1-2 | `you begin to feel much better` |
| of haste self | 4% | For 4-7 turns monsters move only every other turn (drinking another while hasted makes you faint) | `you feel yourself moving much faster`; drinking another while hasted gives `you faint from exhaustion` |
| of restore strength | 14% | Strength returns to its maximum | `hey, this tastes great.  It make you feel warm all over` |
| of blindness | 4% | Blind for a long time (about 850 turns) | `a cloak of darkness falls around you` (shown even if already blind) |
| of thirst quenching | 1% | No effect | `this potion tastes extremely dull` |

- After monster detection wears off, a sleeping monster's reversed glyph can linger on screen until it moves, you enter its room, or you change level. That is the original game's behaviour.

### Scrolls (15 kinds)

Read with `r`. Reading identifies that kind.

Choosing a non-scroll gives `nothing to read` when terse, otherwise `there is nothing on it to read`. Every scroll first shows `as you read the scroll, it vanishes`, followed by the message for its kind in the table below.

| Scroll | Frequency | Effect | Message on use |
| --- | --- | --- | --- |
| of monster confusion | 8% | Your hands glow; the next monster you hit is confused | `your hands begin to glow red` |
| of magic mapping | 5% | The whole level's walls, passages, doors, staircase, and traps are revealed, including secret doors and passages | `oh, now this scroll has a map on it` |
| of hold monster | 3% | Monsters within two squares cannot move | No dedicated message (nearby monsters stop) |
| of sleep | 5% | You fall asleep for a few turns while monsters keep moving | `you fall asleep` |
| of enchant armor | 8% | Worn armour improves by one class and its curse is lifted | If wearing armour, `your armor glows faintly for a moment`; otherwise no dedicated message |
| of identify | 27% | Identifies one pack item you then choose, of any kind | `this scroll is an identify scroll`; the chosen item is then shown by its identified name. With an empty pack, `You don't have anything in your pack to identify`; cancelling the choice gives `You must identify something` and asks again |
| of scare monster | 4% | Reading it only produces distant laughter. Its real use is to **drop** it: monsters will not step onto the square where it lies. Picking it up again makes it crumble to dust | `you hear maniacal laughter in the distance` |
| of gold detection | 4% | Shows where the piles of gold on this level are | If gold is present, the display is headed `You begin to feel greedy and you sense gold.--More--`; otherwise `you feel a pull downward` |
| of teleportation | 7% | Teleports you to a random place on this level | No dedicated message (the screen changes to the destination) |
| of enchant weapon | 10% | The wielded weapon gains +1 to hit or +1 damage, and its curse is lifted | With a weapon wielded, `your %s glows blue for a moment` (`%s` is the weapon name); with no weapon, or a non-weapon in hand, `you feel a strange sense of loss` |
| of create monster | 5% | A monster appears on an adjacent square | No dedicated message if a monster appears; if there is no room, `you hear a faint cry of anguish in the distance` |
| of remove curse | 8% | Lifts the curse from everything you carry | `you feel as if somebody is watching over you` |
| of aggravate monsters | 4% | Every monster on the level wakes up; a mockling's disguise is also stripped | `you hear a high pitched humming noise` |
| of blank paper | 1% | Nothing is written on it | `this scroll seems to be blank` |
| of genocide | 1% | Name a monster letter; that kind never appears again | `you have been granted the boon of genocide`, then `which monster do you wish to wipe out? ` and, after choosing, `there will be no more %ss` (`%s` is the monster name) |

### Rings (14 kinds)

Put on with `P`, remove with `R`; one per hand, two in all. A numbered ring shows its number once identified, as `[+1]`. Numbered rings are usually +1 or +2, or -1 when cursed. Wearing a ring changes how fast hunger advances, depending on its kind. The "Hunger effect" column below is the extra food consumption per ring, added to the normal rate of 1 per turn. Rings on both hands add together. While you carry the Amulet, the normal consumption of 1 is cancelled out, but the increase or decrease from rings still applies.

Putting on any ring shows `you are now wearing %s (%c)` (just `%s (%c)` when terse); removing one shows `was wearing %s(%c)`. Choosing a non-ring gives `not a ring` when terse, otherwise `it would be difficult to wrap that around a finger`. If both hands are full, `wearing two` when terse, otherwise `you already have a ring on each hand`. Removing when wearing none gives `no rings` when terse, otherwise `you aren't wearing any rings`. A cursed ring that cannot be removed gives `you can't.  It appears to be cursed`.

| Ring | Frequency | Effect | Hunger effect | Message on use |
| --- | --- | --- | --- | --- |
| of protection | 9% | Armour class improves by its number | +1 (twice as fast in all) | As above |
| of add strength | 9% | Strength rises by its number | +1 (twice as fast in all) | As above |
| of sustain strength | 5% | Strength cannot be drained by poison and the like | +1 (twice as fast in all) | As above |
| of searching | 10% | Searches your surroundings automatically every turn | +1 with probability 1/3 (average +1/3) | As above |
| of see invisible | 10% | Invisible monsters are visible | +1 with probability 1/5 (average +1/5) | As above |
| of adornment | 1% | No effect | None | As above |
| of aggravate monster | 10% | Cursed. Monsters are drawn to you | None | As above |
| of dexterity | 8% | To-hit improves by its number | +1 with probability 1/3 (average +1/3) | As above |
| of increase damage | 8% | Damage improves by its number | +1 with probability 1/3 (average +1/3) | As above |
| of regeneration | 4% | Regain 1 hit point every turn | +2 (three times as fast in all) | As above |
| of slow digestion | 9% | Hunger advances more slowly | -1 with probability 1/2 (average -1/2; slower) | As above |
| of teleportation | 5% | Cursed. Teleports you at random from time to time | None | As above |
| of stealth | 7% | Sleeping monsters are less likely to wake | +1 (twice as fast in all) | As above |
| of maintain armor | 5% | Your armour cannot rust | +1 (twice as fast in all) | As above |

You are asked which hand when putting a ring on; if both hands are full, you cannot wear another. A cursed ring cannot be removed.

### Wands and staves (14 kinds)

Zap with `z`, giving a direction first. The effect reaches the first monster in that line. Bolt sticks (lightning, fire, cold) reach up to six squares and bounce off walls - mind the rebound. Charges are limited and shown as `[N charges]` once identified; a stick of light starts with 10-19 charges, the others with 3-7. Zapping an empty stick does nothing. Zapping does not identify the stick: judge by what happens, or use a scroll of identify. A stick can also be wielded as a weapon: a wand does 1d1, a staff 2d3.

Zapping a stick with no charges left shows `nothing happens`, whatever its kind; choosing a non-stick gives `you can't zap with that!`. If a bolt rebounds and hits you, the message is `the %s hits` when terse, otherwise `you are hit by the %s`; if you avoid it, `the %s whizzes by you` (`%s` is bolt, flame, or ice).

| Stick | Frequency | Effect | Message on use |
| --- | --- | --- | --- |
| of light | 12% | Lights the room you are in | In a room, `the room is lit by a shimmering blue light` (`the room is lit` when terse); in a passage, `the corridor glows and then fades` |
| of striking | 9% | Strikes an adjacent monster: almost always hits (+100 to hit) for 1d8+3, rarely 3d8+9 | No dedicated message (ordinary combat messages if a monster is adjacent; nothing if none is) |
| of lightning | 3% | A lightning bolt; 6d6 damage on a hit | No dedicated message on a hit (ordinary combat messages). Bouncing off a wall: `the bolt bounces`. Missing a monster: `bolt misses` when terse, otherwise `the bolt whizzes past the %s` (`%s` is the monster name) |
| of fire | 3% | A fire bolt, 6d6 damage. A dragon reflects it harmlessly | No dedicated message on a hit (ordinary combat messages). Bouncing off a wall: `the flame bounces`. Missing a monster: `flame misses` when terse, otherwise `the flame whizzes past the %s`. Against a dragon: `the flame bounces off the dragon` (terse: `the flame bounces`) |
| of cold | 3% | A cold bolt, 6d6 damage | No dedicated message on a hit (ordinary combat messages). Bouncing off a wall: `the ice bounces`. Missing a monster: `ice misses` when terse, otherwise `the ice whizzes past the %s` (`%s` is the monster name) |
| of polymorph | 15% | The monster hit becomes a different kind, with that kind's hit points | No dedicated message (the monster's letter changes; nothing if there is no target) |
| of magic missile | 10% | An unerring missile for 1d4+1 damage | Ordinary combat messages on a hit; otherwise `missle vanishes` when terse, or `the missle vanishes with a puff of smoke` |
| of haste monster | 9% | The monster hit moves at double speed | No dedicated message (nothing if there is no target) |
| of slow monster | 11% | The monster hit moves at half speed | No dedicated message (nothing if there is no target) |
| of drain life | 9% | You lose half your hit points, and that amount is divided as damage among every monster in the room (or nearby, in a passage) | No dedicated message if monsters are in range (only damage and deaths are shown). With none in range, `you have a tingling feeling`. Below 2 hit points, `you are too weak to use it` and no charge is spent |
| of nothing | 1% | Nothing happens | `what a bizarre schtick!` |
| of teleport away | 5% | The monster hit is sent elsewhere on the level | No dedicated message (nothing if there is no target) |
| of teleport to | 5% | The monster hit is brought next to you | No dedicated message (nothing if there is no target) |
| of cancellation | 5% | The monster hit loses its special abilities: no rusting, stealing, or draining, and invisibility and a mockling's disguise are stripped | No dedicated message (nothing if there is no target) |

### Food, gold, and the amulet

- **Food** comes as a `ration of food` and as fruit (named by the message definition by default, `slime-mold` in English; the `fruit` option renames it, and an explicitly set name survives definition switches; clearing it on the options screen unsets it and removes the `fruit` line from `ROGUE52.OPT`). Eating restores the hunger clock substantially (see "Hunger and food"). Eating fruit shows `my, that was a yummy %s` (`%s` is the fruit name). A ration has about a 30% chance of tasting awful, showing `yuk, this food tastes awful` and worth 1 experience point; otherwise it shows `yum, that tasted good`. Choosing a non-food item gives `that's Inedible!` when terse, otherwise `ugh, you would get ill if you ate that`.
- **Gold** piles (`*`) are picked up by stepping on them. Deeper levels hold larger piles, and gold is the basis of your score.
- **The Amulet of Yendor** (`,`) lies on level 26 and below while you do not carry it. Holding it lets you climb stairs, and climbing out from level 1 wins. While you carry it, the ordinary advance of hunger stops.

### Throwing

`t` asks for a direction, then the item. A thrown object that hits a monster is resolved with its weapon damage; one that misses lands on the floor, and vanishes if there is nowhere for it to land. Equipped items can be thrown and come off automatically, unless cursed. Throwing a potion at a monster has no potion effect (its damage is basically 0, apart from any strength bonus); on a miss it lands unbroken and can be picked up again.

### Pack limit

You can carry at most 22 items; a stack counts as one. Dropping (`d`) fails if something already lies at your feet, and dropping from a stack drops just one.

## Monsters

A monster's letter tells its kind, from `A` giant ant to `Z` zombie, in alphabetical order. Nine kinds carry names changed from the original game, keeping their initial letters: **evil eye** (E), **flytrap** (F), **incorpreaper** (I), **mockling** (M), **primewyrm** (P), **quillimp** (Q), **rust-beetle** (R), **ur-vile** (U), and **xenophage** (X). Only the names, and messages containing them, differ; abilities, depths, and experience values are as in the original.

### How monsters behave

- Which kinds appear depends on depth: deeper levels favour stronger kinds, and below level 26 every kind appears strengthened, with higher level and experience value. Many monsters start asleep. Hostile kinds wake and pursue as you approach; the others do not attack until you attack them or otherwise provoke them.
- An awake monster generally takes the shortest path to you. Bats and incorpreapers wander erratically instead. Combat is reported plainly: `The bat hits.` / `The bat misses.`, `You hit the bat.` / `You miss the bat.`, and `You have defeated the bat.` when you kill one.
- Each kind has a chance of carrying an item, dropped when it dies (the leprechaun is the exception: it takes gold rather than leaving it). As turns pass, wandering monsters may arrive on the level, so lingering in one place is dangerous. Evil eyes, leprechauns, nymphs, incorpreapers, mocklings, and dragons never arrive as wanderers.
- A monster's hit points are its level in d8: roll that many eight-sided dice and add them.

### Monster table

"Armour" is armour class, lower being tougher, on the same scale as your `Ac`. "Depths" is the range of levels where the kind is most likely to appear.

| Letter | Name | Depths | Level | Armour | Damage | Experience | Carries |
|---|---|---|---|---|---|---|---|
| A | giant ant | 3-12 | 2 | 3 | 1d6 | 9 | 0% |
| B | bat | 1-8 | 1 | 3 | 1d2 | 1 | 0% |
| C | centaur | 8-17 | 4 | 4 | 1d6/1d6 | 15 | 15% |
| D | dragon | 22- | 10 | -1 | 1d8/1d8/3d10 | 6800 | 100% |
| E | evil eye | 2-11 | 1 | 9 | none | 5 | 0% |
| F | flytrap | 15-24 | 8 | 3 | accumulating | 80 | 0% |
| G | gnome | 6-15 | 1 | 5 | 1d6 | 7 | 10% |
| H | hobgoblin | 1-10 | 1 | 5 | 1d8 | 3 | 0% |
| I | incorpreaper | 16-25 | 8 | 3 | 4d4 | 120 | 0% |
| J | jackal | 1-7 | 1 | 7 | 1d2 | 2 | 0% |
| K | kobold | 1-6 | 1 | 7 | 1d4 | 1 | 0% |
| L | leprechaun | 7-16 | 3 | 8 | 1d1 | 10 | gold |
| M | mockling | 19- | 7 | 7 | 3d4 | 100 | 30% |
| N | nymph | 11-20 | 3 | 9 | none | 37 | 100% |
| O | orc | 4-13 | 1 | 6 | 1d8 | 5 | 15% |
| P | primewyrm | 21- | 15 | 6 | 2d12/2d4 | 4000 | 70% |
| Q | quillimp | 10-19 | 3 | 2 | 1d2/1d2/1d4 | 32 | 30% |
| R | rust-beetle | 9-18 | 5 | 2 | none | 20 | 0% |
| S | snake | 1-9 | 1 | 5 | 1d3 | 2 | 0% |
| S | slime (with the `slime` option on) | 2-11 | 2 | 8 | 1d3 | 1 | 0% |
| T | troll | 13-22 | 6 | 4 | 1d8/1d8/2d6 | 120 | 50% |
| U | ur-vile | 18- | 8 | 2 | 3d4/3d4/2d5 | 200 | 40% |
| V | vampire | 20- | 8 | 1 | 1d10 | 350 | 20% |
| W | wraith | 14-23 | 5 | 4 | 1d6 | 55 | 0% |
| X | xenophage | 17-26 | 7 | -2 | 1d3/1d3/1d3/4d6 | 190 | 0% |
| Y | yeti | 12-21 | 4 | 6 | 1d6/1d6 | 50 | 30% |
| Z | zombie | 5-14 | 2 | 8 | 1d8 | 6 | 0% |

### Special abilities

- **Giant ant**: its bite may poison you, costing 1 strength (`you feel a sting in your arm and now feel weaker`). A ring of sustain strength prevents the loss. **Bat**: moves in a random direction each turn, so it is hard to pin down.
- **Dragon**: breathes fire. If you stand in a straight line with it - horizontally, vertically, or diagonally - flame may come your way (`The flame hits you.` / `The flame misses you.`). **Evil eye**: does no damage, but a successful gaze transfixes you for 2-3 turns (`you are transfixed by the gaze of the evil eye`) while monsters keep moving.
- **Flytrap**: does not move, but if its attack hits while you stand beside it, you are held fast, and each further hit does more damage than the last. Killing it frees you. It cannot hold you while you levitate. **Incorpreaper**: invisible. A potion or ring of see invisible reveals it. It wanders erratically, like a bat.
- **Leprechaun**: a hit steals some of your gold and it vanishes (`your purse feels lighter`). The amount grows with depth, and bad luck can make it much larger. **Mockling**: disguised as an item, sitting still in the shape of a scroll, ring, or the like. Attacking it reveals it (`wait! That's a mockling!`), and that first blow always misses. A potion of monster detection or a scroll of aggravate monsters also strips the disguise.
- **Nymph**: a hit steals one unequipped magic item and she vanishes (`she stole a scroll of identify!`). **Orc**: if a pile of gold lies in the same room, it goes for the gold before coming for you.
- **Rust-beetle**: its touch does no damage to you, but each hit rusts the armour you wear, worsening its class by 1. Leather armor does not rust, and a ring of maintain armor stops rust entirely (`The rust vanishes instantly`). **Slime** (S, with the `slime` option on): the PC Rogue (Epyx) monster in the snake's place, found on levels 2-11 (most often on levels 6-7, about 19% of monster picks). It acts only every other turn while it is two or more cells away, but attacks every turn once it is next to you. When your attack misses it, in melee or thrown, it divides with 74% probability: a fresh slime with newly rolled hit points (2d8) appears on a free neighbouring cell, the parent keeps its hit points, and the child can divide in turn. It is worth 1 + maximum hit points / 6 (rounded down), 1-3 experience points, with no reduction for dividing. With no free neighbouring cell it cannot divide, so fighting in a corridor keeps division in check; being half-speed, it can also simply be outwalked. The more you miss, the more there are -- hit surely and finish it quickly, or run. **Troll** and **vampire**: regenerate, recovering hit points every turn.
- **Ur-vile**: meeting its gaze as it comes into sight may confuse you for about 20-40 turns (`the ur-vile's gaze has confused you`). **Vampire**: a hit has a 30% chance of draining your life (`you suddenly feel weaker`): maximum hit points fall by 1-5, and current hit points by the same amount.
- **Wraith**: a hit has a 15% chance of draining an experience level, and maximum hit points fall by 1-10 as well. Drained with no experience left, you die.

## Traps

Traps are hidden in the floor and invisible until sprung; stepping on one reveals it, applies its effect, and leaves it shown as `^` thereafter. A found trap can catch you again every time you step on it.

- Deeper levels hold more traps. Searching (`s`) may find hidden traps, doors, and passages around you.
- `^` with a direction names the found trap on that square. Separately from traps, some doors and passage entrances are hidden in walls (secret doors and passages). Search to find them, or reveal them with a scroll of magic mapping.
- While levitating, traps do not affect you.

| Trap | Effect |
|---|---|
| trap door | You fall to the level below. `you fell into a trap!` |
| bear trap | Held in place for about 3 turns. `you are caught in a bear trap` |
| sleeping gas trap | You sleep for a few turns while monsters move. `a strange white mist envelops you and you fall asleep` |
| arrow trap | An arrow flies at you: 1d6 damage on a hit (`oh no! An arrow shot you`); a miss leaves the arrow on the floor (`an arrow shoots past you`) |
| teleport trap | You are sent to a random place on the level, with no message |
| poison dart trap | 1d4 damage on a hit, and strength may fall by 1 (a ring of sustain strength prevents that). `a small dart just hit you in the shoulder`; a miss gives `a small dart whizzes by your ear and vanishes` |

## How the game works

### Combat

- **To hit**: the attacker rolls a twenty-sided die, adds its to-hit bonuses and a strength adjustment, and hits if the total reaches (20 - attacker's level) - defender's armour class. A tougher (lower) armour class is harder to hit, and a higher-level attacker hits more easily. Your to-hit bonus is your weapon's bonus plus any ring of dexterity.
- **Damage**: roll the weapon's dice and add its damage bonus, a strength adjustment, and any ring of increase damage. Higher strength means heavier blows. Monsters with several damage entries, such as `1d8/1d8/2d6`, attack that many times per turn.

### Experience and levels

Killing a monster earns its experience value. At certain totals your level rises (`welcome to level N`) and maximum hit points grow by (levels gained) x d10. The highest level is 20.

| Level | Experience needed | Level | Experience needed |
|---|---|---|---|
| 2 | 10 | 11 | 5,120 |
| 3 | 20 | 12 | 10,240 |
| 4 | 40 | 13 | 20,480 |
| 5 | 80 | 14 | 40,920 |
| 6 | 160 | 15 | 81,920 |
| 7 | 320 | 16 | 163,840 |
| 8 | 640 | 17 | 327,680 |
| 9 | 1,280 | 18 | 655,360 |
| 10 | 2,560 | 19 | 1,310,720 |
| 20 | 2,624,400 | | |

Hit points also return on their own during quiet turns away from combat. The interval depends on experience level: at level 7 or below you regain 1 point every (21 - 2 x level) quiet turns; at level 8 and above, after 3 quiet turns you regain 1 to (level - 7) points every turn. A ring of regeneration adds 1 more every turn regardless.

### Hunger and food

- An internal clock of remaining turns (starting around 1300, capped at 2000) ticks down as you act. Some rings make it run faster; a ring of slow digestion offsets that. Carrying the amulet stops the ordinary ticking, though ring effects still apply.
- At 300 remaining you get `you are starting to get hungry` and `Hungry` on the status line; at 150, `you are starting to feel weak` and `Weak`.
- At zero and below you begin to faint at intervals (`You faint`, losing a few turns while monsters move), and after roughly 850 more turns without food you starve to death.
- Eating food restores the clock by a large amount, up to the 2000 cap.

### Status effects

| State | Effect |
|---|---|
| Blind | You see nothing beyond your own square. A potion of healing cures it |
| Hallucinating | Monsters appear as random letters and items as random symbols. Potions of poison and extra healing cure it |
| Confused | Movement goes in random directions; careful runs still stop under their usual conditions |
| Levitating | You cannot pick things up, traps do not catch you, you cannot go down stairs, and a flytrap cannot hold you |
| Hasted | Monsters move only every other turn |
| Asleep, paralysed, held | Monsters keep moving while you cannot (sleep scrolls and gas, paralysis potions, an evil eye's gaze, bear traps, a flytrap's grip) |

## Options (`o`)

Press `o` for the options screen. Each item is lettered; pressing its letter toggles a yes/no item in place, or opens a text edit for a string item showing its current value, with a vertical caret bar between characters at the insertion point (cursor keys move, typing inserts at the cursor, BS deletes left of the cursor, DEL deletes at the cursor, HOME/Ctrl-A and Ctrl-E go to the start/end, Ctrl-U clears, RETURN confirms, ESC cancels; full-width characters and halfwidth kana can be typed, and editing moves one full-width character at a time). SPACE or ESC leaves the screen. Changes take effect in the current game at once, and all fourteen settings persist in `ROGUE52.OPT`, so they are in force again at the next startup. An existing `ROGUE52.OPT` takes precedence over the defaults below.

| Option | Meaning | Default |
|---|---|---|
| terse | Shorten messages | off |
| jump | Show position only at the end of a run, skipping intermediate display | off |
| step | Show inventories one line at a time | off |
| askme | Ask for a name after using an unidentified item | on |
| passgo | Follow turnings in passageways while running | on |
| mono | Monochrome display, ignoring colour definitions | off |
| name | Your name, offered at the startup prompt and used in the ranking and on the tombstone; the current value is shown for editing; erasing it all and pressing RETURN unsets it and removes its line from `ROGUE52.OPT` | (unset; pressing RETURN at the prompt then uses the definition's default name without storing it) |
| fruit | Name of your favourite fruit; the current value is shown for editing; erasing it all and pressing RETURN unsets it and removes its line from `ROGUE52.OPT` | from the message definition (`slime-mold` in English) |
| file | Save file name; the current value is shown for editing; erasing it all and pressing RETURN unsets it, removes its line from `ROGUE52.OPT`, and restores the default | rogue.sav |
| mesg | Message definition file name; the current value is shown for editing; erasing it all and pressing RETURN unsets it, removes its line from `ROGUE52.OPT`, and restores the default | MESG_E.TXT |
| color | Colour definition file name; the current value is shown for editing; erasing it all and pressing RETURN unsets it, removes its line from `ROGUE52.OPT`, and restores the default | COLOR.TXT |
| wide | Wide mode: 96x31 display with a 4x4 room grid, and its own ranking | off |
| pane | Pane display: even in non-wide games the screen is 96x31, with status (one item per row), the equipment (weapon, armour, both rings) fixed, "?:help" on the bottom row, candidate objects listed in short form while choosing an item, in the right 16 columns a 7-line message log at the bottom left (latest message at its bottom from the start) and a prompt-only bottom line (no message line at the top; ROLL UP/DOWN pages through past messages). The dungeon stays 3x3 and no ranking division is added; ignored in wide mode. Toggling applies at once | off |
| panebg | Automatically load and show the background image (MAG or Pi format). While enabled it is shown in normal, wide and pane display and on the full-screen text alike (the bundled image is drawn for the pane areas (dark earth and rock for the map window, a slate tablet for the status, leather for the equipment, cloth for the item list area, wooden planks for the log), so those boundaries do not line up elsewhere); not shown in monochrome display. A missing or unreadable file means no background and a normal start, reported when leaving the options screen. Off by default, as it is an extra; enable it on the options screen or with `--panebg` | off |
| bgfile | Background image file name; the format is judged by the contents, not the name. 16-colour MAG and Pi images are accepted, including ones made for other machines. A MAG image is drawn at the position given in its header and a Pi image at the top-left, within 1024x1024; the top-left 768x512 shows, and any part the image does not cover takes its palette colour 0. The top 5 bits of each palette component are used, and the aspect ratio of 200-line images is not corrected. A 256-colour image, a Pi image that is not 4 planes, or an image reaching beyond 1024x1024 simply means no background. The PIC format is not supported. The file is looked up in the current directory. Replacing the file under the same name takes effect on the next start (or after toggling the option); after a failed load, placing the file and re-entering the options screen retries it. Erasing it all and pressing RETURN unsets it, removes its line from `ROGUE52.OPT`, and restores the default | PANEBG.MAG |
| slime | Replace the S-slot snake with the PC Rogue (Epyx) slime. Changing it asks whether to restart at once; answering No applies it from the next game (the current game keeps its monsters). Rankings are kept separately for normal / wide / slime / wide+slime, judged by the mode at the start of the game (the mode is recorded in the save, so a restored game returns to its saved division) | off |

Leaving the options screen reloads the message and colour definitions every time, whether or not the file names changed, so you can edit a definition file in place, step into the options screen and back out, and see the result immediately. If a definition file cannot be opened, the definitions currently in force are kept and an error is shown on the options screen. Changing `wide` or `slime` asks whether to restart at once in the new mode; answering No keeps the current game in its old mode and applies the change from the next game instead. Mono applies the moment it is toggled.

## Definition files

### Message definitions (MESG_E.TXT / MESG_J.TXT)

911 messages are defined outside the program, numbered up to 994 with unused numbers left as gaps. The format is a section heading followed by numbered definitions:

```
[section]
123 = "string with %s"
```

- Numbers are stable and shared between the English and Japanese files, so the same number means the same message in either language.
- Format specifiers are `%s`, `%d`, `%c`, `%ld`, and `%%`, with width allowed. Positional forms - `%1$s`, `%2$d`, even `%2$*1$d` with a positional width - let a translation reorder the arguments. The same argument cannot be reused positionally, and positions go up to 16.
- The ranking sentences (917-922) and the item-name templates (923-951) use named placeholders such as `%{name}s`, `%{count}d`, and `%{cause}s`, so it is clear what each value means. The names available for each entry are listed in the comments in the definition files, and the same name may be used more than once in one entry. An unknown name, or mixing named placeholders with positional or sequential forms in one entry, makes that entry fall back to the built-in default.
- An entry whose argument types or count disagree with the built-in default, or whose text exceeds its fixed slot capacity, likewise falls back to the built-in default for that entry only; the rest of the file still applies. A file that cannot be opened at all leaves the built-in English messages in force.
- The scroll-title syllable table, potion colours, ring stones, stick materials, and monster names are part of the definitions. Switching language mid-game translates new messages at once, but scroll titles already generated keep the old language until the next new game; the syllable table itself is updated immediately.
- The Japanese file is Shift_JIS. The parser is not Shift_JIS aware, so a definition containing a character whose second byte is 0x5C (such as 表) is rejected and falls back for that entry; reword to avoid such characters.

### Colour definitions (COLOR.TXT)

A 16-colour palette and 28 categories (wall, floor, passage, door, monster, each item kind, message and status text, and so on) can be redefined. Room floor (`floor`) and passage (`passage`) are separate categories and can be given different colours.

```
[palette]
12 = #505050
[category]
floor   = 12
passage = 13
```

- Palette entries are `#RRGGBB` (quantised to 5 bits per component) or `r,g,b` with each component 0-31 for an exact value.
- Text categories (`msg`, `status`, `list`, `prompt`) may only use palette entries 0-3; `log` (the pane message log), `pane_label` (the right pane status item names), `pane_value` (their values), `pane_sep` (the pane separator lines) and `pane_warn` (the warning colour) may use palette entries 0-15; HP at or below a quarter of maximum, and any hunger state (hungry / weak / faint), show their value in the `pane_warn` warning colour, in the right pane and on the normal / wide status line alike; map categories may use all sixteen, with reverse video available.
- Missing or invalid entries fall back to the built-in defaults, entry by entry. The `mono` option overrides the whole file.

## Saving and restoring

- `S` asks `save game? `; answer `y` to save. The game is written to the file named by the `file` option (`rogue.sav` by default) and the program exits. Cancelling with `n` or ESC, or a failed save, returns you to the game. At the next startup, if a save file exists, you are asked `Restore your last game? `. Answering `y` resumes where you left off, item letters and all. A restored save is deleted: **saves are single-use**, so dying after a restore cannot return you to the save. Declining the offer keeps the save file, and you will be asked again next time.
- If the save file is damaged, `Sorry, the saved game is damaged.` is shown and a new game starts; the damaged file is kept. A game restores in the mode it was saved in (normal / wide / slime / wide+slime), whatever the `wide` and `slime` options currently say, and its score goes to that mode's ranking.
- **The player name is recorded in the save.** An explicitly chosen name is stored as-is and resumes regardless of the `name` option in `ROGUE52.OPT`; the tombstone and ranking use it too. A game started under the definition's default name records "unset" instead, so it resumes under the default name of the definition in force at restore time (switching language before restoring gives that language's default name). Restoring does not rewrite `ROGUE52.OPT`, but saving options afterwards writes the current game's name (or no `name` line, if unset) to it. Saves from older versions, which record no name, still load and resume under the OPT `name` (or the definition default) as before.

## Death, victory, quitting, and the ranking

- However a game ends, the result is entered in the ranking, which persists in a separate file per mode combination (`ROGUE52.SCR` normal, `ROGUE52W.SCR` wide, `ROGUE52S.SCR` slime, `ROGUE5WS.SCR` wide+slime; judged by the mode at the start of the game; the mode is recorded in the save, so restoring after changing the options still records into the saved division). Multiple entries under the same name are allowed, and your new entry is marked with `>` at the head of its line.
- An entry reads like `1  630  rogue: killed on level 1 by a hobgoblin.` - rank, score, name, outcome, and the level reached. The cause of death is phrased by kind: the monster that killed you, the projectile that struck you, starvation, or other causes.
- `Q` asks `really quit?`; answering `y` ends the game with your gold as the score, recorded as having quit.
- On death, a tombstone is shown - `REST IN PEACE`, your name, your gold (as in `630 Au`), and what killed you - and the score is your gold minus ten percent.
- Reaching the surface with the amulet wins. The score is your gold plus the value of everything in your pack, converted item by item, and the ranking records "A total winner".
- Wizard use (F10) and a fixed seed given as an argument both disable scoring: the game plays out normally but nothing is entered in the ranking.
- On the ranking screen, SPACE starts a new game and ESC exits the program.

## Wizard mode

F10 toggles wizard mode; there is no password. Entering it announces itself and disables scoring for that game, even if you toggle it off again. Wizard commands include creating objects (`C`), identifying anything (Ctrl-W), moving between levels (Ctrl-D down, Ctrl-U up), revealing the map (Ctrl-F), teleporting (Ctrl-T), and inspecting state such as the food clock (Ctrl-E). A saved wizard game restores as a wizard game and stays unscored. Wizard mode is a debugging aid; ordinary play needs none of it.

## Strategy

### Identification

- Identify by experiment in a safe place: a cleared room, near the staircase, at full health, with no monster in sight. A potion of paralysis or a scroll of sleep drunk beside a troll is a death sentence; the same experiment alone on a finished level costs only turns. Scrolls of identify are the commonest scroll of all (27%), so spend them on rings and sticks, which never identify themselves, and on weapons and armour you are unsure about before equipping them - a cursed weapon in hand at the wrong moment is worse than a wasted scroll.
- Use `c` and `askme` religiously. Name every appearance by its observed effect ("heals?", "makes sleepy") the moment you learn something, and check `D` before experimenting with a duplicate. An unidentified stick zapped at a wall or down an empty passage tells you little; zapped at a weak monster it may reveal itself - but a stick of haste monster or teleport to reveals itself on you. Test sticks on something you can afford to make faster or bring closer.

### Food management

- You start with one ration and the clock runs for roughly 1300 turns. Food appears on about 17% of object drops; if you explore thoroughly you will usually stay ahead, but deep, fast descents outrun the food supply. Do not eat at the first `Hungry` warning if you expect to find food soon; eating early wastes the part of the ration that overflows the 2000 cap. Eating at `Weak` is safe; eating while fainting risks losing turns to faints in bad company.
- Rings cost food. Wear a ring only while its effect matters, and treasure a ring of slow digestion: it roughly cancels the hunger cost of another ring. Carrying the amulet stops the hunger clock, so the return trip is not a race against starvation - but ring hunger still applies.

### The scroll of scare monster

- Never read it; drop it. Monsters will not step onto its square, so a dropped scare scroll in a doorway or a one-square passage is a wall nothing can cross. Stand on it yourself to rest safely, heal, and shoot or zap at monsters that pile up unable to reach you. It is the strongest defensive tool in the game, and the classic way to survive the deep levels and the return trip.
- Remember that picking it up destroys it. Leave it where it lies and come back to it; carry a second one for the next stand.

### Stairs and searching

- Find the staircase early on each level, before you need it. Knowing your exit turns most emergencies into a short retreat, and descending is often safer than fighting: a fresh level is usually kinder than the monster behind you. Search dead ends and suspicious wall stretches with a count prefix (`10s`, `20s`); secret doors hide rooms, and rooms hold the food and equipment you need. A ring of searching does this continuously.
- Do not linger. Wandering monsters arrive over time and the hunger clock never stops; a level fully explored is a level to leave. Traps cluster deeper down. Search before crossing open floor at low health, and remember a found trap stays live: mark its square in your mind and walk around it.

### Dangerous monsters

- Fight one at a time. Retreat into a doorway or passage so only one monster can reach you, and let groups string out behind you. Ranged weapons - arrows, bolts, darts, thrown daggers - soften anything before it closes. Evil eyes and flytraps punish adjacency: shoot them, or kill the evil eye before its gaze lands; never end a turn beside a flytrap you cannot kill next turn, because its damage grows while it holds you.
- Leprechauns and nymphs steal and vanish: kill them at range, or drop your gold-heavy and magic items before closing. A nymph cannot steal what you have equipped. Rust-beetles do no damage but ruin armour. Fight them in leather, with armour removed, or with a ring of maintain armor; a few rust hits can undo the best plate mail.
- Vampires and wraiths drain what healing cannot restore - maximum hit points and levels. Treat them as emergencies: haste, scare scrolls, teleport away, or simply leave the level. Dragons breathe along straight lines: never approach one orthogonally or diagonally in the open; zigzag, use doorways, and remember a fire stick is useless against them.
- An item sitting oddly still in a deep room may be a mockling. Throw something at suspicious items before walking up to them. Ur-viles confuse by gaze and incorpreapers are invisible: a potion or ring of see invisible, and a clear retreat path, matter more than raw damage from about level 16 down.

### Deep levels and the return trip

- The amulet waits at level 26; there is no prize for going deeper, and below 26 everything is strengthened. Descend with purpose: find the stairs, take what you need, and go. Before the deep descent, stockpile: food, healing, a scroll of teleportation or two, scare monster scrolls, and identified sticks with charges. Unidentified items are liabilities down there; identify or discard them above.
- The climb back up is not a victory lap. Levels are regenerated as you ascend, and no new items are placed on the way up - what you carry out of the depths is all you will get - so you meet each level tired and short of supplies, with nothing to replenish them. Keep escape items in reserve for the ascent, rest on scare scrolls, and do not stop to fight for gold you no longer need - though remember that on a win your whole pack is converted to score, so a light, valuable pack beats a heavy one. If the ascent goes badly, going back down is allowed and sometimes wise: a fresh level below may be safer than the room above, and the amulet is already yours.

## Differences from the original, and known limitations

- The careful run (Ctrl + direction) is an addition of this port; the plain run and `f` are as in the original. Runs and count repetitions stop when another key is pressed, and that key is consumed rather than queued as the next command.
- Item letters are fixed per item and preserved across saving and restoring, and `*` in an item prompt selects directly from the list. The original reassigned letters as the pack changed and only displayed the list.
- The options screen is a lettered list; all fourteen options persist in `ROGUE52.OPT`. The `askme` and `passgo` defaults are on, where the original had them off; a saved setting overrides the default.
- The nine renamed monsters (evil eye, flytrap, incorpreaper, mockling, primewyrm, quillimp, rust-beetle, ur-vile, xenophage) differ in name only.
- Input polls the key matrix and there is no typeahead: a very short tap during processing, or fast pasting, can be dropped. Press keys deliberately, and hold a key briefly if a tap seems to have been missed. Text input (name, call naming, string options) is the exception: it reads the key queue, so full-width characters, halfwidth kana, and FEP conversion results are accepted there.
