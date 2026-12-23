/* Copyright (c) 2026 YagenNankoz
 * BSD 3-clause; see LICENSE. */
/* mesg.h - externalised message definitions.
 *
 * A definition file holds sections with numbered
 * definitions,  id = "string".  Numbers are stable; a Japanese
 * definition file shares the same numbers.  Every message lives in a
 * fixed-capacity slot of mesg_pool, so MESG(id) is a constant address
 * (usable in static table initialisers) and reloading a definition
 * file updates the contents in place without invalidating pointers
 * the game already holds (monster/item name tables, potion colours,
 * wand/staff type strings, ...).
 */
#ifndef MESG_H
#define MESG_H

extern char mesg_pool[];

#define MESG(id) (mesg_pool + MESG_OFF_##id)

#define MESG_OFF_1 0
#define MESG_OFF_2 64
#define MESG_OFF_3 104
#define MESG_OFF_4 152
#define MESG_OFF_5 192
#define MESG_OFF_6 224
#define MESG_OFF_7 328
#define MESG_OFF_8 464
#define MESG_OFF_9 496
#define MESG_OFF_10 536
#define MESG_OFF_11 608
#define MESG_OFF_12 680
#define MESG_OFF_13 712
#define MESG_OFF_14 768
#define MESG_OFF_15 848
#define MESG_OFF_16 936
#define MESG_OFF_17 984
#define MESG_OFF_18 1040
#define MESG_OFF_19 1168
#define MESG_OFF_20 1200
#define MESG_OFF_21 1248
#define MESG_OFF_22 1312
#define MESG_OFF_23 1344
#define MESG_OFF_24 1400
#define MESG_OFF_25 1432
#define MESG_OFF_26 1464
#define MESG_OFF_27 1504
#define MESG_OFF_28 1608
#define MESG_OFF_29 1640
#define MESG_OFF_30 1704
#define MESG_OFF_31 1776
#define MESG_OFF_32 1856
#define MESG_OFF_33 1888
#define MESG_OFF_34 1936
#define MESG_OFF_35 1968
#define MESG_OFF_36 2008
#define MESG_OFF_37 2040
#define MESG_OFF_38 2080
#define MESG_OFF_39 2112
#define MESG_OFF_40 2144
#define MESG_OFF_41 2176
#define MESG_OFF_42 2208
#define MESG_OFF_43 2240
#define MESG_OFF_44 2272
#define MESG_OFF_45 2304
#define MESG_OFF_46 2344
#define MESG_OFF_47 2376
#define MESG_OFF_48 2432
#define MESG_OFF_49 2464
#define MESG_OFF_50 2512
#define MESG_OFF_51 2568
#define MESG_OFF_52 2600
#define MESG_OFF_53 2656
#define MESG_OFF_54 2760
#define MESG_OFF_55 2840
#define MESG_OFF_56 2888
#define MESG_OFF_57 2920
#define MESG_OFF_58 2992
#define MESG_OFF_59 3072
#define MESG_OFF_60 3104
#define MESG_OFF_61 3144
#define MESG_OFF_62 3184
#define MESG_OFF_63 3264
#define MESG_OFF_64 3296
#define MESG_OFF_65 3328
#define MESG_OFF_66 3360
#define MESG_OFF_67 3392
#define MESG_OFF_68 3424
#define MESG_OFF_69 3456
#define MESG_OFF_70 3624
#define MESG_OFF_71 3672
#define MESG_OFF_72 3752
#define MESG_OFF_73 3840
#define MESG_OFF_74 3928
#define MESG_OFF_75 4016
#define MESG_OFF_76 4096
#define MESG_OFF_77 4128
#define MESG_OFF_78 4160
#define MESG_OFF_79 4200
#define MESG_OFF_80 4272
#define MESG_OFF_81 4304
#define MESG_OFF_82 4336
#define MESG_OFF_83 4368
#define MESG_OFF_84 4400
#define MESG_OFF_85 4432
#define MESG_OFF_86 4464
#define MESG_OFF_87 4496
#define MESG_OFF_88 4528
#define MESG_OFF_89 4568
#define MESG_OFF_90 4608
#define MESG_OFF_91 4640
#define MESG_OFF_92 4672
#define MESG_OFF_93 4720
#define MESG_OFF_94 4752
#define MESG_OFF_95 4784
#define MESG_OFF_96 4832
#define MESG_OFF_97 4864
#define MESG_OFF_98 4912
#define MESG_OFF_99 4952
#define MESG_OFF_100 5016
#define MESG_OFF_101 5056
#define MESG_OFF_102 5096
#define MESG_OFF_103 5136
#define MESG_OFF_104 5176
#define MESG_OFF_105 5216
#define MESG_OFF_106 5256
#define MESG_OFF_107 5288
#define MESG_OFF_108 5320
#define MESG_OFF_109 5352
#define MESG_OFF_110 5392
#define MESG_OFF_111 5432
#define MESG_OFF_112 5464
#define MESG_OFF_113 5504
#define MESG_OFF_114 5560
#define MESG_OFF_115 5592
#define MESG_OFF_116 5624
#define MESG_OFF_117 5664
#define MESG_OFF_118 5696
#define MESG_OFF_119 5728
#define MESG_OFF_120 5760
#define MESG_OFF_121 5800
#define MESG_OFF_122 5832
#define MESG_OFF_123 5872
#define MESG_OFF_124 5904
#define MESG_OFF_125 5936
#define MESG_OFF_126 5976
#define MESG_OFF_127 6008
#define MESG_OFF_128 6040
#define MESG_OFF_129 6072
#define MESG_OFF_130 6104
#define MESG_OFF_131 6136
#define MESG_OFF_132 6192
#define MESG_OFF_133 6240
#define MESG_OFF_134 6280
#define MESG_OFF_135 6312
#define MESG_OFF_136 6360
#define MESG_OFF_137 6392
#define MESG_OFF_138 6440
#define MESG_OFF_139 6488
#define MESG_OFF_140 6536
#define MESG_OFF_141 6584
#define MESG_OFF_142 6632
#define MESG_OFF_143 6672
#define MESG_OFF_144 6728
#define MESG_OFF_145 6768
#define MESG_OFF_146 6800
#define MESG_OFF_147 6840
#define MESG_OFF_148 6880
#define MESG_OFF_149 6912
#define MESG_OFF_150 6960
#define MESG_OFF_151 7008
#define MESG_OFF_152 7040
#define MESG_OFF_153 7096
#define MESG_OFF_154 7144
#define MESG_OFF_155 7184
#define MESG_OFF_156 7232
#define MESG_OFF_157 7272
#define MESG_OFF_158 7320
#define MESG_OFF_159 7360
#define MESG_OFF_160 7408
#define MESG_OFF_161 7448
#define MESG_OFF_162 7488
#define MESG_OFF_163 7536
#define MESG_OFF_164 7576
#define MESG_OFF_165 7624
#define MESG_OFF_166 7664
#define MESG_OFF_167 7720
#define MESG_OFF_168 7760
#define MESG_OFF_169 7808
#define MESG_OFF_170 7848
#define MESG_OFF_171 7896
#define MESG_OFF_172 7944
#define MESG_OFF_173 7976
#define MESG_OFF_174 8024
#define MESG_OFF_175 8056
#define MESG_OFF_176 8088
#define MESG_OFF_177 8128
#define MESG_OFF_178 8160
#define MESG_OFF_179 8192
#define MESG_OFF_180 8232
#define MESG_OFF_181 8280
#define MESG_OFF_182 8328
#define MESG_OFF_183 8368
#define MESG_OFF_184 8408
#define MESG_OFF_185 8440
#define MESG_OFF_186 8488
#define MESG_OFF_187 8528
#define MESG_OFF_188 8568
#define MESG_OFF_189 8608
#define MESG_OFF_190 8656
#define MESG_OFF_191 8688
#define MESG_OFF_192 8720
#define MESG_OFF_193 8752
#define MESG_OFF_194 8784
#define MESG_OFF_195 8824
#define MESG_OFF_196 8864
#define MESG_OFF_197 8904
#define MESG_OFF_198 8952
#define MESG_OFF_199 8992
#define MESG_OFF_200 9032
#define MESG_OFF_201 9064
#define MESG_OFF_202 9104
#define MESG_OFF_203 9152
#define MESG_OFF_204 9200
#define MESG_OFF_205 9248
#define MESG_OFF_206 9304
#define MESG_OFF_207 9368
#define MESG_OFF_208 9456
#define MESG_OFF_209 9536
#define MESG_OFF_210 9600
#define MESG_OFF_211 9672
#define MESG_OFF_212 9728
#define MESG_OFF_213 9784
#define MESG_OFF_214 9840
#define MESG_OFF_215 9880
#define MESG_OFF_216 9944
#define MESG_OFF_217 9992
#define MESG_OFF_218 10032
#define MESG_OFF_219 10072
#define MESG_OFF_220 10120
#define MESG_OFF_221 10160
#define MESG_OFF_222 10208
#define MESG_OFF_223 10248
#define MESG_OFF_224 10288
#define MESG_OFF_225 10328
#define MESG_OFF_226 10368
#define MESG_OFF_227 10448
#define MESG_OFF_228 10504
#define MESG_OFF_229 10552
#define MESG_OFF_230 10608
#define MESG_OFF_231 10656
#define MESG_OFF_232 10704
#define MESG_OFF_233 10744
#define MESG_OFF_234 10776
#define MESG_OFF_235 10808
#define MESG_OFF_236 10848
#define MESG_OFF_237 10880
#define MESG_OFF_238 10912
#define MESG_OFF_239 10944
#define MESG_OFF_240 10976
#define MESG_OFF_241 11008
#define MESG_OFF_242 11040
#define MESG_OFF_243 11072
#define MESG_OFF_244 11104
#define MESG_OFF_245 11136
#define MESG_OFF_246 11168
#define MESG_OFF_247 11200
#define MESG_OFF_248 11232
#define MESG_OFF_249 11264
#define MESG_OFF_250 11296
#define MESG_OFF_251 11328
#define MESG_OFF_252 11360
#define MESG_OFF_253 11392
#define MESG_OFF_254 11424
#define MESG_OFF_255 11464
#define MESG_OFF_256 11496
#define MESG_OFF_257 11536
#define MESG_OFF_258 11576
#define MESG_OFF_259 11608
#define MESG_OFF_260 11640
#define MESG_OFF_261 11672
#define MESG_OFF_262 11704
#define MESG_OFF_263 11736
#define MESG_OFF_264 11768
#define MESG_OFF_265 11800
#define MESG_OFF_266 11832
#define MESG_OFF_267 11864
#define MESG_OFF_268 11896
#define MESG_OFF_269 11928
#define MESG_OFF_270 11960
#define MESG_OFF_271 11992
#define MESG_OFF_272 12024
#define MESG_OFF_273 12056
#define MESG_OFF_274 12088
#define MESG_OFF_275 12120
#define MESG_OFF_276 12152
#define MESG_OFF_277 12184
#define MESG_OFF_278 12216
#define MESG_OFF_279 12248
#define MESG_OFF_280 12280
#define MESG_OFF_281 12312
#define MESG_OFF_282 12344
#define MESG_OFF_283 12376
#define MESG_OFF_284 12408
#define MESG_OFF_285 12440
#define MESG_OFF_286 12472
#define MESG_OFF_287 12504
#define MESG_OFF_288 12536
#define MESG_OFF_289 12568
#define MESG_OFF_290 12600
#define MESG_OFF_291 12632
#define MESG_OFF_292 12664
#define MESG_OFF_293 12696
#define MESG_OFF_294 12728
#define MESG_OFF_295 12760
#define MESG_OFF_296 12792
#define MESG_OFF_297 12824
#define MESG_OFF_298 12856
#define MESG_OFF_299 12888
#define MESG_OFF_300 12920
#define MESG_OFF_301 12952
#define MESG_OFF_302 12984
#define MESG_OFF_303 13016
#define MESG_OFF_304 13048
#define MESG_OFF_305 13080
#define MESG_OFF_306 13112
#define MESG_OFF_307 13144
#define MESG_OFF_308 13176
#define MESG_OFF_309 13208
#define MESG_OFF_310 13240
#define MESG_OFF_311 13272
#define MESG_OFF_312 13304
#define MESG_OFF_313 13336
#define MESG_OFF_314 13368
#define MESG_OFF_315 13400
#define MESG_OFF_316 13432
#define MESG_OFF_317 13464
#define MESG_OFF_318 13496
#define MESG_OFF_319 13528
#define MESG_OFF_320 13560
#define MESG_OFF_321 13592
#define MESG_OFF_322 13624
#define MESG_OFF_323 13656
#define MESG_OFF_324 13688
#define MESG_OFF_325 13720
#define MESG_OFF_326 13752
#define MESG_OFF_327 13784
#define MESG_OFF_328 13816
#define MESG_OFF_329 13848
#define MESG_OFF_330 13880
#define MESG_OFF_331 13912
#define MESG_OFF_332 13944
#define MESG_OFF_333 13976
#define MESG_OFF_334 14008
#define MESG_OFF_335 14040
#define MESG_OFF_336 14072
#define MESG_OFF_337 14104
#define MESG_OFF_338 14136
#define MESG_OFF_339 14168
#define MESG_OFF_340 14200
#define MESG_OFF_341 14232
#define MESG_OFF_342 14264
#define MESG_OFF_343 14296
#define MESG_OFF_344 14328
#define MESG_OFF_345 14360
#define MESG_OFF_346 14392
#define MESG_OFF_347 14424
#define MESG_OFF_348 14456
#define MESG_OFF_349 14488
#define MESG_OFF_350 14520
#define MESG_OFF_351 14552
#define MESG_OFF_352 14584
#define MESG_OFF_353 14616
#define MESG_OFF_354 14648
#define MESG_OFF_355 14680
#define MESG_OFF_356 14712
#define MESG_OFF_357 14744
#define MESG_OFF_358 14776
#define MESG_OFF_359 14808
#define MESG_OFF_360 14840
#define MESG_OFF_361 14872
#define MESG_OFF_362 14904
#define MESG_OFF_363 14936
#define MESG_OFF_364 14968
#define MESG_OFF_365 15000
#define MESG_OFF_366 15032
#define MESG_OFF_367 15064
#define MESG_OFF_368 15096
#define MESG_OFF_369 15128
#define MESG_OFF_370 15160
#define MESG_OFF_371 15192
#define MESG_OFF_372 15224
#define MESG_OFF_373 15256
#define MESG_OFF_374 15288
#define MESG_OFF_375 15320
#define MESG_OFF_376 15352
#define MESG_OFF_377 15384
#define MESG_OFF_378 15416
#define MESG_OFF_379 15448
#define MESG_OFF_380 15480
#define MESG_OFF_381 15512
#define MESG_OFF_382 15544
#define MESG_OFF_383 15576
#define MESG_OFF_384 15608
#define MESG_OFF_385 15640
#define MESG_OFF_386 15672
#define MESG_OFF_387 15704
#define MESG_OFF_388 15736
#define MESG_OFF_389 15768
#define MESG_OFF_390 15800
#define MESG_OFF_391 15832
#define MESG_OFF_392 15864
#define MESG_OFF_393 15896
#define MESG_OFF_394 15928
#define MESG_OFF_395 15960
#define MESG_OFF_396 15992
#define MESG_OFF_397 16024
#define MESG_OFF_398 16056
#define MESG_OFF_399 16088
#define MESG_OFF_400 16120
#define MESG_OFF_401 16152
#define MESG_OFF_402 16184
#define MESG_OFF_403 16216
#define MESG_OFF_404 16248
#define MESG_OFF_405 16280
#define MESG_OFF_406 16312
#define MESG_OFF_407 16344
#define MESG_OFF_408 16376
#define MESG_OFF_409 16408
#define MESG_OFF_410 16440
#define MESG_OFF_411 16472
#define MESG_OFF_412 16504
#define MESG_OFF_413 16536
#define MESG_OFF_414 16568
#define MESG_OFF_415 16600
#define MESG_OFF_416 16632
#define MESG_OFF_417 16664
#define MESG_OFF_418 16696
#define MESG_OFF_419 16728
#define MESG_OFF_420 16760
#define MESG_OFF_421 16792
#define MESG_OFF_422 16832
#define MESG_OFF_423 16864
#define MESG_OFF_424 16904
#define MESG_OFF_425 16936
#define MESG_OFF_426 16968
#define MESG_OFF_427 17008
#define MESG_OFF_428 17040
#define MESG_OFF_429 17072
#define MESG_OFF_430 17104
#define MESG_OFF_431 17144
#define MESG_OFF_432 17184
#define MESG_OFF_433 17224
#define MESG_OFF_434 17256
#define MESG_OFF_435 17288
#define MESG_OFF_436 17320
#define MESG_OFF_437 17352
#define MESG_OFF_438 17384
#define MESG_OFF_439 17416
#define MESG_OFF_440 17448
#define MESG_OFF_441 17496
#define MESG_OFF_442 17536
#define MESG_OFF_443 17568
#define MESG_OFF_444 17608
#define MESG_OFF_445 17648
#define MESG_OFF_446 17680
#define MESG_OFF_447 17720
#define MESG_OFF_448 17752
#define MESG_OFF_449 17784
#define MESG_OFF_450 17816
#define MESG_OFF_451 17848
#define MESG_OFF_452 17880
#define MESG_OFF_453 17912
#define MESG_OFF_454 17944
#define MESG_OFF_455 17976
#define MESG_OFF_456 18008
#define MESG_OFF_457 18048
#define MESG_OFF_458 18080
#define MESG_OFF_459 18112
#define MESG_OFF_460 18152
#define MESG_OFF_461 18184
#define MESG_OFF_462 18216
#define MESG_OFF_463 18248
#define MESG_OFF_464 18280
#define MESG_OFF_465 18320
#define MESG_OFF_466 18352
#define MESG_OFF_467 18392
#define MESG_OFF_468 18424
#define MESG_OFF_469 18456
#define MESG_OFF_470 18504
#define MESG_OFF_471 18536
#define MESG_OFF_472 18568
#define MESG_OFF_473 18600
#define MESG_OFF_474 18632
#define MESG_OFF_475 18664
#define MESG_OFF_476 18696
#define MESG_OFF_477 18728
#define MESG_OFF_478 18760
#define MESG_OFF_479 18800
#define MESG_OFF_480 18832
#define MESG_OFF_481 18872
#define MESG_OFF_482 18904
#define MESG_OFF_483 18936
#define MESG_OFF_484 18968
#define MESG_OFF_485 19000
#define MESG_OFF_486 19032
#define MESG_OFF_487 19064
#define MESG_OFF_488 19096
#define MESG_OFF_489 19128
#define MESG_OFF_490 19168
#define MESG_OFF_491 19200
#define MESG_OFF_492 19232
#define MESG_OFF_493 19264
#define MESG_OFF_494 19296
#define MESG_OFF_495 19328
#define MESG_OFF_496 19360
#define MESG_OFF_497 19392
#define MESG_OFF_498 19424
#define MESG_OFF_499 19456
#define MESG_OFF_500 19488
#define MESG_OFF_501 19520
#define MESG_OFF_502 19552
#define MESG_OFF_503 19584
#define MESG_OFF_504 19624
#define MESG_OFF_505 19664
#define MESG_OFF_506 19696
#define MESG_OFF_507 19736
#define MESG_OFF_508 19776
#define MESG_OFF_509 19816
#define MESG_OFF_510 19856
#define MESG_OFF_511 19896
#define MESG_OFF_512 19944
#define MESG_OFF_513 19992
#define MESG_OFF_514 20040
#define MESG_OFF_515 20072
#define MESG_OFF_516 20104
#define MESG_OFF_517 20144
#define MESG_OFF_518 20200
#define MESG_OFF_519 20232
#define MESG_OFF_520 20264
#define MESG_OFF_521 20296
#define MESG_OFF_522 20328
#define MESG_OFF_523 20360
#define MESG_OFF_524 20392
#define MESG_OFF_525 20432
#define MESG_OFF_526 20464
#define MESG_OFF_527 20496
#define MESG_OFF_528 20552
#define MESG_OFF_529 20584
#define MESG_OFF_530 20624
#define MESG_OFF_531 20672
#define MESG_OFF_532 20704
#define MESG_OFF_533 20760
#define MESG_OFF_534 20816
#define MESG_OFF_535 20856
#define MESG_OFF_536 20928
#define MESG_OFF_537 20984
#define MESG_OFF_538 21032
#define MESG_OFF_539 21088
#define MESG_OFF_540 21136
#define MESG_OFF_541 21184
#define MESG_OFF_542 21264
#define MESG_OFF_543 21296
#define MESG_OFF_544 21336
#define MESG_OFF_545 21424
#define MESG_OFF_546 21488
#define MESG_OFF_547 21560
#define MESG_OFF_548 21640
#define MESG_OFF_549 21672
#define MESG_OFF_550 21704
#define MESG_OFF_551 21744
#define MESG_OFF_552 21824
#define MESG_OFF_553 21872
#define MESG_OFF_554 21904
#define MESG_OFF_555 21944
#define MESG_OFF_556 22048
#define MESG_OFF_557 22080
#define MESG_OFF_558 22112
#define MESG_OFF_559 22144
#define MESG_OFF_560 22176
#define MESG_OFF_561 22248
#define MESG_OFF_562 22280
#define MESG_OFF_563 22352
#define MESG_OFF_564 22384
#define MESG_OFF_565 22416
#define MESG_OFF_566 22448
#define MESG_OFF_567 22480
#define MESG_OFF_568 22528
#define MESG_OFF_569 22608
#define MESG_OFF_570 22712
#define MESG_OFF_571 22760
#define MESG_OFF_572 22792
#define MESG_OFF_573 22824
#define MESG_OFF_574 22864
#define MESG_OFF_575 22920
#define MESG_OFF_576 22976
#define MESG_OFF_577 23064
#define MESG_OFF_578 23144
#define MESG_OFF_579 23216
#define MESG_OFF_580 23248
#define MESG_OFF_581 23280
#define MESG_OFF_582 23376
#define MESG_OFF_583 23408
#define MESG_OFF_584 23440
#define MESG_OFF_585 23488
#define MESG_OFF_586 23544
#define MESG_OFF_587 23616
#define MESG_OFF_588 23688
#define MESG_OFF_589 23720
#define MESG_OFF_590 23768
#define MESG_OFF_591 23800
#define MESG_OFF_592 23904
#define MESG_OFF_593 23944
#define MESG_OFF_594 23992
#define MESG_OFF_595 24048
#define MESG_OFF_596 24112
#define MESG_OFF_597 24144
#define MESG_OFF_598 24216
#define MESG_OFF_599 24280
#define MESG_OFF_600 24312
#define MESG_OFF_601 24384
#define MESG_OFF_602 24488
#define MESG_OFF_603 24544
#define MESG_OFF_604 24600
#define MESG_OFF_605 24680
#define MESG_OFF_606 24792
#define MESG_OFF_607 24856
#define MESG_OFF_608 24936
#define MESG_OFF_609 24992
#define MESG_OFF_610 25056
#define MESG_OFF_611 25120
#define MESG_OFF_612 25168
#define MESG_OFF_613 25216
#define MESG_OFF_614 25272
#define MESG_OFF_615 25424
#define MESG_OFF_616 25456
#define MESG_OFF_617 25488
#define MESG_OFF_618 25520
#define MESG_OFF_619 25552
#define MESG_OFF_620 25624
#define MESG_OFF_621 25656
#define MESG_OFF_622 25704
#define MESG_OFF_623 25752
#define MESG_OFF_624 25800
#define MESG_OFF_625 25856
#define MESG_OFF_626 25888
#define MESG_OFF_627 25920
#define MESG_OFF_628 25968
#define MESG_OFF_629 26024
#define MESG_OFF_630 26064
#define MESG_OFF_631 26112
#define MESG_OFF_632 26152
#define MESG_OFF_633 26192
#define MESG_OFF_634 26224
#define MESG_OFF_635 26264
#define MESG_OFF_636 26296
#define MESG_OFF_637 26328
#define MESG_OFF_638 26360
#define MESG_OFF_639 26408
#define MESG_OFF_640 26448
#define MESG_OFF_641 26480
#define MESG_OFF_642 26512
#define MESG_OFF_643 26552
#define MESG_OFF_644 26592
#define MESG_OFF_645 26624
#define MESG_OFF_646 26656
#define MESG_OFF_647 26688
#define MESG_OFF_648 26752
#define MESG_OFF_649 26840
#define MESG_OFF_650 26936
#define MESG_OFF_651 26984
#define MESG_OFF_652 27048
#define MESG_OFF_653 27080
#define MESG_OFF_654 27184
#define MESG_OFF_655 27232
#define MESG_OFF_656 27272
#define MESG_OFF_657 27304
#define MESG_OFF_658 27408
#define MESG_OFF_659 27488
#define MESG_OFF_660 27576
#define MESG_OFF_661 27632
#define MESG_OFF_662 27696
#define MESG_OFF_663 27776
#define MESG_OFF_664 27904
#define MESG_OFF_665 27960
#define MESG_OFF_666 28024
#define MESG_OFF_667 28088
#define MESG_OFF_668 28160
#define MESG_OFF_669 28264
#define MESG_OFF_670 28376
#define MESG_OFF_671 28448
#define MESG_OFF_672 28520
#define MESG_OFF_673 28600
#define MESG_OFF_674 28696
#define MESG_OFF_675 28736
#define MESG_OFF_676 28816
#define MESG_OFF_677 28896
#define MESG_OFF_678 28944
#define MESG_OFF_679 29008
#define MESG_OFF_680 29048
#define MESG_OFF_681 29104
#define MESG_OFF_682 29144
#define MESG_OFF_683 29200
#define MESG_OFF_684 29256
#define MESG_OFF_685 29336
#define MESG_OFF_686 29384
#define MESG_OFF_687 29448
#define MESG_OFF_688 29496
#define MESG_OFF_689 29568
#define MESG_OFF_690 29608
#define MESG_OFF_691 29680
#define MESG_OFF_692 29728
#define MESG_OFF_693 29776
#define MESG_OFF_694 29808
#define MESG_OFF_695 29904
#define MESG_OFF_696 29952
#define MESG_OFF_697 30016
#define MESG_OFF_698 30088
#define MESG_OFF_699 30152
#define MESG_OFF_700 30224
#define MESG_OFF_701 30256
#define MESG_OFF_702 30288
#define MESG_OFF_703 30336
#define MESG_OFF_704 30368
#define MESG_OFF_705 30424
#define MESG_OFF_706 30464
#define MESG_OFF_707 30504
#define MESG_OFF_708 30584
#define MESG_OFF_709 30656
#define MESG_OFF_710 30744
#define MESG_OFF_711 30776
#define MESG_OFF_712 30832
#define MESG_OFF_713 30872
#define MESG_OFF_714 30912
#define MESG_OFF_715 30968
#define MESG_OFF_716 31040
#define MESG_OFF_717 31072
#define MESG_OFF_718 31120
#define MESG_OFF_719 31168
#define MESG_OFF_720 31200
#define MESG_OFF_721 31296
#define MESG_OFF_722 31328
#define MESG_OFF_723 31360
#define MESG_OFF_724 31392
#define MESG_OFF_725 31424
#define MESG_OFF_726 31456
#define MESG_OFF_727 31488
#define MESG_OFF_728 31520
#define MESG_OFF_729 31584
#define MESG_OFF_730 31624
#define MESG_OFF_731 31672
#define MESG_OFF_732 31704
#define MESG_OFF_733 31800
#define MESG_OFF_734 31856
#define MESG_OFF_735 31960
#define MESG_OFF_736 32024
#define MESG_OFF_737 32096
#define MESG_OFF_738 32160
#define MESG_OFF_739 32272
#define MESG_OFF_740 32368
#define MESG_OFF_741 32496
#define MESG_OFF_742 32624
#define MESG_OFF_743 32672
#define MESG_OFF_744 32752
#define MESG_OFF_745 32840
#define MESG_OFF_746 32920
#define MESG_OFF_747 33008
#define MESG_OFF_748 33136
#define MESG_OFF_749 33224
#define MESG_OFF_750 33312
#define MESG_OFF_751 33384
#define MESG_OFF_752 33416
#define MESG_OFF_753 33496
#define MESG_OFF_754 33544
#define MESG_OFF_755 33632
#define MESG_OFF_756 33704
#define MESG_OFF_757 33800
#define MESG_OFF_758 33848
#define MESG_OFF_759 33960
#define MESG_OFF_760 34048
#define MESG_OFF_761 34136
#define MESG_OFF_762 34256
#define MESG_OFF_763 34320
#define MESG_OFF_764 34400
#define MESG_OFF_765 34480
#define MESG_OFF_766 34584
#define MESG_OFF_767 34688
#define MESG_OFF_768 34784
#define MESG_OFF_769 34864
#define MESG_OFF_770 34968
#define MESG_OFF_771 35032
#define MESG_OFF_772 35064
#define MESG_OFF_773 35184
#define MESG_OFF_774 35224
#define MESG_OFF_775 35312
#define MESG_OFF_776 35352
#define MESG_OFF_777 35408
#define MESG_OFF_778 35440
#define MESG_OFF_779 35472
#define MESG_OFF_780 35544
#define MESG_OFF_781 35608
#define MESG_OFF_782 35664
#define MESG_OFF_783 35720
#define MESG_OFF_784 35792
#define MESG_OFF_785 35824
#define MESG_OFF_786 35880
#define MESG_OFF_787 35912
#define MESG_OFF_788 35944
#define MESG_OFF_789 35976
#define MESG_OFF_790 36040
#define MESG_OFF_791 36088
#define MESG_OFF_792 36176
#define MESG_OFF_793 36224
#define MESG_OFF_794 36296
#define MESG_OFF_795 36368
#define MESG_OFF_796 36416
#define MESG_OFF_797 36512
#define MESG_OFF_798 36544
#define MESG_OFF_799 36576
#define MESG_OFF_800 36640
#define MESG_OFF_801 36712
#define MESG_OFF_802 36760
#define MESG_OFF_803 36816
#define MESG_OFF_804 36864
#define MESG_OFF_805 36904
#define MESG_OFF_806 36976
#define MESG_OFF_807 37016
#define MESG_OFF_808 37080
#define MESG_OFF_809 37144
#define MESG_OFF_810 37176
#define MESG_OFF_811 37224
#define MESG_OFF_812 37272
#define MESG_OFF_813 37344
#define MESG_OFF_814 37448
#define MESG_OFF_815 37536
#define MESG_OFF_816 37624
#define MESG_OFF_817 37712
#define MESG_OFF_818 37800
#define MESG_OFF_819 37896
#define MESG_OFF_820 37992
#define MESG_OFF_821 38088
#define MESG_OFF_822 38184
#define MESG_OFF_823 38280
#define MESG_OFF_824 38376
#define MESG_OFF_825 38472
#define MESG_OFF_826 38568
#define MESG_OFF_827 38680
#define MESG_OFF_828 38712
#define MESG_OFF_829 38744
#define MESG_OFF_830 38792
#define MESG_OFF_831 38848
#define MESG_OFF_832 38904
#define MESG_OFF_833 38984
#define MESG_OFF_834 39016
#define MESG_OFF_835 39064
#define MESG_OFF_836 39168
#define MESG_OFF_837 39200
#define MESG_OFF_838 39232
#define MESG_OFF_839 39264
#define MESG_OFF_840 39336
#define MESG_OFF_841 39480
#define MESG_OFF_842 39624
#define MESG_OFF_843 39768
#define MESG_OFF_844 39912
#define MESG_OFF_845 40056
#define MESG_OFF_846 40200
#define MESG_OFF_847 40344
#define MESG_OFF_848 40488
#define MESG_OFF_849 40632
#define MESG_OFF_850 40776
#define MESG_OFF_851 40920
#define MESG_OFF_852 41072
#define MESG_OFF_853 41200
#define MESG_OFF_854 41272
#define MESG_OFF_855 41320
#define MESG_OFF_856 41360
#define MESG_OFF_857 41440
#define MESG_OFF_858 41472
#define MESG_OFF_859 41504
#define MESG_OFF_860 41536
#define MESG_OFF_861 41576
#define MESG_OFF_862 41608
#define MESG_OFF_863 41640
#define MESG_OFF_864 41712
#define MESG_OFF_865 41808
#define MESG_OFF_866 41920
#define MESG_OFF_867 41952
#define MESG_OFF_868 42024
#define MESG_OFF_869 42072
#define MESG_OFF_870 42144
#define MESG_OFF_871 42200
#define MESG_OFF_872 42256
#define MESG_OFF_873 42296
#define MESG_OFF_874 42360
#define MESG_OFF_875 42440	/* monochrome option prompt */
#define MESG_OFF_876 42504	/* message file option prompt */
#define MESG_OFF_877 42552	/* colour file option prompt */
#define MESG_OFF_878 42600	/* cannot open definition file */
#define MESG_OFF_879 42664	/* cannot write option file */

