/* Copyright (c) 2026 YagenNankoz
 * BSD 3-clause; see LICENSE. */
/* mesg.c - message definition loader.
 *
 * Definition file format:
 *   # comment
 *   [section]
 *   123 = "string with %s placeholders"
 * Escapes inside the string: \\ \" \n \t \r.  Any other byte,
 * including Shift_JIS, is taken as-is.  Section names are grouping
 * only; numbers are global.
 *
 * A definition is refused (that message keeps its built-in default)
 * when it does not fit the slot capacity, or when its printf-style
 * placeholders do not match the default's argument types, because
 * the call sites pass fixed arguments.  Positional placeholders
 * (%1$s, %2$d, %2$*1$d) may reorder the arguments; the
 * type at each position must still match.  Width/flag decorations
 * may change freely.  See mesg_arg_types() for the exact rules.
 *
 * File access uses Human68k DOS calls directly so no stdio (and in
 * particular no printf family) is pulled in.
 */
#include <string.h>
#include <x68k/dos.h>
#include "mesg.h"

char mesg_pool[MESG_POOL_SIZE];

static const char *mesg_defaults[MESG_COUNT] = {
	"Message English version",	/* 1 (generated) */
	"slime-mold",	/* 2 main.c:183 */
	"Your name (%s): ",	/* 3 main.c:201 */
	"Your name: ",	/* 4 main.c:203 */
	"rogue",	/* 5 main.c:207 */
	"Hello %s, welcome to the dungeon of doom...",	/* 6 main.c:227 */
	"Ok, if you want to exit that badly, I'll have to allow it\n",	/* 7 main.c:257 */
	"%s",	/* 8 main.c:270 */
	"really quit?",	/* 9 main.c:309 */
	"You quit with %d gold pieces",	/* 10 main.c:315 */
	"--Press space to continue--",	/* 11 main.c:317 */
	"",	/* 12 command.c:83 */
	"you can move again",	/* 13 command.c:93 */
	"shell escape is not available",	/* 14 command.c:163 */
	"rogue version %s. (mctesq was here)",	/* 15 command.c:217 */
	"no trap there",	/* 16 command.c:229 */
	"not wizard any more",	/* 17 command.c:240 */
	"you are suddenly as smart as Ken Arnold in dungeon #%d",	/* 18 command.c:249 */
	"@ %d,%d",	/* 19 command.c:261 */
	"food left: %d",	/* 20 command.c:269 */
	"%d things in your pack",	/* 21 command.c:270 */
	"charge",	/* 22 command.c:277 */
	"illegal command '%s'",	/* 23 command.c:357 */
	"%s%s",	/* 24 command.c:398 */
	"",	/* 25 command.c:398 */
	"you found ",	/* 26 command.c:398 */
	"character you want help for (* for all): ",	/* 27 command.c:414 */
	"%s%s",	/* 28 command.c:428 */
	"unknown character '%s'",	/* 29 command.c:434 */
	"--Press space to continue--",	/* 30 command.c:451 */
	"what do you want identified? ",	/* 31 command.c:466 */
	"",	/* 32 command.c:471 */
	"wall of a room",	/* 33 command.c:480 */
	"gold",	/* 34 command.c:481 */
	"a staircase",	/* 35 command.c:482 */
	"door",	/* 36 command.c:483 */
	"room floor",	/* 37 command.c:484 */
	"you",	/* 38 command.c:485 */
	"passage",	/* 39 command.c:486 */
	"trap",	/* 40 command.c:487 */
	"potion",	/* 41 command.c:488 */
	"scroll",	/* 42 command.c:489 */
	"food",	/* 43 command.c:490 */
	"weapon",	/* 44 command.c:491 */
	"solid rock",	/* 45 command.c:492 */
	"armor",	/* 46 command.c:493 */
	"the Amulet of Yendor",	/* 47 command.c:494 */
	"ring",	/* 48 command.c:495 */
	"wand or staff",	/* 49 command.c:496 */
	"unknown character",	/* 50 command.c:497 */
	"'%s': %s",	/* 51 command.c:499 */
	"I see no way down",	/* 52 command.c:509 */
	"you feel a wrenching sensation in your gut",	/* 53 command.c:530 */
	"your way is magically blocked",	/* 54 command.c:533 */
	"I see no way up",	/* 55 command.c:535 */
	"call",	/* 56 command.c:548 */
	"you can't call that anything",	/* 57 command.c:577 */
	"that has already been identified",	/* 58 command.c:582 */
	"Was ",	/* 59 command.c:586 */
	"called \"%s\"",	/* 60 command.c:587 */
	"call it: ",	/* 61 command.c:589 */
	"what do you want to call it? ",	/* 62 command.c:591 */
	"--More--",	/* 63 io.c:98 */
	"^?",	/* 64 io.c:319 */
	"",	/* 65 io.c:349 */
	"Hungry",	/* 66 io.c:349 */
	"Weak",	/* 67 io.c:349 */
	"Faint",	/* 68 io.c:349 */
	"Level: %d  Gold: %-5d  Hp: %*d(%*d)  Str: %2d(%d)  Ac: %-2d  Exp: %d/%ld  %s",	/* 69 io.c:366 */
	"Terse output: ",	/* 70 options.c:33 */
	"Flush typeahead during battle: ",	/* 71 (unused; was the flush option prompt) */
	"Show position only at end of run: ",	/* 72 options.c:37 */
	"Do inventories one line at a time: ",	/* 73 options.c:39 */
	"Ask me about unidentified things: ",	/* 74 options.c:41 */
	"Follow turnings in passageways: ",	/* 75 options.c:43 */
	"Name: ",	/* 76 options.c:45 */
	"Fruit: ",	/* 77 options.c:47 */
	"Save file: ",	/* 78 options.c:49 */
	"--Press space to continue--",	/* 79 options.c:96 */
	"True",	/* 80 options.c:110 */
	"False",	/* 81 options.c:110 */
	"True",	/* 82 options.c:136 */
	"False",	/* 83 options.c:136 */
	"(T or F)",	/* 84 options.c:163 */
	"True",	/* 85 options.c:167 */
	"False",	/* 86 options.c:167 */
	"mace",	/* 87 extern.c:39 */
	"long sword",	/* 88 extern.c:40 */
	"short bow",	/* 89 extern.c:41 */
	"arrow",	/* 90 extern.c:42 */
	"dagger",	/* 91 extern.c:43 */
	"two handed sword",	/* 92 extern.c:44 */
	"dart",	/* 93 extern.c:45 */
	"crossbow",	/* 94 extern.c:46 */
	"crossbow bolt",	/* 95 extern.c:47 */
	"spear",	/* 96 extern.c:48 */
	"leather armor",	/* 97 extern.c:52 */
	"ring mail",	/* 98 extern.c:53 */
	"studded leather armor",	/* 99 extern.c:54 */
	"scale mail",	/* 100 extern.c:55 */
	"chain mail",	/* 101 extern.c:56 */
	"splint mail",	/* 102 extern.c:57 */
	"banded mail",	/* 103 extern.c:58 */
	"plate mail",	/* 104 extern.c:59 */
	"giant ant",	/* 105 extern.c:162 */
	"bat",	/* 106 extern.c:163 */
	"centaur",	/* 107 extern.c:164 */
	"dragon",	/* 108 extern.c:165 */
	"evil eye",	/* 109 extern.c:166 */
	"flytrap",	/* 110 extern.c:169 */
	"gnome",	/* 111 extern.c:170 */
	"hobgoblin",	/* 112 extern.c:171 */
	"incorpreaper",	/* 113 extern.c:172 */
	"jackal",	/* 114 extern.c:173 */
	"kobold",	/* 115 extern.c:174 */
	"leprechaun",	/* 116 extern.c:175 */
	"mockling",	/* 117 extern.c:176 */
	"nymph",	/* 118 extern.c:177 */
	"orc",	/* 119 extern.c:178 */
	"primewyrm",	/* 120 extern.c:179 */
	"quillimp",	/* 121 extern.c:180 */
	"rust-beetle",	/* 122 extern.c:181 */
	"snake",	/* 123 extern.c:182 */
	"troll",	/* 124 extern.c:183 */
	"ur-vile",	/* 125 extern.c:184 */
	"vampire",	/* 126 extern.c:185 */
	"wraith",	/* 127 extern.c:186 */
	"xenophage",	/* 128 extern.c:187 */
	"yeti",	/* 129 extern.c:188 */
	"zombie",	/* 130 extern.c:189 */
	"monster confusion",	/* 131 extern.c:205 */
	"magic mapping",	/* 132 extern.c:206 */
	"hold monster",	/* 133 extern.c:207 */
	"sleep",	/* 134 extern.c:208 */
	"enchant armor",	/* 135 extern.c:209 */
	"identify",	/* 136 extern.c:210 */
	"scare monster",	/* 137 extern.c:211 */
	"gold detection",	/* 138 extern.c:212 */
	"teleportation",	/* 139 extern.c:213 */
	"enchant weapon",	/* 140 extern.c:214 */
	"create monster",	/* 141 extern.c:215 */
	"remove curse",	/* 142 extern.c:216 */
	"aggravate monsters",	/* 143 extern.c:217 */
	"blank paper",	/* 144 extern.c:218 */
	"genocide",	/* 145 extern.c:219 */
	"confusion",	/* 146 extern.c:223 */
	"paralysis",	/* 147 extern.c:224 */
	"poison",	/* 148 extern.c:225 */
	"gain strength",	/* 149 extern.c:226 */
	"see invisible",	/* 150 extern.c:227 */
	"healing",	/* 151 extern.c:228 */
	"monster detection",	/* 152 extern.c:229 */
	"magic detection",	/* 153 extern.c:230 */
	"raise level",	/* 154 extern.c:231 */
	"extra healing",	/* 155 extern.c:232 */
	"haste self",	/* 156 extern.c:233 */
	"restore strength",	/* 157 extern.c:234 */
	"blindness",	/* 158 extern.c:235 */
	"thirst quenching",	/* 159 extern.c:236 */
	"protection",	/* 160 extern.c:240 */
	"add strength",	/* 161 extern.c:241 */
	"sustain strength",	/* 162 extern.c:242 */
	"searching",	/* 163 extern.c:243 */
	"see invisible",	/* 164 extern.c:244 */
	"adornment",	/* 165 extern.c:245 */
	"aggravate monster",	/* 166 extern.c:246 */
	"dexterity",	/* 167 extern.c:247 */
	"increase damage",	/* 168 extern.c:248 */
	"regeneration",	/* 169 extern.c:249 */
	"slow digestion",	/* 170 extern.c:250 */
	"teleportation",	/* 171 extern.c:251 */
	"stealth",	/* 172 extern.c:252 */
	"maintain armor",	/* 173 extern.c:253 */
	"light",	/* 174 extern.c:257 */
	"striking",	/* 175 extern.c:258 */
	"lightning",	/* 176 extern.c:259 */
	"fire",	/* 177 extern.c:260 */
	"cold",	/* 178 extern.c:261 */
	"polymorph",	/* 179 extern.c:262 */
	"magic missile",	/* 180 extern.c:263 */
	"haste monster",	/* 181 extern.c:264 */
	"slow monster",	/* 182 extern.c:265 */
	"drain life",	/* 183 extern.c:266 */
	"nothing",	/* 184 extern.c:267 */
	"teleport away",	/* 185 extern.c:268 */
	"teleport to",	/* 186 extern.c:269 */
	"cancellation",	/* 187 extern.c:270 */
	"\tprints help",	/* 188 extern.c:274 */
	"\tidentify object",	/* 189 extern.c:275 */
	"\tleft",	/* 190 extern.c:276 */
	"\tdown",	/* 191 extern.c:277 */
	"\tup",	/* 192 extern.c:278 */
	"\tright",	/* 193 extern.c:279 */
	"\tup & left",	/* 194 extern.c:280 */
	"\tup & right",	/* 195 extern.c:281 */
	"\tdown & left",	/* 196 extern.c:282 */
	"\tdown & right",	/* 197 extern.c:283 */
	"\trun left",	/* 198 extern.c:284 */
	"\trun down",	/* 199 extern.c:285 */
	"\trun up",	/* 200 extern.c:286 */
	"\trun right",	/* 201 extern.c:287 */
	"\trun up & left",	/* 202 extern.c:288 */
	"\trun up & right",	/* 203 extern.c:289 */
	"\trun down & left",	/* 204 extern.c:290 */
	"\trun down & right",	/* 205 extern.c:291 */
	"<dir>\tthrow something",	/* 206 extern.c:292 */
	"<dir>\tforward until find something",	/* 207 extern.c:293 */
	"<dir>\tzap a wand in a direction",	/* 208 extern.c:294 */
	"<dir>\tidentify trap type",	/* 209 extern.c:295 */
	"\tsearch for trap/secret door",	/* 210 extern.c:296 */
	"\tgo down a staircase",	/* 211 extern.c:297 */
	"\tgo up a staircase",	/* 212 extern.c:298 */
	"\trest for a while",	/* 213 extern.c:299 */
	"\tinventory",	/* 214 extern.c:300 */
	"\tinventory single item",	/* 215 extern.c:301 */
	"\tquaff potion",	/* 216 extern.c:302 */
	"\tread paper",	/* 217 extern.c:303 */
	"\teat food",	/* 218 extern.c:304 */
	"\twield a weapon",	/* 219 extern.c:305 */
	"\twear armor",	/* 220 extern.c:306 */
	"\ttake armor off",	/* 221 extern.c:307 */
	"\tput on ring",	/* 222 extern.c:308 */
	"\tremove ring",	/* 223 extern.c:309 */
	"\tdrop object",	/* 224 extern.c:310 */
	"\tcall object",	/* 225 extern.c:311 */
	"\trecall what's been discovered",	/* 226 extern.c:312 */
	"\texamine/set options",	/* 227 extern.c:313 */
	"\tredraw screen",	/* 228 extern.c:314 */
	"\trepeat last message",	/* 229 extern.c:315 */
	"\tcancel command",	/* 230 extern.c:316 */
	"\tshell escape",	/* 231 extern.c:317 */
	"\tsave game",	/* 232 extern.c:318 */
	"\tquit",	/* 233 extern.c:319 */
	"amber",	/* 234 init.c:88 */
	"aquamarine",	/* 235 init.c:89 */
	"black",	/* 236 init.c:90 */
	"blue",	/* 237 init.c:91 */
	"brown",	/* 238 init.c:92 */
	"clear",	/* 239 init.c:93 */
	"crimson",	/* 240 init.c:94 */
	"cyan",	/* 241 init.c:95 */
	"ecru",	/* 242 init.c:96 */
	"gold",	/* 243 init.c:97 */
	"green",	/* 244 init.c:98 */
	"grey",	/* 245 init.c:99 */
	"magenta",	/* 246 init.c:100 */
	"orange",	/* 247 init.c:101 */
	"pink",	/* 248 init.c:102 */
	"plaid",	/* 249 init.c:103 */
	"purple",	/* 250 init.c:104 */
	"red",	/* 251 init.c:105 */
	"silver",	/* 252 init.c:106 */
	"tan",	/* 253 init.c:107 */
	"tangerine",	/* 254 init.c:108 */
	"topaz",	/* 255 init.c:109 */
	"turquoise",	/* 256 init.c:110 */
	"vermilion",	/* 257 init.c:111 */
	"violet",	/* 258 init.c:112 */
	"white",	/* 259 init.c:113 */
	"yellow",	/* 260 init.c:114 */
	"a",	/* 261 init.c:120 */
	"ab",	/* 262 init.c:120 */
	"ag",	/* 263 init.c:120 */
	"aks",	/* 264 init.c:120 */
	"ala",	/* 265 init.c:120 */
	"an",	/* 266 init.c:120 */
	"ankh",	/* 267 init.c:120 */
	"app",	/* 268 init.c:120 */
	"arg",	/* 269 init.c:120 */
	"arze",	/* 270 init.c:120 */
	"ash",	/* 271 init.c:121 */
	"ban",	/* 272 init.c:121 */
	"bar",	/* 273 init.c:121 */
	"bat",	/* 274 init.c:121 */
	"bek",	/* 275 init.c:121 */
	"bie",	/* 276 init.c:121 */
	"bin",	/* 277 init.c:121 */
	"bit",	/* 278 init.c:121 */
	"bjor",	/* 279 init.c:121 */
	"blu",	/* 280 init.c:122 */
	"bot",	/* 281 init.c:122 */
	"bu",	/* 282 init.c:122 */
	"byt",	/* 283 init.c:122 */
	"comp",	/* 284 init.c:122 */
	"con",	/* 285 init.c:122 */
	"cos",	/* 286 init.c:122 */
	"cre",	/* 287 init.c:122 */
	"dalf",	/* 288 init.c:122 */
	"dan",	/* 289 init.c:123 */
	"den",	/* 290 init.c:123 */
	"do",	/* 291 init.c:123 */
	"e",	/* 292 init.c:123 */
	"eep",	/* 293 init.c:123 */
	"el",	/* 294 init.c:123 */
	"eng",	/* 295 init.c:123 */
	"er",	/* 296 init.c:123 */
	"ere",	/* 297 init.c:123 */
	"erk",	/* 298 init.c:123 */
	"esh",	/* 299 init.c:124 */
	"evs",	/* 300 init.c:124 */
	"fa",	/* 301 init.c:124 */
	"fid",	/* 302 init.c:124 */
	"for",	/* 303 init.c:124 */
	"fri",	/* 304 init.c:124 */
	"fu",	/* 305 init.c:124 */
	"gan",	/* 306 init.c:124 */
	"gar",	/* 307 init.c:124 */
	"glen",	/* 308 init.c:125 */
	"gop",	/* 309 init.c:125 */
	"gre",	/* 310 init.c:125 */
	"ha",	/* 311 init.c:125 */
	"he",	/* 312 init.c:125 */
	"hyd",	/* 313 init.c:125 */
	"i",	/* 314 init.c:125 */
	"ing",	/* 315 init.c:125 */
	"ion",	/* 316 init.c:125 */
	"ip",	/* 317 init.c:125 */
	"ish",	/* 318 init.c:126 */
	"it",	/* 319 init.c:126 */
	"ite",	/* 320 init.c:126 */
	"iv",	/* 321 init.c:126 */
	"jo",	/* 322 init.c:126 */
	"kho",	/* 323 init.c:126 */
	"kli",	/* 324 init.c:126 */
	"klis",	/* 325 init.c:126 */
	"la",	/* 326 init.c:126 */
	"lech",	/* 327 init.c:126 */
	"man",	/* 328 init.c:127 */
	"mar",	/* 329 init.c:127 */
	"me",	/* 330 init.c:127 */
	"mi",	/* 331 init.c:127 */
	"mic",	/* 332 init.c:127 */
	"mik",	/* 333 init.c:127 */
	"mon",	/* 334 init.c:127 */
	"mung",	/* 335 init.c:127 */
	"mur",	/* 336 init.c:127 */
	"nej",	/* 337 init.c:128 */
	"nelg",	/* 338 init.c:128 */
	"nep",	/* 339 init.c:128 */
	"ner",	/* 340 init.c:128 */
	"nes",	/* 341 init.c:128 */
	"nes",	/* 342 init.c:128 */
	"nih",	/* 343 init.c:128 */
	"nin",	/* 344 init.c:128 */
	"o",	/* 345 init.c:128 */
	"od",	/* 346 init.c:128 */
	"ood",	/* 347 init.c:129 */
	"org",	/* 348 init.c:129 */
	"orn",	/* 349 init.c:129 */
	"ox",	/* 350 init.c:129 */
	"oxy",	/* 351 init.c:129 */
	"pay",	/* 352 init.c:129 */
	"pet",	/* 353 init.c:129 */
	"ple",	/* 354 init.c:129 */
	"plu",	/* 355 init.c:129 */
	"po",	/* 356 init.c:129 */
	"pot",	/* 357 init.c:130 */
	"prok",	/* 358 init.c:130 */
	"re",	/* 359 init.c:130 */
	"rea",	/* 360 init.c:130 */
	"rhov",	/* 361 init.c:130 */
	"ri",	/* 362 init.c:130 */
	"ro",	/* 363 init.c:130 */
	"rog",	/* 364 init.c:130 */
	"rok",	/* 365 init.c:130 */
	"rol",	/* 366 init.c:130 */
	"sa",	/* 367 init.c:131 */
	"san",	/* 368 init.c:131 */
	"sat",	/* 369 init.c:131 */
	"see",	/* 370 init.c:131 */
	"sef",	/* 371 init.c:131 */
	"seh",	/* 372 init.c:131 */
	"shu",	/* 373 init.c:131 */
	"ski",	/* 374 init.c:131 */
	"sna",	/* 375 init.c:131 */
	"sne",	/* 376 init.c:132 */
	"snik",	/* 377 init.c:132 */
	"sno",	/* 378 init.c:132 */
	"so",	/* 379 init.c:132 */
	"sol",	/* 380 init.c:132 */
	"sri",	/* 381 init.c:132 */
	"sta",	/* 382 init.c:132 */
	"sun",	/* 383 init.c:132 */
	"ta",	/* 384 init.c:132 */
	"tab",	/* 385 init.c:133 */
	"tem",	/* 386 init.c:133 */
	"ther",	/* 387 init.c:133 */
	"ti",	/* 388 init.c:133 */
	"tox",	/* 389 init.c:133 */
	"trol",	/* 390 init.c:133 */
	"tue",	/* 391 init.c:133 */
	"turs",	/* 392 init.c:133 */
	"u",	/* 393 init.c:133 */
	"ulk",	/* 394 init.c:134 */
	"um",	/* 395 init.c:134 */
	"un",	/* 396 init.c:134 */
	"uni",	/* 397 init.c:134 */
	"ur",	/* 398 init.c:134 */
	"val",	/* 399 init.c:134 */
	"viv",	/* 400 init.c:134 */
	"vly",	/* 401 init.c:134 */
	"vom",	/* 402 init.c:134 */
	"wah",	/* 403 init.c:134 */
	"wed",	/* 404 init.c:135 */
	"werg",	/* 405 init.c:135 */
	"wex",	/* 406 init.c:135 */
	"whon",	/* 407 init.c:135 */
	"wun",	/* 408 init.c:135 */
	"xo",	/* 409 init.c:135 */
	"y",	/* 410 init.c:135 */
	"yot",	/* 411 init.c:135 */
	"yu",	/* 412 init.c:135 */
	"zant",	/* 413 init.c:136 */
	"zap",	/* 414 init.c:136 */
	"zeb",	/* 415 init.c:136 */
	"zim",	/* 416 init.c:136 */
	"zok",	/* 417 init.c:136 */
	"zon",	/* 418 init.c:136 */
	"zum",	/* 419 init.c:136 */
	"agate",	/* 420 init.c:145 */
	"alexandrite",	/* 421 init.c:146 */
	"amethyst",	/* 422 init.c:147 */
	"carnelian",	/* 423 init.c:148 */
	"diamond",	/* 424 init.c:149 */
	"emerald",	/* 425 init.c:150 */
	"germanium",	/* 426 init.c:151 */
	"granite",	/* 427 init.c:152 */
	"garnet",	/* 428 init.c:153 */
	"jade",	/* 429 init.c:154 */
	"kryptonite",	/* 430 init.c:155 */
	"lapis lazuli",	/* 431 init.c:156 */
	"moonstone",	/* 432 init.c:157 */
	"obsidian",	/* 433 init.c:158 */
	"onyx",	/* 434 init.c:159 */
	"opal",	/* 435 init.c:160 */
	"pearl",	/* 436 init.c:161 */
	"peridot",	/* 437 init.c:162 */
	"ruby",	/* 438 init.c:163 */
	"saphire",	/* 439 init.c:164 */
	"stibotantalite",	/* 440 init.c:165 */
	"tiger eye",	/* 441 init.c:166 */
	"topaz",	/* 442 init.c:167 */
	"turquoise",	/* 443 init.c:168 */
	"taaffeite",	/* 444 init.c:169 */
	"zircon",	/* 445 init.c:170 */
	"avocado wood",	/* 446 init.c:176 */
	"balsa",	/* 447 init.c:177 */
	"bamboo",	/* 448 init.c:178 */
	"banyan",	/* 449 init.c:179 */
	"birch",	/* 450 init.c:180 */
	"cedar",	/* 451 init.c:181 */
	"cherry",	/* 452 init.c:182 */
	"cinnibar",	/* 453 init.c:183 */
	"cypress",	/* 454 init.c:184 */
	"dogwood",	/* 455 init.c:185 */
	"driftwood",	/* 456 init.c:186 */
	"ebony",	/* 457 init.c:187 */
	"elm",	/* 458 init.c:188 */
	"eucalyptus",	/* 459 init.c:189 */
	"fall",	/* 460 init.c:190 */
	"hemlock",	/* 461 init.c:191 */
	"holly",	/* 462 init.c:192 */
	"ironwood",	/* 463 init.c:193 */
	"kukui wood",	/* 464 init.c:194 */
	"mahogany",	/* 465 init.c:195 */
	"manzanita",	/* 466 init.c:196 */
	"maple",	/* 467 init.c:197 */
	"oaken",	/* 468 init.c:198 */
	"persimmon wood",	/* 469 init.c:199 */
	"pecan",	/* 470 init.c:200 */
	"pine",	/* 471 init.c:201 */
	"poplar",	/* 472 init.c:202 */
	"redwood",	/* 473 init.c:203 */
	"rosewood",	/* 474 init.c:204 */
	"spruce",	/* 475 init.c:205 */
	"teak",	/* 476 init.c:206 */
	"walnut",	/* 477 init.c:207 */
	"zebrawood",	/* 478 init.c:208 */
	"aluminum",	/* 479 init.c:214 */
	"beryllium",	/* 480 init.c:215 */
	"bone",	/* 481 init.c:216 */
	"brass",	/* 482 init.c:217 */
	"bronze",	/* 483 init.c:218 */
	"copper",	/* 484 init.c:219 */
	"electrum",	/* 485 init.c:220 */
	"gold",	/* 486 init.c:221 */
	"iron",	/* 487 init.c:222 */
	"lead",	/* 488 init.c:223 */
	"magnesium",	/* 489 init.c:224 */
	"mercury",	/* 490 init.c:225 */
	"nickel",	/* 491 init.c:226 */
	"pewter",	/* 492 init.c:227 */
	"platinum",	/* 493 init.c:228 */
	"steel",	/* 494 init.c:229 */
	"silver",	/* 495 init.c:230 */
	"silicon",	/* 496 init.c:231 */
	"tin",	/* 497 init.c:232 */
	"titanium",	/* 498 init.c:233 */
	"tungsten",	/* 499 init.c:234 */
	"zinc",	/* 500 init.c:235 */
	"wand",	/* 501 init.c:376 */
	"staff",	/* 502 init.c:387 */
	"",	/* 503 unused gap */
	"",	/* 504 unused gap */
	"",	/* 505 unused gap */
	"",	/* 506 unused gap */
	"",	/* 507 unused gap */
	"",	/* 508 unused gap */
	"",	/* 509 unused gap */
	"",	/* 510 unused gap */
	"",	/* 511 unused gap */
	"",	/* 512 unused gap */
	"",	/* 513 unused gap */
	"",	/* 514 unused gap */
	"",	/* 515 unused gap */
	"",	/* 516 unused gap */
	"",	/* 517 unused gap */
	"",	/* 518 unused gap */
	"",	/* 519 unused gap */
	"",	/* 520 unused gap */
	"",	/* 521 unused gap */
	"",	/* 522 unused gap */
	"",	/* 523 unused gap */
	"armor class ",	/* 524 things.c:98 */
	"",	/* 525 unused gap */
	"",	/* 526 unused gap */
	"",	/* 527 unused gap */
	"",	/* 528 unused gap */
	"",	/* 529 unused gap */
	"",	/* 530 unused gap */
	"",	/* 531 unused gap */
	"",	/* 532 unused gap */
	"",	/* 533 unused gap */
	"",	/* 534 unused gap */
	"Picked up something funny %s",	/* 535 things.c:132 */
	"Something bizarre %s",	/* 536 things.c:133 */
	" (being worn)",	/* 537 things.c:137 */
	" (weapon in hand)",	/* 538 things.c:139 */
	" (on left hand)",	/* 539 things.c:141 */
	" (on right hand)",	/* 540 things.c:143 */
	"there is something there already",	/* 541 things.c:164 */
	"drop",	/* 542 things.c:167 */
	"dropped %s",	/* 543 things.c:196 */
	"you can't.  It appears to be cursed",	/* 544 things.c:213 */
	"Picked a bad armor %d",	/* 545 things.c:306 */
	"Picked a bad kind of object",	/* 546 things.c:343 */
	"bad pick_one: %d from %d items",	/* 547 things.c:371 */
	"%s: %d%%",	/* 548 things.c:373 */
	"for ",	/* 549 things.c:406 */
	"what type",	/* 550 things.c:407 */
	" of object do you want a list",	/* 551 things.c:409 */
	"? (* for all)",	/* 552 things.c:410 */
	"",	/* 553 things.c:415 */
	"Not a type",	/* 554 things.c:426 */
	"Please type one of %c%c%c%c (ESCAPE to quit)",	/* 555 things.c:428 */
	"",	/* 556 things.c:434 */
	"",	/* 557 things.c:436 */
	"",	/* 558 things.c:438 */
	"%s",	/* 559 things.c:497 */
	"--Press space to continue--",	/* 560 things.c:550 */
	"Nothing",	/* 561 things.c:596 */
	"Haven't discovered anything",	/* 562 things.c:598 */
	"potion",	/* 563 things.c:604 */
	"scroll",	/* 564 things.c:605 */
	"ring",	/* 565 things.c:606 */
	"stick",	/* 566 things.c:607 */
	" about any %ss",	/* 567 things.c:609 */
	"you can't carry anything else",	/* 568 pack.c:70 */
	"the scroll turns to dust as you pick it up",	/* 569 pack.c:82 */
	"you now have ",	/* 570 pack.c:182 */
	"%s (%c)",	/* 571 pack.c:183 */
	"%c) %%s",	/* 572 pack.c:207 */
	"empty handed",	/* 573 pack.c:213 */
	"nothing appropriate",	/* 574 pack.c:214 */
	"you are empty handed",	/* 575 pack.c:216 */
	"you don't have anything appropriate",	/* 576 pack.c:217 */
	"Where did you pick a '%s' up???",	/* 577 pack.c:245 */
	"you aren't carrying anything",	/* 578 pack.c:270 */
	"a) %s",	/* 579 pack.c:272 */
	"item: ",	/* 580 pack.c:275 */
	"which item do you wish to inventory: ",	/* 581 pack.c:275 */
	"",	/* 582 pack.c:279 */
	"%c) %s",	/* 583 pack.c:285 */
	"'%s' not in pack",	/* 584 pack.c:289 */
	"range is 'a' to '%c'",	/* 585 pack.c:290 */
	"you aren't carrying anything",	/* 586 pack.c:307 */
	"which object do you want to ",	/* 587 pack.c:313 */
	" what",	/* 588 pack.c:316 */
	"? (* for list): ",	/* 589 pack.c:317 */
	"",	/* 590 pack.c:326 */
	"please specify a letter between 'a' and '%c'",	/* 591 pack.c:344 */
	"you found ",	/* 592 pack.c:389 */
	"%d gold pieces",	/* 593 pack.c:390 */
	"Fight what @ %d,%d",	/* 594 fight.c:35 */
	"wait! That's a mockling!",	/* 595 fight.c:53 */
	"it",	/* 596 fight.c:57 */
	"your hands stop glowing red",	/* 597 fight.c:72 */
	"the %s appears confused",	/* 598 fight.c:77 */
	"it",	/* 599 fight.c:106 */
	"The rust vanishes instantly",	/* 600 fight.c:126 */
	"your armor appears to be weaker now. Oh my!",	/* 601 fight.c:131 */
	"your armor weakens",	/* 602 fight.c:133 */
	"you are transfixed",	/* 603 fight.c:144 */
	" by the gaze of the evil eye",	/* 604 fight.c:146 */
	"you feel a sting in your arm and now feel weaker",	/* 605 fight.c:159 */
	"a sting has weakened you",	/* 606 fight.c:161 */
	"a sting momentarily weakens you",	/* 607 fight.c:165 */
	"sting has no effect",	/* 608 fight.c:167 */
	"you suddenly feel weaker",	/* 609 fight.c:199 */
	"your purse feels lighter",	/* 610 fight.c:222 */
	"she stole %s!",	/* 611 fight.c:249 */
	"she stole %s!",	/* 612 fight.c:256 */
	"welcome to level %d",	/* 613 fight.c:313 */
	"Damage for %dd%d came out %d, dplus = %d, add_dam = %d, def_arm = %d",	/* 614 fight.c:410 */
	"you",	/* 615 fight.c:436 */
	"it",	/* 616 fight.c:438 */
	"the ",	/* 617 fight.c:441 */
	"",	/* 618 unused gap */
	"",	/* 619 unused gap */
	"",	/* 620 unused gap */
	"",	/* 621 unused gap */
	"",	/* 622 unused gap */
	"",	/* 623 unused gap */
	"",	/* 624 unused gap */
	"",	/* 625 unused gap */
	"",	/* 626 unused gap */
	"",	/* 627 unused gap */
	"",	/* 628 unused gap */
	"",	/* 629 unused gap */
	"",	/* 630 unused gap */
	"",	/* 631 unused gap */
	"",	/* 632 unused gap */
	"",	/* 633 unused gap */
	"",	/* 634 unused gap */
	"",	/* 635 unused gap */
	"",	/* 636 unused gap */
	"",	/* 637 unused gap */
	"",	/* 638 unused gap */
	"",	/* 639 unused gap */
	"",	/* 640 unused gap */
	"",	/* 641 unused gap */
	"",	/* 642 unused gap */
	"",	/* 643 unused gap */
	"",	/* 644 unused gap */
	"",	/* 645 unused gap */
	"",	/* 646 unused gap */
	"started a wandering %s",	/* 647 monsters.c:144 */
	"can't find monster in wake_monster",	/* 648 monsters.c:162 */
	"the ur-vile's gaze has confused you",	/* 649 monsters.c:191 */
	"which monster",	/* 650 monsters.c:220 */
	" do you wish to wipe out",	/* 651 monsters.c:222 */
	"? ",	/* 652 monsters.c:223 */
	"please specifiy a letter between 'A' and 'Z'",	/* 653 monsters.c:230 */
	"there will be ",	/* 654 monsters.c:249 */
	"no more %ss",	/* 655 monsters.c:250 */
	"flame",	/* 656 chase.c:103 */
	"couldn't find monster in runto at (%d,%d)",	/* 657 chase.c:208 */
	"in some bizarre place (%d, %d)",	/* 658 chase.c:339 */
	"you are still stuck in the bear trap",	/* 659 move.c:43 */
	"you are being held",	/* 660 move.c:90 */
	"you fell into a trap!",	/* 661 move.c:250 */
	"you are caught in a bear trap",	/* 662 move.c:253 */
	"a strange white mist envelops you and you fall asleep",	/* 663 move.c:257 */
	"an arrow killed you",	/* 664 move.c:264 */
	"oh no! An arrow shot you",	/* 665 move.c:268 */
	"an arrow shoots past you",	/* 666 move.c:282 */
	"a poisoned dart killed you",	/* 667 move.c:294 */
	"a small dart just hit you in the shoulder",	/* 668 move.c:299 */
	"a small dart whizzes by your ear and vanishes",	/* 669 move.c:302 */
	"you feel less confused now",	/* 670 daemons.c:80 */
	"the veil of darkness lifts",	/* 671 daemons.c:112 */
	"you feel yourself slowing down",	/* 672 daemons.c:123 */
	"you feel too weak from lack of food.  ",	/* 673 daemons.c:149 */
	"You faint",	/* 674 daemons.c:150 */
	"you are starting to feel weak",	/* 675 daemons.c:160 */
	"you are starting to get hungry",	/* 676 daemons.c:166 */
	"getting hungry",	/* 677 daemons.c:168 */
	"Ran out of fuse slots",	/* 678 daemon.c:41 */
	"a trapdoor",	/* 679 misc.c:22 */
	"you found a trapdoor",	/* 680 misc.c:22 */
	"a beartrap",	/* 681 misc.c:24 */
	"you found a beartrap",	/* 682 misc.c:24 */
	"a sleeping gas trap",	/* 683 misc.c:26 */
	"you found a sleeping gas trap",	/* 684 misc.c:26 */
	"an arrow trap",	/* 685 misc.c:28 */
	"you found an arrow trap",	/* 686 misc.c:28 */
	"a teleport trap",	/* 687 misc.c:30 */
	"you found a teleport trap",	/* 688 misc.c:30 */
	"a dart trap",	/* 689 misc.c:32 */
	"you found a poison dart trap",	/* 690 misc.c:32 */
	"wierd trap: %d",	/* 691 misc.c:34 */
	"Non-object %d,%d",	/* 692 misc.c:210 */
	"eat",	/* 693 misc.c:225 */
	"ugh, you would get ill if you ate that",	/* 694 misc.c:230 */
	"that's Inedible!",	/* 695 misc.c:232 */
	"my, that was a yummy %s",	/* 696 misc.c:249 */
	"yuk, this food tastes awful",	/* 697 misc.c:254 */
	"yum, that tasted good",	/* 698 misc.c:258 */
	"you faint from exhaustion",	/* 699 misc.c:310 */
	"n",	/* 700 misc.c:350 */
	"",	/* 701 misc.c:352 */
	"That's already ",	/* 702 misc.c:369 */
	"in use",	/* 703 misc.c:370 */
	"which direction? ",	/* 704 misc.c:387 */
	"direction: ",	/* 705 misc.c:389 */
	"call it: ",	/* 706 misc.c:460 */
	"what do you want to call it? ",	/* 707 misc.c:460 */
	"you are already wearing some",	/* 708 armor.c:21 */
	".  You'll have to take it off first",	/* 709 armor.c:23 */
	"wear",	/* 710 armor.c:28 */
	"you can't wear that",	/* 711 armor.c:32 */
	"you are now ",	/* 712 armor.c:40 */
	"wearing %s",	/* 713 armor.c:41 */
	"not wearing armor",	/* 714 armor.c:56 */
	"you aren't wearing any armor",	/* 715 armor.c:58 */
	"was",	/* 716 armor.c:65 */
	"you used to be ",	/* 717 armor.c:67 */
	" wearing %c) %s",	/* 718 armor.c:68 */
	"throw",	/* 719 weapons.c:43 */
	"%s vanishes as it hits the ground",	/* 720 weapons.c:158 */
	"%s%d",	/* 721 weapons.c:202 */
	"",	/* 722 weapons.c:202 */
	"+",	/* 723 weapons.c:202 */
	",%s%d",	/* 724 weapons.c:204 */
	"",	/* 725 weapons.c:204 */
	"+",	/* 726 weapons.c:204 */
	"wield",	/* 727 weapons.c:224 */
	"you can't wield armor",	/* 728 weapons.c:233 */
	"you are now ",	/* 729 weapons.c:242 */
	"wielding %s (%c)",	/* 730 weapons.c:243 */
	"quaff",	/* 731 potions.c:19 */
	"yuk! Why would you want to drink that?",	/* 732 potions.c:28 */
	"that's undrinkable",	/* 733 potions.c:30 */
	"wait, what's going on here. Huh? What? Who?",	/* 734 potions.c:50 */
	"you feel very sick now",	/* 735 potions.c:57 */
	"you feel momentarily sick",	/* 736 potions.c:60 */
	"you begin to feel better",	/* 737 potions.c:66 */
	"you feel stronger, now.  What bulging muscles!",	/* 738 potions.c:70 */
	"you have a strange feeling for a moment",	/* 739 potions.c:75 */
	"You sense the presence of magic on this level.--More--",	/* 740 potions.c:113 */
	"you have a strange feeling for a moment, then it passes",	/* 741 potions.c:117 */
	"you can't move",	/* 742 potions.c:122 */
	"this potion tastes like %s juice",	/* 743 potions.c:131 */
	"you suddenly feel much more skillful",	/* 744 potions.c:134 */
	"you begin to feel much better",	/* 745 potions.c:145 */
	"you feel yourself moving much faster",	/* 746 potions.c:149 */
	"hey, this tastes great.  It make you feel warm all over",	/* 747 potions.c:161 */
	"a cloak of darkness falls around you",	/* 748 potions.c:170 */
	"this potion tastes extremely dull",	/* 749 potions.c:172 */
	"what an odd tasting potion!",	/* 750 potions.c:174 */
	"read",	/* 751 scrolls.c:24 */
	"there is nothing on it to read",	/* 752 scrolls.c:30 */
	"nothing to read",	/* 753 scrolls.c:32 */
	"as you read the scroll, it vanishes",	/* 754 scrolls.c:35 */
	"your hands begin to glow red",	/* 755 scrolls.c:48 */
	"your armor glows faintly for a moment",	/* 756 scrolls.c:54 */
	"you fall asleep",	/* 757 scrolls.c:78 */
	"you hear a faint cry of anguish in the distance",	/* 758 scrolls.c:121 */
	"this scroll is an identify scroll",	/* 759 scrolls.c:128 */
	"oh, now this scroll has a map on it",	/* 760 scrolls.c:135 */
	"You begin to feel greedy and you sense gold.--More--",	/* 761 scrolls.c:182 */
	"you feel a pull downward",	/* 762 scrolls.c:185 */
	"you feel a strange sense of loss",	/* 763 scrolls.c:201 */
	"your %s glows blue for a moment",	/* 764 scrolls.c:209 */
	"you hear maniacal laughter in the distance",	/* 765 scrolls.c:216 */
	"you feel as if somebody is watching over you",	/* 766 scrolls.c:226 */
	"you hear a high pitched humming noise",	/* 767 scrolls.c:233 */
	"this scroll seems to be blank",	/* 768 scrolls.c:235 */
	"you have been granted the boon of genocide",	/* 769 scrolls.c:238 */
	"what a puzzling scroll!",	/* 770 scrolls.c:241 */
	"put on",	/* 771 rings.c:20 */
	"it would be difficult to wrap that around a finger",	/* 772 rings.c:29 */
	"not a ring",	/* 773 rings.c:31 */
	"you already have a ring on each hand",	/* 774 rings.c:53 */
	"wearing two",	/* 775 rings.c:55 */
	"you are now wearing ",	/* 776 rings.c:77 */
	"%s (%c)",	/* 777 rings.c:78 */
	"no rings",	/* 778 rings.c:94 */
	"you aren't wearing any rings",	/* 779 rings.c:96 */
	"not wearing such a ring",	/* 780 rings.c:110 */
	"was wearing %s(%c)",	/* 781 rings.c:115 */
	"left or right ring? ",	/* 782 rings.c:129 */
	"left hand or right hand? ",	/* 783 rings.c:131 */
	"L or R",	/* 784 rings.c:140 */
	"please type L or R",	/* 785 rings.c:142 */
	"",	/* 786 rings.c:189 */
	"",	/* 787 rings.c:199 */
	"zap with",	/* 788 sticks.c:47 */
	"you can't zap with that!",	/* 789 sticks.c:52 */
	"nothing happens",	/* 790 sticks.c:57 */
	"the corridor glows and then fades",	/* 791 sticks.c:68 */
	"the room is lit",	/* 792 sticks.c:76 */
	" by a shimmering blue light",	/* 793 sticks.c:78 */
	"you are too weak to use it",	/* 794 sticks.c:89 */
	"missle vanishes",	/* 795 sticks.c:192 */
	"the missle vanishes with a puff of smoke",	/* 796 sticks.c:194 */
	"bolt",	/* 797 sticks.c:247 */
	"ice",	/* 798 sticks.c:251 */
	"what a bizarre schtick!",	/* 799 sticks.c:256 */
	"you have a tingling feeling",	/* 800 sticks.c:291 */
	"the %s bounces",	/* 801 sticks.c:360 */
	"the flame bounces off the dragon",	/* 802 sticks.c (full sentence) */
	"the flame bounces",	/* 803 sticks.c (terse) */
	"%s misses",	/* 804 sticks.c:387 */
	"the %s whizzes past the %s",	/* 805 sticks.c:389 */
	"the %s hits",	/* 806 sticks.c:405 */
	"you are hit by the %s",	/* 807 sticks.c:407 */
	"the %s whizzes by you",	/* 808 sticks.c:410 */
	" [%d]",	/* 809 sticks.c:434 */
	" [%d charges]",	/* 810 sticks.c:436 */
	"in a gone room",	/* 811 rooms.c:194 */
	"error in connection tables",	/* 812 passages.c:201 */
	"warning, connectivity problem on this level",	/* 813 passages.c:258 */
	"                       __________",	/* 814 rip.c:18 */
	"                      /          \\",	/* 815 rip.c:19 */
	"                     /    REST    \\",	/* 816 rip.c:20 */
	"                    /      IN      \\",	/* 817 rip.c:21 */
	"                   /     PEACE      \\",	/* 818 rip.c:22 */
	"                  /                  \\",	/* 819 rip.c:23 */
	"                  |                  |",	/* 820 rip.c:24 */
	"                  |                  |",	/* 821 rip.c:25 */
	"                  |   killed by a    |",	/* 822 rip.c:26 */
	"                  |                  |",	/* 823 rip.c:27 */
	"                  |                  |",	/* 824 rip.c:28 */
	"                 *|     *  *  *      | *",	/* 825 rip.c:29 */
	"         ________)/\\\\_//(\\/(/\\)/\\//\\/|_)_______",	/* 826 rip.c:30 */
	"",	/* 827 unused gap */
	"",	/* 828 unused gap */
	"",	/* 829 unused gap */
	"Top Ten Rogueists:",	/* 830 rip.c:98 */
	"Rank   Score   Name",	/* 831 rip.c:99 */
	"%c%2d   %6d   ",	/* 832 rip.c:106 */
	"",	/* 833 unused gap */
	"",	/* 834 unused gap */
	"--Press space for a new game, ESC to exit--",	/* 835 rip.c:119 */
	"%s\n",	/* 836 rip.c:155 */
	"%d Au",	/* 837 rip.c:157 */
	"%d",	/* 838 rip.c:165 */
	"--Press space to continue--",	/* 839 rip.c:168 */
	"                                                               \n",	/* 840 rip.c:188 */
	"  @   @               @   @           @          @@@  @     @  \n",	/* 841 rip.c:189 */
	"  @   @               @@ @@           @           @   @     @  \n",	/* 842 rip.c:190 */
	"  @   @  @@@  @   @   @ @ @  @@@   @@@@  @@@      @  @@@    @  \n",	/* 843 rip.c:191 */
	"   @@@@ @   @ @   @   @   @     @ @   @ @   @     @   @     @  \n",	/* 844 rip.c:192 */
	"      @ @   @ @   @   @   @  @@@@ @   @ @@@@@     @   @     @  \n",	/* 845 rip.c:193 */
	"  @   @ @   @ @  @@   @   @ @   @ @   @ @         @   @  @     \n",	/* 846 rip.c:194 */
	"   @@@   @@@   @@ @   @   @  @@@@  @@@@  @@@     @@@   @@   @  \n",	/* 847 rip.c:195 */
	"                                                               \n",	/* 848 rip.c:196 */
	"     Congratulations, you have made it to the light of day!    \n",	/* 849 rip.c:197 */
	"\nYou have joined the elite ranks of those who have escaped the\n",	/* 850 rip.c:199 */
	"Dungeons of Doom alive.  You journey home and sell all your loot at\n",	/* 851 rip.c:200 */
	"a great profit and are admitted to the fighters guild.\n",	/* 852 rip.c:201 */
	"--Press space to continue--",	/* 853 rip.c:202 */
	"   Worth  Item",	/* 854 rip.c:206 */
	"%c) %5d  %s",	/* 855 rip.c:281 */
	"   %5d  Gold Pieces          ",	/* 856 rip.c:284 */
	"arrow",	/* 857 rip.c:307 */
	"bolt",	/* 858 rip.c:309 */
	"dart",	/* 859 rip.c:311 */
	"starvation",	/* 860 rip.c:313 */
	"God",	/* 861 rip.c:320 */
	"a%s ",	/* 862 rip.c:325 */
	"",	/* 863 unused gap */
	"internal error: illegal player flags\n",	/* 864 save.c:35 */
	"You don't have anything in your pack to identify",	/* 865 wizard.c:23 */
	"identify",	/* 866 wizard.c:28 */
	"You must identify something",	/* 867 wizard.c:29 */
	"type of item: ",	/* 868 wizard.c:86 */
	"which %c do you want? (0-f)",	/* 869 wizard.c:89 */
	"blessing? (+,-,n)",	/* 870 wizard.c:96 */
	"blessing? (+,-,n)",	/* 871 wizard.c:125 */
	"how much?",	/* 872 wizard.c:139 */
	"---More (level map)---",	/* 873 wizard.c:209 */
	"ran out of memory after %d items",	/* 874 list.c:86 */
	"Monochrome display: ",	/* 875 options.c */
	"Message file: ",	/* 876 options.c */
	"Color file: ",	/* 877 options.c */
	"Cannot open %s",	/* 878 options.c */
	"Cannot write %s",	/* 879 options.c */
	"Save game to %s? ",	/* 880 save.c */
	"Restore your last game? ",	/* 881 save.c */
	"Sorry, the saved game is damaged.",	/* 882 save.c */
	"Cannot save to %s",	/* 883 save.c */
	"-- letter: use it, ESC: cancel --",	/* 884 options.c */
	"yes",	/* 885 options.c */
	"no",	/* 886 options.c */
	"please answer Y or N",	/* 887 save.c */
	"-- letter: use it, SPACE: next page, ESC: cancel --",	/* 888 pack.c */
	"'%s' is not a valid item",	/* 889 pack.c */
	"Rogue 5.2 X68000 -- loading...",	/* 890 main.c */
	"just a moment while I dig the dungeon...",	/* 891 io.c */
	"",	/* 892 unused gap */
	"\twizard mode on/off",	/* 893 extern.c */
	"Wide dungeon (96x31, 4x4 rooms): ",	/* 894 options.c */
	"Restart now to apply the mode change? ",	/* 895 options.c */
	"%1$s hit",	/* 896 fight.c (terse hit, full sentence) */
	"%1$s scored an excellent hit on %2$s",	/* 897 fight.c */
	"%1$s hit %2$s",	/* 898 fight.c */
	"%1$s injured %2$s",	/* 899 fight.c */
	"%1$s swung and hit %2$s",	/* 900 fight.c */
	"%1$s missed",	/* 901 fight.c (terse miss, full sentence) */
	"%1$s missed %2$s",	/* 902 fight.c */
	"%1$s swung and missed %2$s",	/* 903 fight.c */
	"%1$s barely missed %2$s",	/* 904 fight.c */
	"%1$s did not hit %2$s",	/* 905 fight.c */
	"The %1$s hits %2$s",	/* 906 fight.c (thrown weapon hit) */
	"You hit %1$s",	/* 907 fight.c (thrown non-weapon hit) */
	"The %1$s misses %2$s",	/* 908 fight.c (thrown weapon miss) */
	"You missed %1$s",	/* 909 fight.c (thrown non-weapon miss) */
	"You have defeated %1$s",	/* 910 fight.c (killed) */
	"Defeated %1$s",	/* 911 fight.c (killed, terse) */
	"killed by%2$s\n%1$s",	/* 912 rip.c (tombstone cause,
				   two lines; %1$s killer, %2$s article
				   " a"/" an"/""; line order is the
				   definition's choice) */
	"REST\nIN\nPEACE",	/* 913 rip.c (tombstone epitaph,
				   up to three centred lines) */
	"",	/* 914 unused gap */
	"",	/* 915 unused gap */
	"",	/* 916 unused gap */
	"%1$s: killed on level %2$d by %3$s.",	/* 917 rip.c (ranking death, monster; %1$s name, %2$d level, %3$s cause) */
	"%1$s: killed on level %2$d by %3$s.",	/* 918 rip.c (ranking death, projectile; %1$s name, %2$d level, %3$s cause) */
	"%1$s: killed on level %2$d by %3$s.",	/* 919 rip.c (ranking death, starvation; %1$s name, %2$d level, %3$s cause) */
	"%1$s: killed on level %2$d by %3$s.",	/* 920 rip.c (ranking death, God/other; %1$s name, %2$d level, %3$s cause) */
	"%1$s: quit on level %2$d.",	/* 921 rip.c (ranking quit; %1$s name, %2$d level) */
	"%1$s: A total winner on level %2$d.",	/* 922 rip.c (ranking winner; %1$s name, %2$d level) */
	"A scroll titled '%2$s'",	/* 923 things.c (scroll unknown sing; %1$d count, %2$s title) */
	"%1$d scrolls titled '%2$s'",	/* 924 things.c (scroll unknown plural) */
	"A scroll of %2$s",	/* 925 things.c (scroll known sing; %2$s name) */
	"%1$d scrolls of %2$s",	/* 926 things.c (scroll known plural) */
	"A scroll called %2$s",	/* 927 things.c (scroll guess sing; %2$s call name) */
	"%1$d scrolls called %2$s",	/* 928 things.c (scroll guess plural) */
	"A%2$s %3$s potion",	/* 929 things.c (potion unknown sing; %2$s article, %3$s colour) */
	"%1$d %3$s potions",	/* 930 things.c (potion unknown plural) */
	"A potion of %2$s(%3$s)",	/* 931 things.c (potion known sing; %2$s name, %3$s colour) */
	"%1$d potions of %2$s(%3$s)",	/* 932 things.c (potion known plural) */
	"A potion called %2$s(%3$s)",	/* 933 things.c (potion guess sing) */
	"%1$d potions called %2$s(%3$s)",	/* 934 things.c (potion guess plural) */
	"A%2$s %3$s",	/* 935 things.c (fruit sing; %2$s article, %3$s fruit) */
	"%1$d %3$ss",	/* 936 things.c (fruit plural) */
	"Some food",	/* 937 things.c (ration sing) */
	"%1$d rations of food",	/* 938 things.c (ration plural) */
	"A%2$s %3$s",	/* 939 things.c (weapon unknown sing; %2$s article, %3$s name) */
	"%1$d %3$ss",	/* 940 things.c (weapon unknown plural) */
	"A%2$s %3$s %4$s",	/* 941 things.c (weapon known sing; %3$s pluses, %4$s name) */
	"%1$d %3$s %4$ss",	/* 942 things.c (weapon known plural) */
	"%2$s",	/* 943 things.c (armor unknown; %2$s name) */
	"%2$s %3$s [%4$s%5$d]",	/* 944 things.c (armor known; %2$s plus, %3$s name, %4$s AC label, %5$d AC) */
	"The Amulet of Yendor",	/* 945 things.c (amulet) */
	"A%2$s %3$s %4$s",	/* 946 things.c (stick unknown; %2$s article, %3$s material, %4$s wand/staff) */
	"A%5$s %4$s called %2$s(%3$s)",	/* 947 things.c (stick guess; %2$s call name, %3$s material, %4$s type, %5$s article) */
	"A%6$s %5$s of %2$s%3$s(%4$s)",	/* 948 things.c (stick known; %2$s name, %3$s charges, %4$s material, %5$s type, %6$s article) */
	"A%2$s %3$s ring",	/* 949 things.c (ring unknown; %2$s article, %3$s stone) */
	"A ring called %2$s(%3$s)",	/* 950 things.c (ring guess; %2$s call name, %3$s stone) */
	"A%2$s ring of %3$s(%4$s)",	/* 951 things.c (ring known; %2$s plus, %3$s name, %4$s stone) */
	"slime",	/* 952 monsters.c (slime name, replaces snake) */
	"The slime divides!",	/* 953 monsters.c (slime split) */
	"Slime instead of snake: ",	/* 954 options.c (slime option) */
	" (%s mode)",	/* 955 rip.c (ranking mode suffix; %s = mode name) */
	"normal",	/* 956 rip.c (ranking mode name) */
	"wide",	/* 957 rip.c (ranking mode name) */
	"slime",	/* 958 rip.c (ranking mode name) */
	"wide+slime",	/* 959 rip.c (ranking mode name) */
	"Pane display (non-wide): ",	/* 960 pane */
	"Name:%s",	/* 961 pane */
	"Lvl:%d",	/* 962 pane */
	"Gld:%d",	/* 963 pane */
	"Hp:%d/%d",	/* 964 pane */
	"Str:%d/%d",	/* 965 pane */
	"Ac:%d",	/* 966 pane */
	"",	/* 967 (unused) */
	"",	/* 968 (unused) */
	"Hngr:%s",	/* 969 pane */
	"Normal",	/* 970 pane */
	"Equipment",	/* 971 pane */
	"",	/* 972 (unused) */
	"",	/* 973 (unused) */
	"",	/* 974 (unused) */
	"",	/* 975 (unused) */
	"",	/* 976 (unused) */
	"",	/* 977 (unused) */
	"",	/* 978 (unused) */
	"",	/* 979 (unused) */
	"",	/* 980 (unused) */
	"Log",	/* 981 pane */
	"[past]",	/* 982 pane */
	"Blind",	/* 983 pane */
	"Confused",	/* 984 pane */
	"Haste",	/* 985 pane */
	"Invisible",	/* 986 pane */
	"Held",	/* 987 pane */
	"",	/* 988 (unused) */
	"Exp:%d/%ld",	/* 989 pane */
	"?:help",	/* 990 pane */
	"L:%s",	/* 991 pane */
	"R:%s",	/* 992 pane */
	"Background image: ",	/* 993 background image */
	"Background file: ",	/* 994 background image file */
};

