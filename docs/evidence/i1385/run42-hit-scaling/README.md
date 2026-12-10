# Run 42: are the bots' hits too small across the board? (slice slice-i1385-r42)

Nek'zali the Soulcoiler (DungeonEncounter 3470), raid finder wing 3316. Reference: Warcraft Logs raid finder rankings of
the encounter, the ten players around the median of each spec (`wcl_hit_stat.py`, `wcl_combatant.py`: CombatantInfo at
pull, each spell's non-crit hits on the boss). The comparison is **non-crit mean hit / primary stat** (intellect,
strength or agility), so a gap in stats and a gap in multipliers separate.

| file | what |
|---|---|
| `wcl_combatant.py` -> `wcl-combatant-<spec>.txt` | median players' equipped item level (shirt and tabard excluded), primary stat, ratings, auras at pull (raid buffs, flasks, food) |
| `wcl_hit_stat.py` -> `wcl-hit-stat-<spec>.txt` | median players' non-crit mean/min hit of the traced spells on Nek'zali, crit rate, non-crit mean / primary stat |
| `bot_hit_stat.py` | the same per bot from the slice's `bots-events.sqlite` spellhit rows (`Bot.Debug.SpellHits = 1`) |
| `make_stages.py` | builds every stage file below from run 41's `wing1-tier.stage` |
| `dummy-hit.stage` -> `dummy-before.txt` | seven bots (Arcane, Frost, Affliction, Arms, Beast Mastery, Elemental, Retribution) at the Raider's Training Dummy (spawn 850249), binary before the pet crit fix |
| `dummy-after.stage`, `dummy-hero.stage` -> `dummy-after-hero.txt` | the same gear after the fix (`hf`), and the same bots on the Hero upgrade track (`hh`: each Champion track bonus 12834-12846 replaced by the Hero step 12842-12854) |
| `bot-stats-champion-vs-hero.txt`, `bot-stats-raid.txt` | `.bots stats <bot>` (new read-only command): stats, ratings, every stat/damage aura; the raid read shows the raid buffs present |
| `wing1-hit.stage` -> `pull-encounter-1.*`, `raid-run42-pull1-per-hit.txt` | the task's raid stage (run 41 `wing1-tier.stage`, suffix `hs`), binary b449854c4e: kill 448.4 s |
| `raid-run41-pull3-per-hit.txt` | run 41 encounter 3 (archived `bots-events.sqlite`, md5 6788737c740b2e1825e001e8049e6fe4) through `bot_hit_stat.py` |
| `release-hs.stage` | logs the `hs` roster out after its kill so the raid finder seats the next roster |
| `wing1-hero.stage` -> `pull-encounter-2.*`, `raid-run42-pull2-per-hit.txt` | the same roster on the Hero upgrade track (suffix `hq`): the item level test in the raid |

## Finding 1: the reference players wear item level ~330, the bots ~317

The task's premise (reference median ~304) counts the shirt and tabard (item level 1) in the average. Without them the
median player of every traced spec wears 324.7-329.9 (bonus 12854/12856, Hero upgrade track); the staged bots wear
315.3-320.1 (bonus 12846, Champion track). Primary stat at pull, median player vs bot in the raid (with Arcane Intellect,
Battle Shout, Mark of the Wild, Power Word: Fortitude, Skyfury, Fury of the Dead 6 %):

| spec | WCL ilvl | WCL primary | bot ilvl | bot primary (raid) | ratio | Hero track bot (dummy) | ratio |
|---|---|---|---|---|---|---|---|
| Arcane | 329.9 | int 3612 | 316.7 | 3185 | 0.88 | 3472 (329.7) | 0.96 |
| Frost | 324.7 | int 3496 | 316.7 | 3098 | 0.89 | 3409 | 0.98 |
| Elemental | 329.2 | int 3740 | 315.3 | 3068 | 0.82 | 3272 | 0.87 |
| Affliction | 328.4 | int 3311 | 316.5 | 3144 | 0.95 | 3360 | 1.01 |
| Arms | 329.0 | str 2906 | 316.2 (14 items) | 2202 | 0.76 | 2304 | 0.79 |
| Retribution | 328.6 | str 2780 | 320.1 | 2513 | 0.90 | 2724 | 0.98 |
| Beast Mastery | 329.7 | agi 2684 | 317.8 | 2431 | 0.91 | 2660 | 0.99 |

The stat budget itself is right: `RandPropPoints` EpicF1 is 303.2 at 316 and 345.4 at 330 (x1.14), and the bots' base
stats equal retail's (mage str 270-275 / agi 423 in both). Rating conversion at level 90 (`.bots stats`): crit 46, haste
44, mastery 46, versatility 54 rating per percent. The Arms bot wears 14 items: its stage gives trinket 273796 in both
trinket slots (unique-equipped, the second does not equip).

## Finding 2 (core, fixed): a player's pets, guardians and totems crit at 5 %

