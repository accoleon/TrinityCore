# i1903jg: from the Sentinel of Winter to Nalorakk (Den of Nalorakk, map 2825)

Branch slice/i1903jg on slice/i1903jf 6a784fae588 with slice/i1903ix 5f6570fcf9b merged in (no conflict; `CarryOutUse` as slice/i1903jf has it).

## Staging

`readers/wave.sh`: `i1903ho/den-key20.stage` (six) and `i1903ea/den-key24.stage` (four), carry off, then `.bots afterboss <tank> 3208` in the running key and
`.mythicplus timer 1143`. A staged kill credited no forces; `StageAfterBoss` taps each route creature for the leader before it dies, so the keystone counts them:
554 of 729 read back for every party (our route's count; the reference has 583). In some parties a brazier teleport under way takes the members off the floor;
the script puts them back, so their first contact is up to 72 s late: compare the column "from the first contact". Cooldowns are fresh, unlike in an organic run.
`GatherMaxCreatures = 10`, `GatherLearn = 0`.

## The reference (26582959, +24)

| seconds | what |
|---|---|
| 1142.7 | Sentinel dead, 583 forces; the pyre, tank at (4553,-4904) at 1168 |
| 1168-1200 | Shroud of Concealment, Sap, Vanish, Distract past packs 23, 25 and 26 of our guide; the single Warbringer touched 1175-1186 and left |
| 1200-1316 | packs 27 and 28 and one Beasttamer, 8 creatures at (4880,-4859), 243M; dead by 1287 but two carried into Nanea |
| 1301-1408 | Loa Speaker Nanea (65.3M) |
| 1402-1423 | the last Mystic picked up and carried into Nalorakk, pulled at 1422.9: 280 s after the Sentinel; 703 forces, 732 at the end |

Out of combat 49 s, no death. Fortifying Brew 1206.9, Incarnation 1207.9 and 1307, Avatar 1209.7, 1304.8 and 1363.6, Die by the Sword 1210 and 1350, Healing Tide Totem
1235.6, Spirit Link Totem 1246.5, Rallying Cry 1256.4, potions 1296-1320, no Bloodlust. Mystic: Lightning Bolt 18 begun, 1 done; Arc Lightning 7 and 0.
Eight Poison Spear Volleys, no hit. An Earthquake lands on players 12 to 20 yd apart.

Our route fights all six packs: forces 23-25 give 65, 26 gives 29, 27-28 give 85, Nanea 35: 768 at Nalorakk. From 554 the packs 23-25 cannot be left out (39 to spare);
the single Warbringer of pack 24 (25 forces) can.

## Budget of seconds, to Nalorakk's first contact or 600 s (`tables/*-budget.txt`, medians)

| wave | pulled | seconds | from the first contact | fight 23-25 | 26 | 27-28 | Nanea | recovery | healer hold | walk, rest | deaths, wipes |
|---|---|---|---|---|---|---|---|---|---|---|---|
| base +20 | 4 of 6 | 494 | 476 | 95 | 46 | 144 | 83 | 49 | 14 | 50 | 4.0, 5 in all |
| base +24 | 0 of 4 | 600 | 582 | 140 | 78 | 220 | 0 | 104 | 10 | 30 | 11.5, 7 in all |
| w2 +20 | 5 of 6 | 430 | 383 | 90 | 41 | 98 | 83 | 20 | 13 | 78 | 1.0, 1 in all |
| w2 +24 | 0 of 4 | 592 | 514 | 140 | 60 | 152 | 70 | 58 | 18 | 97 | 6.5, 3 in all |
| w3 +20 | 6 of 6 | 392 | 354 | 88 | 42 | 89 | 88 | 0 | 12 | 55 | 0.0, 0 in all |
| w3 +24 | 1 of 4 | 600 | 552 | 124 | 62 | 155 | 82 | 46 | 14 | 78 | 5.5, 3 in all |
| w4 +20 | 6 of 6 | 414 | 369 | 92 | 43 | 90 | 88 | 6 | 18 | 72 | 0.5, 0 in all |
| w4 +24 | 0 of 4 | 600 | 570 | 125 | 58 | 170 | 85 | 66 | 16 | 54 | 6.0, 4 in all |
| w5 +20 | 6 of 6 | 402 | 370 | 88 | 44 | 86 | 88 | 0 | 12 | 79 | 0.0, 0 in all |
| w5 +24 | 2 of 4 | 587 | 525 | 120 | 61 | 130 | 148 | 25 | 17 | 82 | 4.5, 3 in all |
| reference +24 | yes | 280 | 248 | 16 (one creature) | with 27-28 | 115 | 97 | 0 | 0 | 49 | 0, 0 |

## Deaths to 600 s by killing spell (six +20 and four +24 parties a wave)

| killing spell | base +20 | +24 | w2 +20 | +24 | w3 +20 | +24 | w4 +20 | +24 | w5 +20 | +24 |
|---|---|---|---|---|---|---|---|---|---|---|
| Poison Spear 1247030 | 23 | 14 | 8 | 1 | 2 | 5 | 5 | 6 | 1 | 2 |
| Earthquake 1247366/7 | 6 | 0 | 0 | 8 | 0 | 4 | 0 | 2 | 1 | 6 |
| Primal Echo 1246957 | 0 | 17 | 0 | 1 | 0 | 1 | 0 | 5 | 0 | 0 |
| Shoot 1246847 | 0 | 7 | 1 | 7 | 0 | 0 | 1 | 1 | 0 | 2 |
| Volatile Flames 1309931 | 4 | 0 | 0 | 2 | 0 | 3 | 0 | 4 | 0 | 4 |
| melee | 0 | 6 | 0 | 1 | 0 | 5 | 0 | 0 | 0 | 0 |
| Arc Lightning 1297778 | 0 | 1 | 0 | 6 | 0 | 0 | 0 | 2 | 0 | 0 |
| other | 0 | 2 | 0 | 0 | 0 | 1 | 0 | 3 | 0 | 2 |
| Lightning Bolt 1246687 | 0 | 0 | 2 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| all | 33 | 47 | 11 | 26 | 2 | 19 | 6 | 23 | 2 | 16 |

Waves: base eae9970084d; w2 adc756caeaa; w3 170bb408e8a; w4 8d3643cdfc8; w5 4a8d1045bb8.

## Causes and corrections

| cause, counted | correction |
|---|---|
| Poison Spear 1247030, 37 of 80 deaths of the base wave: a spot counted as over when the cast ended, 0.5 s before the spear lands; chase, Charge and the kick's step-in took members back | 13328a4c330: the spots strike at cast end plus the missile's flight; a kick waits outside |
| the same, 9 deaths of w2: 0.6 s without a scan read as a stopped cast, the spots were taken again where the members had stepped out to | 8209f0cde72 |
| the same, 4 deaths of w3 (one party): the worldserver stood still for 1.8 s during the cast | 3086c234d8e: the caster's current cast decides, not the clock |
| the same, 11 deaths of w4: 10 of 16 hits the chase back over the edge, 5 the caster escort during a gather (`GatherWalksThrough` ended the escape each tick) | 4a8d1045bb8: w5 has 4 hits and 3 deaths |
| Primal Echo 1246957, 17 deaths at +24: the two Warbringers of pack 28 hit the party in the same second (gap 0 to 2.6 s); in 54 retail runs 5.2 to 6.5 s or 10.9 s in 54 of 56 pairs (`readers/echo_first_retail.py`) | adc756caeaa: timers per spawn; measured gap 5.7 to 6.4 s |
| Earthquake 1296722, 10 deaths of the base wave with Volatile Flames: 24 of 35 landings hit four or five members, 68 members took both; retail 2 players a landing in 247 of 268 | 2bf62601dcf (new row kind `cast_members`) and 3a5a1a178e6: 26 of 26 landings at +20 hit two members, none twice |
| Earthquake's patch 1247367 ticked 1.0 s after the landing (43 of 118 players hit); retail 1.5, 2.5 or 3.5 s, once in 560 at 1.0 s (`readers/patch.py`) | 8d3643cdfc8: the patch reaches players 0.5 s after it lands; w4: no tick at 1.0 s |
| Shoot 1246847, 7 deaths at +24: the Beasttamer's Reposition 1266207 cast it at once at the random player it jumped to; in 245 retail Repositions never (`readers/reposition.py`) | 170bb408e8a: the jump triggers nothing |

Not a defect: Primal Echo's size and its reach (every player), Volatile Totems' lifetime (`readers/totems.py`: 2 hits a player, retail 2).

## What remains

- +24: 12 of the 17 deaths of w5 (to the end of its archive) are at Nanea: the patch 1247367 (30 s, two more each 16 s) and Volatile Flames, in fights of 117 to 164 s against the reference's 97; two of four parties pull Nalorakk by 600 s.
- Poison Spear: 4 hits in w5, melee members and the healer at the spots' edge.
- Arc Lightning 1297778: 14 of 129 finished in w2 (retail +23 to +25: 1 of 292). Two Mystics of a gather begin it together; the interrupts were spent on Lightning Bolt 1246687 just before.
- The single Warbringer of pack 24: the reference leaves it; our guide pulls it. Not changed here (the guide belongs to slice/i1903jc).
- Volatile Flames 1309931 hits members on the run back 470 yd away (4 deaths in the base wave).
- The members' walk after deaths: a recovery takes 20 to 35 s before the next pull (party run 9).

## Files

`checks.txt`, `tables/` (per wave: parties, budget; echo, quake), `readers/`, `RAW-WINDOWS.md`. The readers take a working directory with `live.sqlite`
(the archive unpacked) and `names.RUN.json` (`readers/names.py`; a later wave's bots reuse the guids).
