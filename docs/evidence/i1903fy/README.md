# i1903fy: Feral and Outlaw at a stand against 46 Warcraft Logs fights (item 1903)

Base: `slice/i1903ea` 22c3b493b8c merged with `slice/i1903fp` 41d2712c68e. Offline: no party was staged. "Ours" is the archives of older builds
(dd, df, dg, dj, dn at +24), so rotation changes landed since then (i1903dr, i1903ds, i1903fp) are not in our figures.

## Result

* The stated gap (Feral 57 percent short, Outlaw 45 percent in the first 10 s) does not hold as a rotation gap. With 335 reference stands instead of 17 the
  Feral is level with the references or above up to 11 creatures and at 0.94 at 17. The Outlaw is at 0.93, 0.75, 0.65 and 0.53 at 5, 8, 11 and 17 creatures in the first 10 s, but at
  0.81 to 1.14 once both sides are clocked from the moment 70 percent of the pack stands. From 10 to 40 s both are within 10 percent of the reference median or above it.
* One wrong mechanic in the core: Rip from Primal Wrath reached only 74 to 81 percent of the creatures it struck (references: all). Fixed.
* Burn Incense is ordered about 2.9 s earlier. It still ends after the stand.
* Projected: Feral +3 to +4 percent at 8 to 17 creatures in the first 10 s and +13 percent after, about +2 percent party damage, 5 to 11 s less to the death of route pull 12. The +24 key is 449 s too long: this is not what closes it.

## References

`fetch.py` picks, for each spec and each of the season's eight dungeons, two +21 fights (30 and 85 percent down the first ranking page) and one +23 fight (60 percent):
24 Feral and 22 Outlaw fights with 168 and 167 stands. `refs.json` lists report, fight, key, item level, ratings and talents, without player names. `builds.txt` has the builds.

| stands with most alive in 0-10 s | 5-7 | 8-12 | 13+ |
|---|---|---|---|
| Feral references / ours | 27 / 114 | 76 / 22 | 65 / 3 |
| Outlaw references / ours | 36 / 126 | 67 / 19 | 64 / 3 |

Corrections, the same reader for both sides (`lib.py`):

* Item level and buffs: damage x our attack power / the player's median attack power at its casts. The references' median (3983 Feral, 3902 Outlaw; item level 335 / 333) is used as ours, because our parties are geared to the same item level.
* Key level: none. A key level changes creature health, not a hit's size. Creatures live longer at +24 than at +21, so the references lose more targets inside a stand; the count alive is used second by second, which covers it.
* Creature count: a curve damage = a x alive^b (least absolute deviations) at 5, 8, 11 and 17; the brackets in `curve.txt` are its 10 to 90 percent spread over resampled fights.
* Bias left: the Feral +21 page is the best 100 of a longer list, so the references are better than an average player.

## The gap restated (`curve.txt`, `opener.txt`)

k damage a second, reference lower quarter / median / upper quarter, ours.

| creatures | Feral 0-10 s | ours | Feral 10-40 s | ours | Outlaw 0-10 s | ours | Outlaw 10-40 s | ours |
|---|---|---|---|---|---|---|---|---|
| 5 | 158 / 247 / 396 | 421 | 459 / 576 / 690 | 584 | 327 / 461 / 629 | 428 | 480 / 586 / 693 | 534 |
| 8 | 292 / 457 / 732 | 618 | 688 / 863 / 1035 | 903 | 396 / 559 / 763 | 420 | 573 / 700 / 827 | 686 |
| 11 | 442 / 692 / 1109 | 801 | 905 / 1136 / 1362 | 1213 | 452 / 638 / 870 | 415 | 646 / 788 / 931 | 813 |
| 17 | 780 / 1222 / 1959 | 1143 | 1318 / 1654 / 1982 | 1816 | 541 / 763 / 1041 | 408 | 760 / 928 / 1097 | 1026 |

Our figures at 17 are extrapolated: our largest windows hold 13 to 16 creatures. The first 10 s depend on when the clock starts. A stand here starts at the player's first area hits;
with the clock at 70 percent of the most creatures alive ours / references is Feral .92, 1.14, 1.32, 1.61 and Outlaw .81, .93, 1.01, 1.14 at 5, 8, 11, 17.
The raw medians of the 13+ group are lower for ours (Feral .72 and .80), from one to six windows.