static const unsigned short mesg_offsets[MESG_COUNT] = {
	0,
	64,
	104,
	152,
	192,
	224,
	328,
	464,
	496,
	536,
	608,
	680,
	712,
	768,
	848,
	936,
	984,
	1040,
	1168,
	1200,
	1248,
	1312,
	1344,
	1400,
	1432,
	1464,
	1504,
	1608,
	1640,
	1704,
	1776,
	1856,
	1888,
	1936,
	1968,
	2008,
	2040,
	2080,
	2112,
	2144,
	2176,
	2208,
	2240,
	2272,
	2304,
	2344,
	2376,
	2432,
	2464,
	2512,
	2568,
	2600,
	2656,
	2760,
	2840,
	2888,
	2920,
	2992,
	3072,
	3104,
	3144,
	3184,
	3264,
	3296,
	3328,
	3360,
	3392,
	3424,
	3456,
	3624,
	3672,
	3752,
	3840,
	3928,
	4016,
	4096,
	4128,
	4160,
	4200,
	4272,
	4304,
	4336,
	4368,
	4400,
	4432,
	4464,
	4496,
	4528,
	4568,
	4608,
	4640,
	4672,
	4720,
	4752,
	4784,
	4832,
	4864,
	4912,
	4952,
	5016,
	5056,
	5096,
	5136,
	5176,
	5216,
	5256,
	5288,
	5320,
	5352,
	5392,
	5432,
	5464,
	5504,
	5560,
	5592,
	5624,
	5664,
	5696,
	5728,
	5760,
	5800,
	5832,
	5872,
	5904,
	5936,
	5976,
	6008,
	6040,
	6072,
	6104,
	6136,
	6192,
	6240,
	6280,
	6312,
	6360,
	6392,
	6440,
	6488,
	6536,
	6584,
	6632,
	6672,
	6728,
	6768,
	6800,
	6840,
	6880,
	6912,
	6960,
	7008,
	7040,
	7096,
	7144,
	7184,
	7232,
	7272,
	7320,
	7360,
	7408,
	7448,
	7488,
	7536,
	7576,
	7624,
	7664,
	7720,
	7760,
	7808,
	7848,
	7896,
	7944,
	7976,
	8024,
	8056,
	8088,
	8128,
	8160,
	8192,
	8232,
	8280,
	8328,
	8368,
	8408,
	8440,
	8488,
	8528,
	8568,
	8608,
	8656,
	8688,
	8720,
	8752,
	8784,
	8824,
	8864,
	8904,
	8952,
	8992,
	9032,
	9064,
	9104,
	9152,
	9200,
	9248,
	9304,
	9368,
	9456,
	9536,
	9600,
	9672,
	9728,
	9784,
	9840,
	9880,
	9944,
	9992,
	10032,
	10072,
	10120,
	10160,
	10208,
	10248,
	10288,
	10328,
	10368,
	10448,
	10504,
	10552,
	10608,
	10656,
	10704,
	10744,
	10776,
	10808,
	10848,
	10880,
	10912,
	10944,
	10976,
	11008,
	11040,
	11072,
	11104,
	11136,
	11168,
	11200,
	11232,
	11264,
	11296,
	11328,
	11360,
	11392,
	11424,
	11464,
	11496,
	11536,
	11576,
	11608,
	11640,
	11672,
	11704,
	11736,
	11768,
	11800,
	11832,
	11864,
	11896,
	11928,
	11960,
	11992,
	12024,
	12056,
	12088,
	12120,
	12152,
	12184,
	12216,
	12248,
	12280,
	12312,
	12344,
	12376,
	12408,
	12440,
	12472,
	12504,
	12536,
	12568,
	12600,
	12632,
	12664,
	12696,
	12728,
	12760,
	12792,
	12824,
	12856,
	12888,
	12920,
	12952,
	12984,
	13016,
	13048,
	13080,
	13112,
	13144,
	13176,
	13208,
	13240,
	13272,
	13304,
	13336,
	13368,
	13400,
	13432,
	13464,
	13496,
	13528,
	13560,
	13592,
	13624,
	13656,
	13688,
	13720,
	13752,
	13784,
	13816,
	13848,
	13880,
	13912,
	13944,
	13976,
	14008,
	14040,
	14072,
	14104,
	14136,
	14168,
	14200,
	14232,
	14264,
	14296,
	14328,
	14360,
	14392,
	14424,
	14456,
	14488,
	14520,
	14552,
	14584,
	14616,
	14648,
	14680,
	14712,
	14744,
	14776,
	14808,
	14840,
	14872,
	14904,
	14936,
	14968,
	15000,
	15032,
	15064,
	15096,
	15128,
	15160,
	15192,
	15224,
	15256,
	15288,
	15320,
	15352,
	15384,
	15416,
	15448,
	15480,
	15512,
	15544,
	15576,
	15608,
	15640,
	15672,
	15704,
	15736,
	15768,
	15800,
	15832,
	15864,
	15896,
	15928,
	15960,
	15992,
	16024,
	16056,
	16088,
	16120,
	16152,
	16184,
	16216,
	16248,
	16280,
	16312,
	16344,
	16376,
	16408,
	16440,
	16472,
	16504,
	16536,
	16568,
	16600,
	16632,
	16664,
	16696,
	16728,
	16760,
	16792,
	16832,
	16864,
	16904,
	16936,
	16968,
	17008,
	17040,
	17072,
	17104,
	17144,
	17184,
	17224,
	17256,
	17288,
	17320,
	17352,
	17384,
	17416,
	17448,
	17496,
	17536,
	17568,
	17608,
	17648,
	17680,
	17720,
	17752,
	17784,
	17816,
	17848,
	17880,
	17912,
	17944,
	17976,
	18008,
	18048,
	18080,
	18112,
	18152,
	18184,
	18216,
	18248,
	18280,
	18320,
	18352,
	18392,
	18424,
	18456,
	18504,
	18536,
	18568,
	18600,
	18632,
	18664,
	18696,
	18728,
	18760,
	18800,
	18832,
	18872,
	18904,
	18936,
	18968,
	19000,
	19032,
	19064,
	19096,
	19128,
	19168,
	19200,
	19232,
	19264,
	19296,
	19328,
	19360,
	19392,
	19424,
	19456,
	19488,
	19520,
	19552,
	19584,
	19624,
	19664,
	19696,
	19736,
	19776,
	19816,
	19856,
	19896,
	19944,
	19992,
	20040,
	20072,
	20104,
	20144,
	20200,
	20232,
	20264,
	20296,
	20328,
	20360,
	20392,
	20432,
	20464,
	20496,
	20552,
	20584,
	20624,
	20672,
	20704,
	20760,
	20816,
	20856,
	20928,
	20984,
	21032,
	21088,
	21136,
	21184,
	21264,
	21296,
	21336,
	21424,
	21488,
	21560,
	21640,
	21672,
	21704,
	21744,
	21824,
	21872,
	21904,
	21944,
	22048,
	22080,
	22112,
	22144,
	22176,
	22248,
	22280,
	22352,
	22384,
	22416,
	22448,
	22480,
	22528,
	22608,
	22712,
	22760,
	22792,
	22824,
	22864,
	22920,
	22976,
	23064,
	23144,
	23216,
	23248,
	23280,
	23376,
	23408,
	23440,
	23488,
	23544,
	23616,
	23688,
	23720,
	23768,
	23800,
	23904,
	23944,
	23992,
	24048,
	24112,
	24144,
	24216,
	24280,
	24312,
	24384,
	24488,
	24544,
	24600,
	24680,
	24792,
	24856,
	24936,
	24992,
	25056,
	25120,
	25168,
	25216,
	25272,
	25424,
	25456,
	25488,
	25520,
	25552,
	25624,
	25656,
	25704,
	25752,
	25800,
	25856,
	25888,
	25920,
	25968,
	26024,
	26064,
	26112,
	26152,
	26192,
	26224,
	26264,
	26296,
	26328,
	26360,
	26408,
	26448,
	26480,
	26512,
	26552,
	26592,
	26624,
	26656,
	26688,
	26752,
	26840,
	26936,
	26984,
	27048,
	27080,
	27184,
	27232,
	27272,
	27304,
	27408,
	27488,
	27576,
	27632,
	27696,
	27776,
	27904,
	27960,
	28024,
	28088,
	28160,
	28264,
	28376,
	28448,
	28520,
	28600,
	28696,
	28736,
	28816,
	28896,
	28944,
	29008,
	29048,
	29104,
	29144,
	29200,
	29256,
	29336,
	29384,
	29448,
	29496,
	29568,
	29608,
	29680,
	29728,
	29776,
	29808,
	29904,
	29952,
	30016,
	30088,
	30152,
	30224,
	30256,
	30288,
	30336,
	30368,
	30424,
	30464,
	30504,
	30584,
	30656,
	30744,
	30776,
	30832,
	30872,
	30912,
	30968,
	31040,
	31072,
	31120,
	31168,
	31200,
	31296,
	31328,
	31360,
	31392,
	31424,
	31456,
	31488,
	31520,
	31584,
	31624,
	31672,
	31704,
	31800,
	31856,
	31960,
	32024,
	32096,
	32160,
	32272,
	32368,
	32496,
	32624,
	32672,
	32752,
	32840,
	32920,
	33008,
	33136,
	33224,
	33312,
	33384,
	33416,
	33496,
	33544,
	33632,
	33704,
	33800,
	33848,
	33960,
	34048,
	34136,
	34256,
	34320,
	34400,
	34480,
	34584,
	34688,
	34784,
	34864,
	34968,
	35032,
	35064,
	35184,
	35224,
	35312,
	35352,
	35408,
	35440,
	35472,
	35544,
	35608,
	35664,
	35720,
	35792,
	35824,
	35880,
	35912,
	35944,
	35976,
	36040,
	36088,
	36176,
	36224,
	36296,
	36368,
	36416,
	36512,
	36544,
	36576,
	36640,
	36712,
	36760,
	36816,
	36864,
	36904,
	36976,
	37016,
	37080,
	37144,
	37176,
	37224,
	37272,
	37344,
	37448,
	37536,
	37624,
	37712,
	37800,
	37896,
	37992,
	38088,
	38184,
	38280,
	38376,
	38472,
	38568,
	38680,
	38712,
	38744,
	38792,
	38848,
	38904,
	38984,
	39016,
	39064,
	39168,
	39200,
	39232,
	39264,
	39336,
	39480,
	39624,
	39768,
	39912,
	40056,
	40200,
	40344,
	40488,
	40632,
	40776,
	40920,
	41072,
	41200,
	41272,
	41320,
	41360,
	41440,
	41472,
	41504,
	41536,
	41576,
	41608,
	41640,
	41712,
	41808,
	41920,
	41952,
	42024,
	42072,
	42144,
	42200,
	42256,
	42296,
	42360,
	42440,
	42504,
	42552,
	42600,
	42664,
	42728,
	42800,
	42872,
	42968,
	43040,
	43136,
	43168,
	43200,
	43264,
	43392,
	43456,
	43520,
	43584,
	43648,
	43712,
	43808,
	43936,
	44000,
	44128,
	44256,
	44384,
	44512,
	44576,
	44704,
	44832,
	44960,
	45088,
	45216,
	45344,
	45472,
	45600,
	45696,
	45792,
	45920,
	46048,
	46112,
	46176,
	46240,
	46336,
	46432,
	46528,
	46624,
	46720,
	46816,
	46944,
	47072,
	47200,
	47328,
	47456,
	47584,
	47712,
	47840,
	47968,
	48096,
	48224,
	48352,
	48480,
	48608,
	48736,
	48864,
	48992,
	49120,
	49248,
	49376,
	49504,
	49632,
	49760,
	49888,
	50016,
	50144,
	50272,
	50400,
	50528,
	50592,
	50656,
	50720,
	50784,
	50848,
	50912,
	50976,
	51040,
	51104,
	51168,
	51232,
	51296,
	51360,
	51424,
	51488,
	51552,
	51616,
	51680,
	51744,
	51808,
	51872,
	51936,
	52000,
	52064,
	52128,
	52192,
	52256,
	52320,
	52384,
	52448,
	52512,
	52576,
	52640,
	52704,
	52768,
	52832,
	52896,
	52960,
	53024,
	53088,
	53152,
	53216,
};

