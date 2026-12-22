# i1903jw: the ordinary-map stall before The Hoardmonger, and the Starvation Effigy rule, Den of Nalorakk

Raw archive: `RAW-WINDOWS.md`. Driver: `wave.sh`. Stage files: `docs/evidence/i1903ea/den-key20.stage`, `den-key24.stage`.
"Before" is i1903jo: run 11 of its archive (ordinary map) and its wave ps (cut map, +24).

**Result: every party of the ordinary-map wave pulls The Hoardmonger, 12 of 12 against 6 of 12. Most Effigies now die after one finished cast, 24 of 34 against 14 of 35,
with fewer dealers on them. As many as before still finish a second one (6), the wipes stay at 5 of 12, and the Spirit's death time does not move by more than waves differ.**

## 1. The stall

**Cause.** The guide carries route pulls 13 and 14 into The Hoardmonger. With the carry on, their creatures wait until the boss can be pulled. The boss can be pulled after the
offerings, and the walks to the offerings at (4348, -5170) and (4166, -4972) lead through those creatures. Where no way round exists,
`BotCarryOrders::WaypointRound` (`src/server/game/Bots/BotCarryOrders.cpp`, the end of the function) answered `hold` without an end: the packs waited for the boss, the boss for the offering.

- **Party run 11 never held because its driver turned the carry off** (`docs/evidence/i1903jr/party-run-11/readers/wave11.sh`, `bots dungeon carry <tank> off` for each party); i1903jo's
  `wave.sh` did not. Its parties fought pull 13 at 402 to 664 s as an ordinary route pull. The two waves differ in staging, and the hold is a defect of the code default.
- It is neither `stand_ms`/`ChainFighting` nor the forces reading. The tank also does not stand inside the creature's reach: `nearest_rim_yd` of a `carry.round` row is how far the *walked path* goes into it.

**Correction.** When the puller's walk has had no way round for 3 s, the controller ends the carry of the route pulls whose creatures shut it, for the rest of the run
(`EndShutCarry`, `BotCarryRules::Shut`, `BotDungeonRoute::PullsToFight`, `WithoutCarry`); they are pulled as ordinary route pulls. Row `pull carry result=no_way_round`. Unit tests in
`tests/game/BotCarryRules.cpp` and `BotDungeonRoute.cpp`.

| `ordinary-map.txt` | before (carry on) | party run 11 (carry off) | after (carry on) |
|---|---|---|---|
| parties that answered `hold`, and rows | 5 of 12; 478, 109, 132, 126, 110 | 0 | 3 of 12; 4, 4, 3 |
| carry ended by the correction | - | - | the same 3 (fc, fd, ff) |
| The Hoardmonger pulled, +20 | 5 of 6, 523 to 688 s | 6 of 6, 574 to 787 s | 6 of 6, 605 to 708 s |
| The Hoardmonger pulled, +24 | 1 of 6, 776 s | 6 of 6, 803 to 1338 s | 6 of 6, 687 to 1020 s |
| parties wiped before it | 1 | 3 | 3 |

- The before wave was stopped 795 to 1064 s after the keystone; uf had no hold rows and had not pulled the boss by then.
- After the release, fc, fd and ff pulled the boss 189, 128 and 163 s later.
- The after wave ran on d5e37d56f01, one commit before the branch head; the later commit changes only the Effigy rule.

## 2. The Effigy rule

Changes in `BotPriorityEnemy.h` and `BotTargetPlanner.cpp`:

- **A dealer returns.** Dealers on an Effigy are chosen anew at each plan: they stay while the rest would not have it dead before the second cast for a life 1.3 times as long as counted
  (`RETURN_LIFE_SPREAD`), and join at 1.1 (`CAST_LIFE_SPREAD`, was 1.3). Before, a dealer stayed until the Effigy was dead.
- **The area damage.** An Effigy's own measured loss counts from 2 s on and in full from 6 s on (`OwnTrust`): its first samples are near zero and sent everybody. The damage of the dealers
  on it is taken off that loss only as far as it shows there (`Seen`).
