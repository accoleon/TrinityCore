# i1903fx: where the seconds of the +24 key are (Den of Nalorakk, map 2825)

Offline: no party was staged. Every number for our key is a simulation; every reference number is from its Warcraft Logs fight. Limit 1921 s.

## Result

- The simulated key was 2370 s. About 295 s of it were errors of the simulation. Corrected: **2074 s**, against 1646 s of the +24 reference (to Nalorakk's last hit).
- The route held 768 enemy forces of the 729 needed. **Three packs (38 forces, 157M health) are now walked past: 61 s less on the same draws, 1983 s**, 62 s over the limit. In time without a death: 18% of the draws before, 26% after.
- The largest cause left is the Heart of Rage (158 s more than the reference). Its route needs Shroud of Concealment and two carries, which this run did not build.
- Enemy health is the same as in the reference's logs. No defect.

## The ledger

Seconds. Ours: mean of 200 draws (`key.txt`); references: `refs.txt`. The rows sum to the key.

| part | ours, as given | corrected | after the change | +24 26582959 | +23 27681167 | +25 27596246 | corrected minus +24 |
|---|---|---|---|---|---|---|---|
| route pulls 1-12 | 381 | 303 | 303 | 219 | 195 | 223 | +84 |
| to The Hoardmonger (offerings) | 232 | 153 | 153 | 51 | 47 | 51 | +102 |
| The Hoardmonger | 252 | 252 | 252 | 237 | 208 | 264 | +15 |
| walk to route pull 16 | 14 | 0, in the next row | 0 | 12 | 14 | 26 | -12 |
| route pulls 16-21 | 543 | 466 | **405** | 400 with 22 | 417 with 22 | 479 with 22 | +66 |
| to Sentinel of Winter | 31 | 31 | 31 | 0 | 0 | 0 | +31 |
| Sentinel of Winter | 230 | 230 | 230 | 223 | 200 | 241 | +7 |
| to route pull 23 | 27 | 20 | 20 | 57 | 59 | 61 | -37 |
| route pulls 23-27 | 312 | 259 | 259 | 101, only 27 | 101, only 27 | 107, only 27 | +158 |
| to Nanea | 21 | 21 | 21 | 0 | 5 | 8 | +21 |
| Nanea | 80 | 80 | 80 | 96 | 87 | 120 | -16 |
| to Nalorakk | 31 | 31 | 31 | 26 | 26 | 39 | +5 |
| Nalorakk | 230 | 230 | 230 | 222, with 26 | 199, with 26 | 244, with 26 | +8 |
| **mean** | 2383 | 2075 | 2014 | 1646 | 1558 | 1865 | +429 |
| **median (10-90%)** | 2368 (2179-2612) | 2074 (1859-2293) | 1983 (1841-2211) | | | | |

The three trash stretches. Ours is the mean of the 40 draws round the median with the merged strike rule (`ours.txt`, `ours-out.txt`), so seconds differ a little from the table above. Forces and health: `forces.txt`.

| stretch | | creatures | forces | health M | nobody fights s | 1-2 alive s | 3-7 alive s | 8 or more alive: s / M a second |
|---|---|---|---|---|---|---|---|---|
| route pulls 1-12 | ours | 35 | 195 | 763 | 27 | 35 | 74 | 146 / 3.76 |
| | +24 | 33 | 181 | 719 | 20 | 7 | 27 | 165 / 4.13 |
| route pulls 16-21 | ours before | 43 | 327 | 1067 | 95 | 78 | 140 | 158 / 4.28 |
| | ours after | 37 | 289 | 910 | 80 | 40 | 112 | 149 / 4.07 |
| | +24, with 22 | 48 | 360 | 1197 | 23 | 22 | 127 | 228 / 3.78 |
| route pulls 23-27 | ours | 21 | 179 | 587 | 23 | 7 | 130 | 100 / 3.37 |
| | +24, only 27 | 8 | 85 | 243 | 0 | 14 | 22 | 65 / 3.04 |

At equal creature counts the damage is about the same. The seconds are in creatures that need not die, in stands with few creatures, and in walks. The simulation draws the parts between them and the bosses from ranges, so it has no split inside those rows.

**This party's route or everybody's**: `refs.py` was also run on +22 27700909 and +21 22980036. All five end at 729 to 732 forces, fight route pull 22 with Sentinel of Winter, leave 23, 24 and 25 standing, and meet 26 with Nalorakk. That is not the choice of one party. Which few trash creatures they leave varies: the +24 party leaves five Frostfangs.

## What was wrong in the simulation

| input | was | corrected | seconds | basis |
|---|---|---|---|---|
| the creature that takes the 30% of focused damage | the least health | Spirit of Hunger, else the most health | -195 median | merged code: `StruckBefore`, `PackFocusPick` |
| walk to route pulls 16 and 23 | counted in two rows | once | -21 mean | `second_sim.py` walks from the boss's room itself |
| way to The Hoardmonger | 153 / 210 / 338 s | 94 / 130 / 240 s, **an estimate** | -79 mean | `leg.txt`: 208 s a party there were a second fight; i1903ep's replay gives 66-90 s for walk and clicks |
| damage a second (0.72-0.91M single target, exponent 0.54-0.68) | i1903dd's archives | **not corrected** | not known | recorded before the fixes of i1903dr, ds, ej, ek, el, ez and fg; no later recording exists |

The bosses' ranges come from references that fought route pulls 22 and 26 inside those fights.

**Enemy health** (`leg.txt`), ours / the +24 log in M: 241808 31.26 / 31.24, 241809 6.52 / 6.52, 241813 27.18 / 27.17, 241814 24.46 / 24.45, 241816 24.46 / 24.45, 245567 3.53 / 3.53, 245855 45.08 / 43.23 to 45.07 (it heals). No recording holds the later creatures and bosses; their health computed from the database's modifiers equals the logs'.

## Causes, ranked

The values are not additive: a faster stand also shortens the others.

| cause | seconds | owner |
|---|---|---|
| Heart of Rage: 13 creatures (344M) the references do not fight there | 158 in the row; about 75 by the references' route | **nobody**; design choice, see below |
| way to The Hoardmonger: offerings and incense | 102, resting on the estimate above | the bush: i1903fu; the rest nobody (built by i1903ep, i1903ff) |
| gathers and overlaps the survival projection refuses | up to 175 with none refused (59 / 50 / 66 by stretch) | healer i1903fs, uninterruptible casts i1903fv, defensives i1903fr |
| **surplus forces: 38 of 39** | **61** | **nobody; fixed here** |
| the last pack dies before the boss is pulled (Sentinel 31, Nanea 21) | 52 | nobody |
| Feral and Outlaw in large stands | 25 to 50 | i1903fy |
| a gather ends at the first pack it cannot hold, and does not ask the next ones | 26, only in route pulls 1-12 (`rules.txt`) | the gather size: i1903fv |

- The Feral and Outlaw value: slice/i1903fp's table at 17 creatures puts the three damage dealers at 1982k a second in the first 10 s, the references at 3364k, but over 40 s they are about 7% apart. 10% more damage at five or more creatures is worth 50 s (`key.txt`).
- **The projection's rows are not the defect.** `incoming.txt`: what one creature deals to the other members matches the logs. `spikeline.txt`: in the logs' seconds with The Winter Squall alive the worst member lost more than the projection's line in 9%, with a Grizzled Warbringer in 16%, with a Keen-Eyed Striker in 21%.
- **The references' Heart of Rage route was not built.** The widest way past route pull 23 is 15.7 yd from its creatures, past 23 and 24 9.0 yd, past 25 4.1 yd, past 26 2.8 yd (`heart_clear.txt`); creatures attack at about 16.5 yd. It needs a Shroud of Concealment order and route pulls 22 and 26 carried into their bosses. i1903fe refused both carries for the tank (dead in 13 of 29 windows).

## The change

Chosen in the simulation first (`drop.txt`, `clear.txt`, `combos.txt`). `clear.py` keeps the packs whose removal leaves every walk between the other pulls, the stands and the road 20 yd clear; `combos.py` tries every combination of those within 39 forces. The best saves 71 s, the one taken 61 s: its packs stand 31 yd or more from the party's stands and force no detour.

| pack | creatures | forces | nearest stand | nearest other pack |
|---|---|---|---|---|
| beside route pull 16 | 12195014 Thornclaw Gatherer | 5 | 31 yd | 22 yd |
| of route pull 18 | 12195047, 12195048, 12195049 Frostfang | 15 | 125 yd | 41 yd |
| of route pull 20 | 12195091, 12195092 Frigid Mauler | 18 | 96 yd | 24 yd |

- `den-of-nalorakk.guide.diff`: the guide against the root copy; it contains `i1903ea`'s and `i1903fq`'s guide changes. The route SQL is regenerated from it, only `bot_dungeon_route_pull` rows change. The compiler patch in `i1903ea/` expects 101 spawns.
- `BotDungeonRoute::WithoutWalkedPast`, used in `BotPullApproachOrders::MakePlan`: a pull chain can list creatures the route leaves out. `BotGatherCapacity::Choose` counted them as packs of the gather, projected their damage, and left the chain open for them. Route pull 22 in chain 81 was already such a case. They are now taken out first. The simulation has no such creatures, so the 61 s contain nothing of this.

## What this cannot show

- Whether a party really passes the three packs. The distances are from the navmesh and the spawn spots; pets, knockbacks and fleeing creatures are not in them.
- **The route has one spare force.** A creature on it that is lost for good leaves the key short, and no code was found that then fetches one of the packs left out.
- The corrected way to The Hoardmonger is an estimate, and the damage is that of old recordings. The 61 s compare the same draws and do not rest on the first; the totals rest on both.
- Deaths: every number is a key without one.

## For the next party run

| check | expected | command |
|---|---|---|
| the packs left out are not fought | at most one `route_skip` row a creature and party; no `kill` row for these spawns | `sqlite3 -readonly ARCHIVE "select payload from event where payload like '%route_skip%'"` |
| forces at the end | 729 or more, 730 with every route pull dead | `mplus-compare accept`, or the last `Group.run.keystone_forces` row |
| the gather of chain 81 | `ceiling` 8 or less, not 13 | the `Group.pull.capacity` rows with `chain` 81 |
| first hit of route pull 16 to the last creature of 21 | about 405 s at +24, no deaths; the 61 s themselves need several parties a side | `ours.py`'s rows against `mplus-compare` |
| last creature of route pull 12 to The Hoardmonger's first hit | 94 to 240 s, about 150 | the same; replaces the estimate |

## Checks

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903fx --force` | builds and boots, running revision a8564a7a02fd |
| `tests/run-offline-tests.sh /tmp/i1903fx-t1` in the builder | 738381 assertions in 540 cases pass, one case new |
| `observe i1903fx check --since-boot i1903fx.check` | 8 of 8 pass |
| `wow-sql-migration check` | `verdict: ok` |
| `DBErrors.log` against i1903fq's | no new line, 5 fewer; `did not pass Validate` 53, as expected |
| `bot-state-teardown.py`, `bot-event-log-schema.py` with `--ref slice/i1903fx` | 0 findings, 0 failing |
| `compile_dungeon_guide.py --encounters --check` on the old guide | reproduces the committed SQL; the root tests pass with the patch (146) |