## The split (`split-*.txt`, `uptime-*.txt`, `perhit.txt`, stands of 8 to 12)

| Feral | references | ours |
|---|---|---|
| Primal Wrath / Rake / Swipe casts a minute | 8.0 / 7.7 / 16.9 | 10.6 / 15.5 / 9.8 |
| Ravage / Ferocious Bite casts a minute | 5.7 / 8.6 | 5.5 / 9.2 |
| Rip ticks a minute | 400 | 297 |
| Rip / Rake / Tear / Dreadful Wound, share of creature-seconds | .92 / .33 / .70 / .58 | .75 / .61 / .68 / .53 |
| Tiger's Fury / Incarnation / Apex Predator's Craving, share of the stand | .46 / .32 / .30 | .50 / .39 / .13 |
| Energy at a cast, share of the maximum | .89, 48 percent of casts at 90 percent and more | not written by our events |

| Outlaw | references | ours, archives | ours, this base at 8 dummies |
|---|---|---|---|
| Blade Flurry casts a minute | 7.1 | 5.3 | 6.6 |
| Blade Rush | 4.9 | 2.9 | 4.8 |
| Between the Eyes | 11.1 | 6.9 | 10.8 |
| Dispatch / Pistol Shot | 10.1 / 5.9 | 15.5 / 10.2 | 13.2 / 6.6 |
| Adrenaline Rush / Killing Spree | 1.7 / 1.8 | 1.1 / 1.1 | 1.2 / 1.8 |
| Between the Eyes / Opportunity / Adrenaline Rush, share of the time | .93 / .50 / .44 | .62 / .31 / .28 | .89 / .65 / .55 |

* Talents: all Outlaw references play Trickster with Killing Spree, Keep It Rolling and Preparation, as ours does. 23 of 24 Ferals play Druid of the Claw, all with Frantic Frenzy; most take Incarnation, a few Convoke the Spirits.
* Damage a hit: rows of one spec sit in one band against the references (dummies have less armor and no party buffs). No wrong Outlaw amount was found. Rampant Ferocity in a finisher's own context (`rampant.py`) is at or above the references. Rows with fewer than 20 of our hits show nothing.
* Tear: four ticks 1.6 s apart in the logs, as in the core and SimulationCraft.
* Rake over Swipe agrees with SimulationCraft's area builder (`rake` when refreshable, before Swipe, with Double-Clawed Rake). The references Swipe more. Left alone: no source says otherwise.

## Cause: Primal Wrath's Rip was refused

Primal Wrath 285381 strikes within 10 yd all round. The Rip 1079 it triggers has a 5 yd range and must face its target, and `Spell::CheckCast` runs `CheckRange` for triggered spells too.
So creatures behind the druid or beyond 5 yd got the strike and no Rip. Share of struck creatures with a Rip tick within 2.5 s (`ripshare.txt`): references .996 / 1.0 / 1.0 at 5-7 / 8-12 / 13+, ours .81 / .74 / .74.
The rotation's Primal Wrath row then saw creatures without Rip and cast it again every 2 s in place of Ferocious Bite.

## Changes

| file | change | source |
|---|---|---|
| `SpellDefines.h`, `Spell.cpp` | `TRIGGERED_IGNORE_RANGE` (not part of `TRIGGERED_FULL_MASK`): a triggered cast that skips range and facing | the logs above |
| `spell_druid.cpp` `spell_dru_primal_wrath` | uses it for Rip | DB2: 285381 radius 10 yd, 1079 range 5 yd |
| `BotBoonOrders.cpp`, `BotDungeonPrepRules.h` `BoonStandLatches` | the stand's Burn Incense is ordered as soon as no route creature that is not fighting stands by the spawn or on the user's walk; before, only once the members waited within 35 yd of the stand | `incense.txt` |
| `tests/game/BotDungeonPrepRules.cpp` | one case for the new rule | |