static const unsigned short mesg_caps[MESG_COUNT] = {
	64,
	40,
	48,
	40,
	32,
	104,
	136,
	32,
	40,
	72,
	72,
	32,
	56,
	80,
	88,
	48,
	56,
	128,
	32,
	48,
	64,
	32,
	56,
	32,
	32,
	40,
	104,
	32,
	64,
	72,
	80,
	32,
	48,
	32,
	40,
	32,
	40,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	40,
	32,
	56,
	32,
	48,
	56,
	32,
	56,
	104,
	80,
	48,
	32,
	72,
	80,
	32,
	40,
	40,
	80,
	32,
	32,
	32,
	32,
	32,
	32,
	168,
	48,
	80,
	88,
	88,
	88,
	80,
	32,
	32,
	40,
	72,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	40,
	40,
	32,
	32,
	48,
	32,
	32,
	48,
	32,
	48,
	40,
	64,
	40,
	40,
	40,
	40,
	40,
	40,
	32,
	32,
	32,
	40,
	40,
	32,
	40,
	56,
	32,
	32,
	40,
	32,
	32,
	32,
	40,
	32,
	40,
	32,
	32,
	40,
	32,
	32,
	32,
	32,
	32,
	56,
	48,
	40,
	32,
	48,
	32,
	48,
	48,
	48,
	48,
	48,
	40,
	56,
	40,
	32,
	40,
	40,
	32,
	48,
	48,
	32,
	56,
	48,
	40,
	48,
	40,
	48,
	40,
	48,
	40,
	40,
	48,
	40,
	48,
	40,
	56,
	40,
	48,
	40,
	48,
	48,
	32,
	48,
	32,
	32,
	40,
	32,
	32,
	40,
	48,
	48,
	40,
	40,
	32,
	48,
	40,
	40,
	40,
	48,
	32,
	32,
	32,
	32,
	40,
	40,
	40,
	48,
	40,
	40,
	32,
	40,
	48,
	48,
	48,
	56,
	64,
	88,
	80,
	64,
	72,
	56,
	56,
	56,
	40,
	64,
	48,
	40,
	40,
	48,
	40,
	48,
	40,
	40,
	40,
	40,
	80,
	56,
	48,
	56,
	48,
	48,
	40,
	32,
	32,
	40,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	40,
	32,
	40,
	40,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	40,
	32,
	40,
	32,
	32,
	40,
	32,
	32,
	32,
	40,
	40,
	40,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	48,
	40,
	32,
	40,
	40,
	32,
	40,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	40,
	32,
	32,
	40,
	32,
	32,
	32,
	32,
	40,
	32,
	40,
	32,
	32,
	48,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	40,
	32,
	40,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	40,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	40,
	40,
	32,
	40,
	40,
	40,
	40,
	40,
	48,
	48,
	48,
	32,
	32,
	40,
	56,
	32,
	32,
	32,
	32,
	32,
	32,
	40,
	32,
	32,
	56,
	32,
	40,
	48,
	32,
	56,
	56,
	40,
	72,
	56,
	48,
	56,
	48,
	48,
	80,
	32,
	40,
	88,
	64,
	72,
	80,
	32,
	32,
	40,
	80,
	48,
	32,
	40,
	104,
	32,
	32,
	32,
	32,
	72,
	32,
	72,
	32,
	32,
	32,
	32,
	48,
	80,
	104,
	48,
	32,
	32,
	40,
	56,
	56,
	88,
	80,
	72,
	32,
	32,
	96,
	32,
	32,
	48,
	56,
	72,
	72,
	32,
	48,
	32,
	104,
	40,
	48,
	56,
	64,
	32,
	72,
	64,
	32,
	72,
	104,
	56,
	56,
	80,
	112,
	64,
	80,
	56,
	64,
	64,
	48,
	48,
	56,
	152,
	32,
	32,
	32,
	32,
	72,
	32,
	48,
	48,
	48,
	56,
	32,
	32,
	48,
	56,
	40,
	48,
	40,
	40,
	32,
	40,
	32,
	32,
	32,
	48,
	40,
	32,
	32,
	40,
	40,
	32,
	32,
	32,
	64,
	88,
	96,
	48,
	64,
	32,
	104,
	48,
	40,
	32,
	104,
	80,
	88,
	56,
	64,
	80,
	128,
	56,
	64,
	64,
	72,
	104,
	112,
	72,
	72,
	80,
	96,
	40,
	80,
	80,
	48,
	64,
	40,
	56,
	40,
	56,
	56,
	80,
	48,
	64,
	48,
	72,
	40,
	72,
	48,
	48,
	32,
	96,
	48,
	64,
	72,
	64,
	72,
	32,
	32,
	48,
	32,
	56,
	40,
	40,
	80,
	72,
	88,
	32,
	56,
	40,
	40,
	56,
	72,
	32,
	48,
	48,
	32,
	96,
	32,
	32,
	32,
	32,
	32,
	32,
	32,
	64,
	40,
	48,
	32,
	96,
	56,
	104,
	64,
	72,
	64,
	112,
	96,
	128,
	128,
	48,
	80,
	88,
	80,
	88,
	128,
	88,
	88,
	72,
	32,
	80,
	48,
	88,
	72,
	96,
	48,
	112,
	88,
	88,
	120,
	64,
	80,
	80,
	104,
	104,
	96,
	80,
	104,
	64,
	32,
	120,
	40,
	88,
	40,
	56,
	32,
	32,
	72,
	64,
	56,
	56,
	72,
	32,
	56,
	32,
	32,
	32,
	64,
	48,
	88,
	48,
	72,
	72,
	48,
	96,
	32,
	32,
	64,
	72,
	48,
	56,
	48,
	40,
	72,
	40,
	64,
	64,
	32,
	48,
	48,
	72,
	104,
	88,
	88,
	88,
	88,
	96,
	96,
	96,
	96,
	96,
	96,
	96,
	96,
	112,
	32,
	32,
	48,
	56,
	56,
	80,
	32,
	48,
	104,
	32,
	32,
	32,
	72,
	144,
	144,
	144,
	144,
	144,
	144,
	144,
	144,
	144,
	144,
	144,
	152,
	128,
	72,
	48,
	40,
	80,
	32,
	32,
	32,
	40,
	32,
	32,
	72,
	96,
	112,
	32,
	72,
	48,
	72,
	56,
	56,
	40,
	64,
	80,
	64,
	48,
	48,
	64,
	64,
	72,
	72,
	96,
	72,
	96,
	32,
	32,
	64,
	128,
	64,
	64,
	64,
	64,
	64,
	96,
	128,
	64,
	128,
	128,
	128,
	128,
	64,
	128,
	128,
	128,
	128,
	128,
	128,
	128,
	128,
	96,
	96,
	128,
	128,
	64,
	64,
	64,
	96,
	96,
	96,
	96,
	96,
	96,
	128,
	128,
	128,
	128,
	128,
	128,
	128,
	128,
	128,
	128,
	128,
	128,
	128,
	128,
	128,
	128,
	128,
	128,
	128,
	128,
	128,
	128,
	128,
	128,
	128,
	128,
	128,
	128,
	128,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
	64,
};