- **A Feral druid moves little.** Its order moves 0.42 to 0.64 creatures' worth of its damage, not the 1.4 the planner counted (`effigy-dealers.txt`): `FocusEnemies` 0.5.
- **A returned dealer's damage fades out of the loss** (`Fades`). Seen in wave cd (df, the Effigy at +28): the dealers returned, its loss still held their damage, nobody joined again, and it died just
  after the second cast. In the simulated Effigy life the second cast was missed in 57 of 189 cases with it, 101 without. The new unit test fails without it.

| cut map, +24 | reference(s) | ps: before | cd: d5e37d56f01 | gh: branch head's code |
|---|---|---|---|---|
| parties that stood / wiped at this gather | 1 / 0 | 12 / 6 | 11 / 5 | 12 / 5 |
| Effigies / killed | 24 | 35 / 30 | 31 / 26 | 34 / 30 |
| life, s, median / 75th percentile | 8.3 | 8.6 / 10.1 | 12.4 / 13.3 | 12.2 / 13.6 |
| finished casts 0 / 1 / 2 / 3+ | 9 / 15 / 0 / 0 | 15 / 14 / 3 / 3 | 4 / 21 / 4 / 2 | 4 / 24 / 4 / 2 |
| dealers' seconds under an order, all Effigies | not read | 555 | 412 | 414 |
| single-target casts on it, both within 9 yd: Outlaw | 40 % | 42 % of 78 | 40 % of 57 | 32 % of 107 |
| Feral | 36 % | 41 % of 32 | 32 % of 25 | 26 % of 50 |
| Brewmaster | 42 % | 26 % of 62 | 25 % of 48 | 24 % of 79 |
| Arms | 19 % | 52 % of 48 | 16 % of 31 | 10 % of 67 |
| Spirit dead by +31 / +60 / +90 | 1 / 1 / 1 | 0 / 2 / 7 | 0 / 2 / 7 | 0 / 3 / 8 |
| its death, s, median of the dead | 31 | 70 | 68 | 64 |
| damage on it to +31, M, median | 40.3 | 23.2 | 23.1 | 22.8 |
| damage to +20 / +60, M, median | 154 / 349 | 126 / 310 | 116 / 302 | 121 / 308 |
| Feasts to +60, all parties | 1 a party | 29 | 25 | 28 |

- **The Spirit gains nothing measurable.** 64 against 70 s is inside what waves of one build differ by (i1903jo's four waves: 66 to 73 s), and the damage on it to +31 is the same. The rule's cost in dealers' time was not what
  keeps it alive; the gap to the reference is damage a cast and strikes (i1903jo, section 3).
- The references kill in 8.3 s and 9 of 24 finish no cast; ours live longer and nearly all finish one. That is what the rule aims at, not what the references do.
- cf of cd has no stand: its tank died while drawing and the party wiped before it.
- **The six of gh that finish a second cast** (`effigies-late.txt`): gb's two stand 16 and 20 yd from the tank. In hb (+3.5) every dealer refuses the order for range. In ge (+0.9)
  all three accept the order at +3.8 and none strikes it before +10: the Arms warrior strikes the Spirit, the other two deal nothing; why was not read. In ge (+25.6) and hb (+29.5)
  the dealers do strike it, and it dies about 5 and 1 s after the second cast's end. In the first four no change of the choice helps, as the dealers sent do not strike it.

## 3. Checks

`checks.txt` (offline tests, rotation tests, teardown, schema, migrations, tidy, final state). The tidy gate analyzes a capped sample: 30 files, 8 of the 583 that include a changed header.

## 4. Files

`ordinary-map.txt` (`readers/stall.py`), `waves.txt` (`sumw.py`), `effigies.txt` (`effprio.py`), `effigy-dealers.txt` (`e2.py`, `e3.py`), `effigies-late.txt` (`late.py`, `ord.py`), `delete-*.stage`.