`Unit::GetUnitCriticalChanceDone` gave every creature 5 % plus its own crit auras, and `Unit::SpellCritChanceDone`
returned 0 for a guardian's spells (it only let `GetSpellModOwner()` units crit, which excludes guardians). Retail pets
inherit the owner's critical strike chance. Fix: `Unit::GetCritChanceOwner()` (the owning player of a guardian, pet or
totem); melee/ranged crit starts from the owner's, magic crit from the owner's spell crit, the creature's own crit
auras added on top; a guardian's spells can crit.

Kill Command (83381, the pet's hit): crit 5 % on the dummy before (`dummy-before.txt`, 86 non-crit hits), 39 % after
(`dummy-after-hero.txt`, Kevynhh); on Nek'zali 2 % in run 41 encounter 3, 29 % in run 42 pull 1; retail median 45 %.

## Finding 3: the remaining per-hit gaps are per spec, not shared

Non-crit mean / primary stat on Nek'zali (retail median players vs bots, same buffs except flasks and food):

| spell | retail | run 41 pull 3 | run 42 pull 1 | ratio (run 42) |
|---|---|---|---|---|
| Lightning Bolt 188196 | 8.06 | 4.72 (n 1) | 8.92 | 1.11 |
| Ice Lance 228598 | 4.43 | 3.96 | 4.01 | 0.91 |
| Mortal Strike 12294 | 24.04 | 14.38 | 16.99 | 0.71 |
| Arcane Blast 30451 | 21.73 | 15.20 (n 9) | 14.95 (n 6) | 0.69 |
| Cobra Shot 193455 | 14.52 | 9.21 | 9.22 | 0.63 |
| Kill Command 83381, crit-weighted (nc x (1 + crit)) | 14.73 | 8.40 | 10.63 | 0.72 |
| Final Verdict 383328 | 25.50 | 13.71 | 13.74 | 0.54 |
| Drain Soul 198590 | 4.72 | 2.37 | 2.12 | 0.45 |
| Agony 980 | 3.52 | 0.83 | 0.80 | 0.23 |

Elemental's Lightning Bolt matches retail per point of intellect, so spell power from intellect, versatility, Fury of
the Dead and the boss's damage taken carry no shared deficit. The gaps that remain differ by spec (Retribution 0.54,
Affliction's Agony 0.23), so each is a spec cause (talents, a spec aura, stack or proc state), not candidate (1)-(5).
Final Verdict: `.bots dmgmods Gunnarhd 383328` shows coefficient 4.6507 AP x 1.017 (versatility) x 1.92 (Avenging Wrath,
mastery 40.35 %, Jurisdiction, 'Retribution Paladin' 137027 effects 0/1 at 0 in both the DB2 and the hotfixes DB) =
30330 against a 29.7k mean; retail's non-crit mean per attack power is ~2.1x that.

## Raid buffs and consumables (candidate 6)

Present on the bots in the raid (`.bots aura Wgwarrhs <spell>`, `bot-stats-raid.txt`): Arcane Intellect, Battle Shout,
Mark of the Wild, Power Word: Fortitude, Skyfury, Fury of the Dead (6). Absent on Wgwarrhs: Blessing of the Bronze (381748), though
the Devastation rotation lists 364342 and Kozalhs was in the raid. Retail median players (64 over seven specs): Blessing of the
Bronze 22/64; a flask 39/64 (Flask of the Magisters, Flask of the Blood Knights, Flask of the Shattered Sun); food
(Well Fed / Hearty Well Fed) 27/64; an augment rune 4/64.

## Pulls (binary b449854c4e: pet crit fix and `.bots stats`)

| | run 41 enc. 3 (`tq`) | run 42 pull 1 (`hs`, task stage) | run 42 pull 2 (`hq`, Hero track) |
|---|---|---|---|
| result | kill 379.9 s | kill 448.4 s | kill 334.0 s |
| Arcane vs_ref | 0.48 | 0.41 | 0.53 |
| Elemental vs_ref | 0.40 | 0.26 (active 35 %) | 0.48 |
| Beast Mastery vs_ref | 0.41 | 0.44 | 0.33 (active 38 %) |
| Retribution vs_ref (Gunnar) | 0.51 | 0.32 | 0.58 |

Raw non-crit mean on Nek'zali over retail's (pull 1 -> pull 2): Arcane Blast 0.61 -> 0.65, Ice Lance 0.79 -> 0.88,
Lightning Bolt 0.93 -> 1.07, Mortal Strike 0.55 -> 0.56, Final Verdict 0.50 -> 0.54, Kill Command 0.73 -> 0.83, Cobra
Shot 0.55 -> 0.69 (`raid-run42-pull1-per-hit.txt`, `raid-run42-pull2-per-hit.txt`). Per point of primary stat the two
pulls agree (Arcane Blast 14.95 / 14.45, Final Verdict 13.74 / 13.80, Ice Lance 4.01 / 4.02): the raw-hit change is the
item level. One pull each; kill time also moves with the encounter's mechanics (run 41: 518 s wipe and 379.9 s kill on
the same binary).