#define MESG_OFF_880 42728	/* save/restore */
#define MESG_OFF_881 42800	/* save/restore */
#define MESG_OFF_882 42872	/* save/restore */
#define MESG_OFF_883 42968	/* save/restore */

#define MESG_OFF_884 43040	/* options list footer */
#define MESG_OFF_885 43136	/* options yes */
#define MESG_OFF_886 43168	/* options no */
#define MESG_OFF_887 43200	/* save Y/N error */
#define MESG_OFF_888 43264	/* item list next-page footer */
#define MESG_OFF_889 43392	/* get_item invalid letter */
#define MESG_OFF_890 43456	/* loading title */
#define MESG_OFF_891 43520	/* descent waiting message */
#define MESG_OFF_892 43584	/* ranking entry tail */
#define MESG_OFF_893 43648	/* F10 wizard help */

#define MESG_OFF_894 43712	/* wide option prompt */
#define MESG_OFF_895 43808	/* wide restart question */

#define MESG_OFF_896 43936	/* combat full sentence */
#define MESG_OFF_897 44000	/* combat full sentence */
#define MESG_OFF_898 44128	/* combat full sentence */
#define MESG_OFF_899 44256	/* combat full sentence */
#define MESG_OFF_900 44384	/* combat full sentence */
#define MESG_OFF_901 44512	/* combat full sentence */
#define MESG_OFF_902 44576	/* combat full sentence */
#define MESG_OFF_903 44704	/* combat full sentence */
#define MESG_OFF_904 44832	/* combat full sentence */
#define MESG_OFF_905 44960	/* combat full sentence */
#define MESG_OFF_906 45088	/* combat full sentence */
#define MESG_OFF_907 45216	/* combat full sentence */
#define MESG_OFF_908 45344	/* combat full sentence */
#define MESG_OFF_909 45472	/* combat full sentence */
#define MESG_OFF_910 45600	/* combat full sentence */
#define MESG_OFF_911 45696	/* combat full sentence */
#define MESG_OFF_912 45792	/* tombstone cause (two lines) */
#define MESG_OFF_913 45920	/* tombstone epitaph (three lines) */
#define MESG_OFF_914 46048	/* ranking cause, projectile */
#define MESG_OFF_915 46112	/* ranking cause, starvation */
#define MESG_OFF_916 46176	/* ranking cause, God/other */
#define MESG_OFF_917 46240	/* ranking full sentence */
#define MESG_OFF_918 46336	/* ranking full sentence */
#define MESG_OFF_919 46432	/* ranking full sentence */
#define MESG_OFF_920 46528	/* ranking full sentence */
#define MESG_OFF_921 46624	/* ranking full sentence */
#define MESG_OFF_922 46720	/* ranking full sentence */
#define MESG_OFF_923 46816	/* item name template */
#define MESG_OFF_924 46944	/* item name template */
#define MESG_OFF_925 47072	/* item name template */
#define MESG_OFF_926 47200	/* item name template */
#define MESG_OFF_927 47328	/* item name template */
#define MESG_OFF_928 47456	/* item name template */
#define MESG_OFF_929 47584	/* item name template */
#define MESG_OFF_930 47712	/* item name template */
#define MESG_OFF_931 47840	/* item name template */
#define MESG_OFF_932 47968	/* item name template */
#define MESG_OFF_933 48096	/* item name template */
#define MESG_OFF_934 48224	/* item name template */
#define MESG_OFF_935 48352	/* item name template */
#define MESG_OFF_936 48480	/* item name template */
#define MESG_OFF_937 48608	/* item name template */
#define MESG_OFF_938 48736	/* item name template */
#define MESG_OFF_939 48864	/* item name template */
#define MESG_OFF_940 48992	/* item name template */
#define MESG_OFF_941 49120	/* item name template */
#define MESG_OFF_942 49248	/* item name template */
#define MESG_OFF_943 49376	/* item name template */
#define MESG_OFF_944 49504	/* item name template */
#define MESG_OFF_945 49632	/* item name template */
#define MESG_OFF_946 49760	/* item name template */
#define MESG_OFF_947 49888	/* item name template */
#define MESG_OFF_948 50016	/* item name template */
#define MESG_OFF_949 50144	/* item name template */
#define MESG_OFF_950 50272	/* item name template */
#define MESG_OFF_951 50400	/* item name template */
#define MESG_OFF_952 50528	/* slime name */
#define MESG_OFF_953 50592	/* slime split */
#define MESG_OFF_954 50656	/* slime option */
#define MESG_OFF_955 50720	/* ranking mode suffix */
#define MESG_OFF_956 50784	/* ranking mode: normal */
#define MESG_OFF_957 50848	/* ranking mode: wide */
#define MESG_OFF_958 50912	/* ranking mode: slime */
#define MESG_OFF_959 50976	/* ranking mode: wide+slime */