No row of `103_feral.dsl` or `260_outlaw.dsl` changed: the Primal Wrath row's rule is right once Rip lands, and what the Outlaw archives lack (Blade Flurry, Blade Rush and Between the Eyes casts) this base already casts at the dummies.

## Before and after

Feral alone at Cleave Training Dummies (`dummies.py`):

| | before (64 s) | after (31 s) |
|---|---|---|
| Rip ticks on a creature Primal Wrath struck | 77 of 146 | 48 of 48 |
| Primal Wrath / Ferocious Bite and Ravage a minute | 14.2 / 11.3 | 7.8 / 15.5 |
| Rip ticks a minute | 249 | 775 |

The two fights differ in length and creature count (8 to 13 against 16), so their damage a second is not compared.

Projected in a stand (`effect.txt`: Rip at the references' coverage, Primal Wraths above their cadence turned into finishers; more Apex Predator's Craving not counted):

| creatures | 0-10 s references' quarters | before | after | 10-40 s references' quarters | before | after |
|---|---|---|---|---|---|---|
| 5 | 158 / 247 / 396 | 421 | 478 | 459 / 576 / 690 | 584 | 655 |
| 8 | 292 / 457 / 732 | 618 | 639 | 688 / 863 / 1035 | 903 | 1020 |
| 11 | 442 / 692 / 1109 | 801 | 828 | 905 / 1136 / 1362 | 1213 | 1370 |
| 17 | 780 / 1222 / 1959 | 1143 | 1192 | 1318 / 1654 / 1982 | 1816 | 2044 |

The Outlaw has no change here, so its before and after are the same.

Key clock (`route_clock.txt`, death of route pull 12): the Feral does 24 percent of our party's damage. +5 percent Feral is 535 to 530 s, +10 percent is 524 s; with the overlap of `slice/i1903ex` 371 to 366 and 360 s.

Burn Incense (`incense.txt`, 101 uses at a stand): the order came 3.0 s before the stand and the 4 s cast began 0.9 s after it. The creatures by the spawn fight the tank 5.5 s before the stand, so the cast now begins
about 1.6 s before it and ends about 2.4 s after it. The references finish by the stand because their gather lasts 15 s; ours lasts 8 s, and the walk to the spawn passes the first pack. This is projected from the archives' times, not run.

## What this cannot show

* Nothing ran with a party. The projection takes our old archives as "before", which lack three rotation changes.
* Whether our stands of 13 and more creatures match: there are three.
* Energy waste and consumable use on our side: no event carries them per cast. Target reductions beyond five or eight targets were compared only through damage a hit at 6 to 10 creatures.
* Other triggered short-range casts (Unhinged's Mortal Strike 12294 during Bladestorm must face its target) were read in the code, not measured.

## What one combined party run can check

| check | expected | command |
|---|---|---|
| struck creatures with Rip | .97 and more (was .74 to .81) | `ripshare.py` with the new archive in `pack_lib.ARCH` |
| Primal Wrath casts a minute at 8+ creatures | 7 to 9 (was 10.6) | `split.py Feral` |
| Rip, share of creature-seconds | .88 and more (was .75) | `uptime.py Feral` |
| Between the Eyes, share of the stand | .85 and more (was .62) | `uptime.py Outlaw` |
| first Burn Incense against the stand | begins 1 to 2 s before it (was 0.9 s after) | `incense.py` |

Run from this directory: `PYTHONPATH=. uv run -q --no-project --with 'click>=8.5,<9' python3 X.py`.

## Checks

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903fy` | builds and boots |
| `tests/run-offline-tests.sh /tmp/i1903fy-t1` in the builder | 738363 assertions in 536 cases pass |
| `tools/tests/{rotation-dsl-tree,dslcheck-pool,dslcheck-siblings,dslview-kits}.py`, `dslcheck.py --check-engine` | pass |
| `compile_dsl.py --verify-migrations` / `--check-spells` | all 54 rows / 13 no-owner findings, as before |
| `wow-sql-migration check` | ok; no new SQL |
| `bot-state-teardown.py --ref slice/i1903fy` / `bot-event-log-schema.py` | 0 findings / ok |
| `DBErrors.log` against the merge's boot | no new kind of line; `did not pass Validate` 53 both, `Missing name` 0 |