static struct mesg_status last_status;
static unsigned char seen[(MESG_COUNT + 7) / 8];

static void mesg_reset_defaults(void)
{
    int i;
    for (i = 0; i < MESG_COUNT; i++)
	strcpy(mesg_pool + mesg_offsets[i], mesg_defaults[i]);
}

void mesg_init(void)
{
    mesg_reset_defaults();
    memset(&last_status, 0, sizeof(last_status));
    last_status.missing = MESG_COUNT;
}

const struct mesg_status *mesg_last_status(void)
{
    return &last_status;
}

/* SIG-EXTRACT-BEGIN (host unit test extracts this section) */
/* positional placeholders.  A definition may write
 * %1$s, %2$d, %2$*1$d etc. to choose the order in which the
 * call site's arguments appear.  Validation compares the type
 * of each argument position against the built-in default:
 * sequential placeholders are numbered in appearance order,
 * positional ones by their number, so an old sequential
 * definition still matches a positional default and vice
 * versa.  Within one definition, mixing positional and
 * sequential placeholders, using one position twice, or
 * naming a position outside 1..16 is rejected (the entry
 * falls back to the built-in default), as is a type mismatch
 * at any position.  a definition may omit arguments
 * the default uses (positional gaps, or trailing sequential
 * ones), so each language can pick the arguments its word
 * order needs -- the tombstone cause (912) is two lines in
 * opposite orders in English and Japanese, and the Japanese
 * line pair does not use the article argument at all.  Star
 * width/precision are arguments too: %2$*1$d takes the width
 * from argument 1.  %% is a literal and may appear anywhere. */