#define MESG_OFF_960 51040	/* pane */
#define MESG_OFF_961 51104	/* pane */
#define MESG_OFF_962 51168	/* pane */
#define MESG_OFF_963 51232	/* pane */
#define MESG_OFF_964 51296	/* pane */
#define MESG_OFF_965 51360	/* pane */
#define MESG_OFF_966 51424	/* pane */
#define MESG_OFF_967 51488	/* pane */
#define MESG_OFF_968 51552	/* pane */
#define MESG_OFF_969 51616	/* pane */
#define MESG_OFF_970 51680	/* pane */
#define MESG_OFF_971 51744	/* pane */
#define MESG_OFF_972 51808	/* pane */
#define MESG_OFF_973 51872	/* pane */
#define MESG_OFF_974 51936	/* pane */
#define MESG_OFF_975 52000	/* pane */
#define MESG_OFF_976 52064	/* pane */
#define MESG_OFF_977 52128	/* pane */
#define MESG_OFF_978 52192	/* pane */
#define MESG_OFF_979 52256	/* pane */
#define MESG_OFF_980 52320	/* pane */
#define MESG_OFF_981 52384	/* pane */
#define MESG_OFF_982 52448	/* pane */
#define MESG_OFF_983 52512	/* pane */
#define MESG_OFF_984 52576	/* pane */
#define MESG_OFF_985 52640	/* pane */
#define MESG_OFF_986 52704	/* pane */
#define MESG_OFF_987 52768	/* pane */
#define MESG_OFF_988 52832	/* pane */
#define MESG_OFF_989 52896	/* pane */
#define MESG_OFF_990 52960	/* pane */
#define MESG_OFF_991 53024	/* pane */
#define MESG_OFF_992 53088	/* pane */
#define MESG_OFF_993 53152	/* background image */
#define MESG_OFF_994 53216	/* background image file */

#define MESG_COUNT 994
#define MESG_POOL_SIZE 53280

/* Default definition file, looked up in the current directory.
 * The option system can select another file; this is
 * the built-in default value of the "mesg" option. */
#define MESG_DEFAULT_FILE "MESG_E.TXT"

struct mesg_status {
    int applied;	/* definitions accepted from the file */
    int rejected;	/* definitions refused (format/capacity/parse) */
    int unknown;	/* numbers not known to this build */
    int duplicate;	/* numbers defined more than once (last wins) */
    int missing;	/* known numbers the file did not define */
};

/* Fill the pool with the built-in English defaults. */
void mesg_init(void);

/* Load a definition file by name.  On success the pool is first
 * reset to the built-in defaults, then each valid definition is
 * applied; a missing, malformed or format-mismatched entry leaves
 * that one message at its default.  Returns 0 on success, -1 if the
 * file cannot be opened (pool then keeps its previous contents, so
 * an in-game switch to a bad file name does not lose the current
 * language).  Safe to call again to reload / switch files. */
int mesg_load(const char *path);

/* Status of the most recent mesg_load() attempt. */
const struct mesg_status *mesg_last_status(void);

#endif /* MESG_H */
