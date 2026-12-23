# Third-party notices

## Rogue 5.2 (original)

Copyright (c) 1980, 1981, 1982, Michael Toy, Ken Arnold, Glenn Wichman
BSD 3-clause licence; see [LICENSE](LICENSE).

## RogueForge reconstruction (source base)

This port is based on the RogueForge reconstructed source for
Rogue 5.2 (Roguelike Restoration Project):

- Project site: https://rogueforge.net/games/rogue-5-2/
- Source repository: https://github.com/rogueforge/rogue5.2

Compiled with a modified 4.1BSD toolchain, that source
byte-exactly reproduces the installed binary
`4.1.snap/usr/lasttape/usr/games/rogue`
(MD5 `7160b215bcb7708b830bb189f78313b9`) from the CSRG Archive
CD-ROM Disc 1. The binary was stripped, so identifier names are
inferred (mostly from other Rogue sources); comments and whitespace
are likewise inferred from available sources.

The reconstructed source is distributed under the same BSD
3-clause licence as the original Rogue 5.2 (Copyright (c)
1980, 1981, 1982, Michael Toy, Ken Arnold, Glenn Wichman); see
[LICENSE](LICENSE). Its LICENSE file carries no additional
copyright notice for the reconstruction work itself.

## PC Rogue slime (behaviour reference only)

The optional `slime` mode reproduces the behaviour of the slime
monster from PC Rogue 1.48 (A.I. Design, for Epyx), which takes
the snake's place there.  No PC Rogue source code is used or
transcribed in this port: the slime's statistics and behaviour
(2 hit dice, armour class 8, 1d3 damage; sluggish unless next to
the player; dividing when the player's attack misses) were taken
from published descriptions -- the RogueForge edition of
*The Rogue's Vade-Mecum* (https://rogueforge.net/docs/vade-mecum/),
the RogueForge PC Rogue 1.48 page
(https://rogueforge.net/games/pc-rogue-1-48/), and MaiZure's
"Decoded Rogue" walkthrough of the DOS version
(https://www.maizure.org/projects/decoded-rogue/SLIME_decoded.txt)
-- and implemented independently for this port.

## MAG and Pi image formats (specification reference only)

The background image loader reads 16-colour MAG and Pi images.
No code from any existing loader is used or transcribed: both
decoders were written for this port from the published format
specifications.

- MAG: "MAG FORMAT BIBLE" (MAGBIBLE.DOC, 1991) by Woody RINN and
  the Maki-chan Net, with its published errata; the specification
  states that the format may be used freely without restriction.
- Pi: PITECH.TXT (1991) by Yanagisawa, the author of the Pi format;
  the document may be freely redistributed, and the author asks
  to be credited by name, which this notice does.

## libx68k (elf2x68k runtime library)

The distributed executable links runtime code from libx68k, the
Human68k support library of the elf2x68k cross toolchain
(https://github.com/yunkya2/elf2x68k/). libx68k is part of the
elf2x68k `src/` tree, which is distributed under the BSD
3-clause licence:

Copyright (c) 2022, Yuichi Nakamura <yunk@ya2.so-net.ne.jp>
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions
are met:
* Redistributions of source code must retain the above copyright
  notice, this list of conditions and the following disclaimer.
* Redistributions in binary form must reproduce the above copyright
  notice, this list of conditions and the following disclaimer in
  the documentation and/or other materials provided with the
  distribution.
* Neither the name of the <organization> nor the names of its
  contributors may be used to endorse or promote products derived
  from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL <COPYRIGHT HOLDER> BE LIABLE FOR ANY
DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
(INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

## Build toolchain (not bundled)

Building requires the elf2x68k cross toolchain
(https://github.com/yunkya2/elf2x68k/), which provides
m68k-xelf-gcc (GCC), Newlib, and libx68k. The toolchain itself is
not included in this repository; the distributed executable links
runtime code from Newlib/libx68k under their respective licences
(GCC runtime library exception, Newlib licence, and the libx68k
BSD 3-clause licence above).

The Newlib licence terms (a collection of BSD-style and similar
permissive licences, by component) are listed in COPYING.NEWLIB:
https://sourceware.org/git/?p=newlib-cygwin.git;a=blob;f=COPYING.NEWLIB

## Not bundled

This repository does not contain, and the game does not require
redistribution of, any of the following:

- X68000 ROM images (IPL-ROM, CGROM/font ROM)
- Human68k system disks or other operating-system media
- Emulators or emulator-specific test files
- Save files, ranking files, or personal option files
  (`bin/ROGUE52.OPT` is a default sample only)

You need your own X68000 (or emulator) and Human68k environment to
run the game.