#define MESG_MAXARGS 16

/* Parse fmt into types[] indexed by argument position - 1.
 * Type codes: '*' star width/precision, conversion letter,
 * with long conversions mapped d->D i->I u->U x->y X->Y
 * c->C s->S.  Returns the argument count, or -1 if malformed. */
static int mesg_arg_types(const char *fmt, char *types)
{
    int i, seq = 1, maxarg = 0, positional = 0, sequential = 0;
    unsigned int used = 0;

    for (i = 0; i < MESG_MAXARGS; i++)
	types[i] = 0;
    while (*fmt) {
	int pos = 0, islong = 0, conv, idx, star;
	const char *q;
	int v;

	if (*fmt != '%') {
	    fmt++;
	    continue;
	}
	fmt++;
	if (*fmt == '%') {
	    fmt++;
	    continue;
	}
	/* optional position */
	q = fmt;
	v = 0;
	while (*q >= '0' && *q <= '9') {
	    if (v < 1000)
		v = v * 10 + (*q - '0');
	    q++;
	}
	if (q > fmt && *q == '$') {
	    pos = v;
	    fmt = q + 1;
	    if (pos < 1 || pos > MESG_MAXARGS)
		return -1;
	    positional = 1;
	}
	while (*fmt == '-' || *fmt == '0' || *fmt == '+' || *fmt == ' ')
	    fmt++;
	/* width, then precision; each may be a star argument */
	for (star = 0; star < 2; star++) {
	    if (star == 1) {
		if (*fmt != '.')
		    break;
		fmt++;
	    }
	    if (*fmt == '*') {
		int spos = 0;
		fmt++;
		q = fmt;
		v = 0;
		while (*q >= '0' && *q <= '9') {
		    if (v < 1000)
			v = v * 10 + (*q - '0');
		    q++;
		}
		if (q > fmt && *q == '$') {
		    spos = v;
		    fmt = q + 1;
		    if (spos < 1 || spos > MESG_MAXARGS)
			return -1;
		    positional = 1;
		}
		if (spos) {
		    idx = spos;
		} else {
		    idx = seq++;
		    sequential = 1;
		}
		if (idx > MESG_MAXARGS
		    || ((used & (1u << (idx - 1)))
			&& types[idx - 1] != '*'))
		    return -1;
		used |= 1u << (idx - 1);
		types[idx - 1] = '*';
		if (idx > maxarg)
		    maxarg = idx;
	    } else {
		while (*fmt >= '0' && *fmt <= '9')
		    fmt++;
	    }
	}
	if (*fmt == 'l' || *fmt == 'h') {
	    islong = (*fmt == 'l');
	    fmt++;
	}
	if (*fmt == '\0' || !strchr("diuxXcs", *fmt))
	    return -1;
	conv = (unsigned char)*fmt++;
	if (islong) {
	    conv = (conv == 'd') ? 'D' : (conv == 'i') ? 'I'
		: (conv == 'u') ? 'U' : (conv == 'x') ? 'y'
		: (conv == 'X') ? 'Y' : (conv == 'c') ? 'C' : 'S';
	}
	if (pos) {
	    idx = pos;
	} else {
	    idx = seq++;
	    sequential = 1;
	}
	/* using one position twice is allowed when
	 * the type agrees (named placeholders make this safe
	 * and useful, e.g. %{count}d twice). */
	if (idx > MESG_MAXARGS
	    || ((used & (1u << (idx - 1)))
		&& types[idx - 1] != (char)conv))
	    return -1;
	used |= 1u << (idx - 1);
	types[idx - 1] = (char)conv;
	if (idx > maxarg)
	    maxarg = idx;
    }
    if (positional && sequential)
	return -1;
    /* positional gaps are omitted arguments (the
     * item-name templates 923-951 pass count/article/name
     * arguments that some languages do not print).  The
     * formatter skips a gap argument as one 4-byte slot,
     * which is the size of both int and pointer here. */
    (void)used;
    return maxarg;
}

