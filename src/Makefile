# Copyright (c) 2026 YagenNankoz
# BSD 3-clause; see LICENSE.
# X68000 Rogue 5.2
#
# Requires the elf2x68k cross toolchain (m68k-xelf-gcc):
#   https://github.com/yunkya2/elf2x68k/
# Put m68k-xelf-gcc on PATH, or point TOOLCHAIN at its bin directory:
#   make TOOLCHAIN=/path/to/elf2x68k/m68k-xelf/bin
# Python 3 must be on PATH (elf2x68k.py runs at link time).

ifdef TOOLCHAIN
CC = $(TOOLCHAIN)/m68k-xelf-gcc
export PATH := $(TOOLCHAIN):$(PATH)
else
CC = m68k-xelf-gcc
endif

CFLAGS = -m68000 -O2 -std=gnu89 -DWIZARD -Wall -I.

SRCS = $(wildcard *.c)
OBJS = $(SRCS:.c=.o)

all: ROGUE52.X

ROGUE52.X: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

%.o: %.c rogue.h extern.h plat.h curses.h mesg.h color.h optfile.h
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f *.o *.X *.X.elf
.PHONY: all clean