static int mesg_format_ok(const char *candidate, const char *deflt)
{
    char types_a[MESG_MAXARGS], types_b[MESG_MAXARGS];
    int na = mesg_arg_types(candidate, types_a);
    int nb = mesg_arg_types(deflt, types_b);
    int i;
    if (na < 0 || nb < 0 || na > nb)
	return 0;
    /* every position the candidate uses must exist
     * in the default with the same type; unused positions
     * (types_a[i] == 0) are omitted arguments. */
    for (i = 0; i < na; i++)
	if (types_a[i] && types_a[i] != types_b[i])
	    return 0;
    return 1;
}
/* SIG-EXTRACT-END */

/* Buffered line reader over _dos_read. */
struct mesg_reader {
    int fd;
    int pos;
    int len;
    char buf[512];
};

static int mesg_getc(struct mesg_reader *r)
{
    if (r->pos >= r->len) {
	r->len = _dos_read(r->fd, r->buf, sizeof(r->buf));
	r->pos = 0;
	if (r->len <= 0)
	    return -1;
    }
    return (unsigned char)r->buf[r->pos++];
}

/* Read one line (without the newline).  Returns length, or -1 at
 * end of file.  Overlong lines are truncated and flagged. */
static int mesg_getline(struct mesg_reader *r, char *line, int size,
			int *truncated)
{
    int n = 0, c, any = 0;
    *truncated = 0;
    while ((c = mesg_getc(r)) >= 0) {
	any = 1;
	if (c == '\n')
	    break;
	if (c == '\r')
	    continue;
	if (n < size - 1)
	    line[n++] = (char)c;
	else
	    *truncated = 1;
    }
    if (!any)
	return -1;
    line[n] = '\0';
    return n;
}

static const char *mesg_skip_space(const char *p)
{
    while (*p == ' ' || *p == '\t')
	p++;
    return p;
}

/* Named placeholders, %{name}s / %{count}d and so on,
 * for the ranking sentences (917-922) and the item-name
 * templates (923-951), so a definition file shows what each
 * argument is.  The loader translates a named placeholder to
 * the positional form (%1$s) using the per-message name table
 * below before signature verification, so the pool, the
 * formatter and the built-in defaults stay positional.
 * Definitions written in positional (%1$s) or sequential
 * (%s) form are accepted as well.  Rules: an unknown name, a
 * name used with a conversion type different from the
 * default's argument at that position, or mixing named with
 * positional/sequential placeholders in one definition is
 * rejected (that entry falls back to the built-in default).
 * Using the same name twice is allowed.  Flags/width/
 * precision may sit before or after the {name} part:
 * %-{name}s, %{name}10s and %-10{name}s are all accepted.
 * Star width/precision cannot be named.  Other messages have
 * no name table (yet); named placeholders there are rejected
 * as unknown. */
struct mesg_names {
    short id;
    const char *names[6];
};
static const struct mesg_names mesg_name_table[] = {
	{ 917, { "name", "level", "cause" } },
	{ 918, { "name", "level", "cause" } },
	{ 919, { "name", "level", "cause" } },
	{ 920, { "name", "level", "cause" } },
	{ 921, { "name", "level" } },
	{ 922, { "name", "level" } },
	{ 923, { "count", "title" } },
	{ 924, { "count", "title" } },
	{ 925, { "count", "name" } },
	{ 926, { "count", "name" } },
	{ 927, { "count", "call" } },
	{ 928, { "count", "call" } },
	{ 929, { "count", "article", "color" } },
	{ 930, { "count", "article", "color" } },
	{ 931, { "count", "name", "color" } },
	{ 932, { "count", "name", "color" } },
	{ 933, { "count", "call", "color" } },
	{ 934, { "count", "call", "color" } },
	{ 935, { "count", "article", "fruit" } },
	{ 936, { "count", "article", "fruit" } },
	{ 937, { "count" } },
	{ 938, { "count" } },
	{ 939, { "count", "article", "name" } },
	{ 940, { "count", "article", "name" } },
	{ 941, { "count", "article", "plus", "name" } },
	{ 942, { "count", "article", "plus", "name" } },
	{ 943, { "count", "name" } },
	{ 944, { "count", "plus", "name", "aclabel", "ac" } },
	{ 945, { "count" } },
	{ 946, { "count", "article", "material", "type" } },
	{ 947, { "count", "call", "material", "type", "article" } },
	{ 948, { "count", "name", "charges", "material", "type", "article" } },
	{ 949, { "count", "article", "stone" } },
	{ 950, { "count", "call", "stone" } },
	{ 951, { "count", "plus", "name", "stone" } },
};

static const struct mesg_names *mesg_find_names(long id)
{
    unsigned int i;
    for (i = 0; i < sizeof(mesg_name_table) / sizeof(mesg_name_table[0]); i++)
	if (mesg_name_table[i].id == id)
	    return &mesg_name_table[i];
    return NULL;
}

/* Translate named placeholders in value[] in place.
 * Returns 0 on success (including "no named placeholders"),
 * -1 if a named placeholder is malformed, unknown, or mixed
 * with positional/sequential placeholders. */
static int mesg_translate_named(long id, char *value)
{
    char out[256];
    const char *p = value;
    char *o = out;
    int named = 0, other = 0;

    while (*p) {
	const char *q, *name, *spec;
	char flags[16];
	int fl = 0, pos = 0, i;
	const struct mesg_names *tab;

	if (*p != '%') {
	    if (o < out + sizeof(out) - 1)
		*o++ = *p;
	    p++;
	    continue;
	}
	if (p[1] == '%') {
	    if (o < out + sizeof(out) - 2) {
		*o++ = '%';
		*o++ = '%';
	    }
	    p += 2;
	    continue;
	}
	/* scan one placeholder up to its conversion letter,
	 * capturing a {name} part if present and remembering
	 * the flag/width/precision text around it */
	spec = p + 1;
	q = spec;
	name = NULL;
	while (*q && !strchr("diuxXcs", *q)) {
	    if (*q == '{' && !name) {
		name = q + 1;
		q = name;
		while (*q && *q != '}')
		    q++;
		if (*q != '}' || q == name)
		    return -1;
		q++;
		continue;
	    }
	    if (*q == '{')
		return -1;
	    if (fl >= (int)sizeof(flags) - 1)
		return -1;
	    flags[fl++] = *q;
	    q++;
	}
	flags[fl] = '\0';
	if (!*q)
	    return -1;
	if (name && (strchr(flags, '$') || strchr(flags, '*')))
	    return -1;
	if (name) {
	    int nlen = (int)(strchr(name, '}') - name);
	    named = 1;
	    tab = mesg_find_names(id);
	    if (!tab)
		return -1;
	    for (i = 0; i < 6 && tab->names[i]; i++)
		if ((int)strlen(tab->names[i]) == nlen
		    && strncmp(tab->names[i], name, nlen) == 0)
		    pos = i + 1;
	    if (!pos)
		return -1;
	    if (o < out + sizeof(out) - 24) {
		*o++ = '%';
		*o++ = (char)('0' + pos);
		*o++ = '$';
		strcpy(o, flags);
		o += fl;
		*o++ = *q++;
	    } else
		return -1;
	    p = q;
	} else {
	    other = 1;
	    /* copy the placeholder through verbatim */
	    if (o < out + sizeof(out) - 24) {
		while (p <= q)
		    *o++ = *p++;
	    } else
		return -1;
	}
    }
    *o = '\0';
    if (named && other)
	return -1;
    if (named)
	strcpy(value, out);
    return 0;
}

/* Parse and apply one definition line.  Returns 1 if the line was a
 * definition (accepted or not), 0 for blank/comment/section lines. */
static int mesg_apply_line(char *line, int truncated)
{
    const char *p = mesg_skip_space(line);
    long id = 0;
    int idx, n = 0, bad = 0;
    char value[256];

    if (*p == '\0' || *p == '#' || *p == '[')
	return 0;
    if (*p < '0' || *p > '9') {
	last_status.rejected++;
	return 1;
    }
    while (*p >= '0' && *p <= '9') {
	if (id < 1000000L)
	    id = id * 10 + (*p - '0');
	p++;
    }
    p = mesg_skip_space(p);
    if (*p != '=') {
	last_status.rejected++;
	return 1;
    }
    p = mesg_skip_space(p + 1);
    if (*p != '"') {
	last_status.rejected++;
	return 1;
    }
    p++;
    while (*p && *p != '"') {
	int c = (unsigned char)*p++;
	if (c == '\\') {
	    if (*p == 'n') { c = '\n'; p++; }
	    else if (*p == 't') { c = '\t'; p++; }
	    else if (*p == 'r') { c = '\r'; p++; }
	    else if (*p == '\\') { c = '\\'; p++; }
	    else if (*p == '"') { c = '"'; p++; }
	    else bad = 1;
	}
	if (n < (int)sizeof(value) - 1)
	    value[n++] = (char)c;
	else
	    bad = 1;
    }
    if (*p != '"')
	bad = 1;
    else {
	p = mesg_skip_space(p + 1);
	if (*p != '\0' && *p != '#')
	    bad = 1;
    }
    value[n] = '\0';
    if (truncated)
	bad = 1;

    if (id < 1 || id > MESG_COUNT) {
	last_status.unknown++;
	return 1;
    }
    idx = (int)id - 1;
    if (seen[idx >> 3] & (1 << (idx & 7)))
	last_status.duplicate++;
    seen[idx >> 3] |= 1 << (idx & 7);

    if (mesg_translate_named(id, value) < 0)
	bad = 1;
    if (bad || n >= mesg_caps[idx]
	|| !mesg_format_ok(value, mesg_defaults[idx])) {
	/* Keep (or restore) the built-in default for this entry. */
	strcpy(mesg_pool + mesg_offsets[idx], mesg_defaults[idx]);
	last_status.rejected++;
	return 1;
    }
    strcpy(mesg_pool + mesg_offsets[idx], value);
    last_status.applied++;
    return 1;
}

int mesg_load(const char *path)
{
    struct mesg_reader r;
    char line[512];
    int truncated, i, defined = 0;

    memset(&last_status, 0, sizeof(last_status));
    r.fd = _dos_open(path, 0);	/* 0 = read */
    if (r.fd < 0) {
	last_status.missing = MESG_COUNT;
	return -1;
    }
    r.pos = r.len = 0;
    memset(seen, 0, sizeof(seen));
    mesg_reset_defaults();
    while (mesg_getline(&r, line, sizeof(line), &truncated) >= 0)
	mesg_apply_line(line, truncated);
    _dos_close(r.fd);
    for (i = 0; i < MESG_COUNT; i++)
	if (seen[i >> 3] & (1 << (i & 7)))
	    defined++;
    last_status.missing = MESG_COUNT - defined;
    return 0;
}
