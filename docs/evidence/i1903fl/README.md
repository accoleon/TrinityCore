# From The Hoardmonger's death to the end of the key at +24, and the whole key's projection

Den of Nalorakk, map 2825, limit 1921 s. Offline: no party was run. No +24 party of ours is recorded past The Hoardmonger, so every number for ours at +24 is
simulated, not measured.

**Result: the changes take the simulated key from 2953 s to 2508 s (10-90%: 2347-2710). That is still 587 s over the limit, and no draw is in time.** i1903eo's
1046-1348 s for this stretch assumed that every route pull is fought at the reference's size; the simulated stretch is 1564 s (1449-1752), 2028 s before the changes.

## Files

| file | holds |
|---|---|
| `after_clock.py`, `ref.txt`, `ours-plus2.txt` | seconds per part, nobody fighting, creatures alive; five references, fifteen +2 parties |
| `waits.py`, `waits.txt`; `low_after.py`, `low-*.txt` | seconds between fights round the bosses; stretches with one or two alive (there The Winter Squall counts from the first wind, which hits under its entry) |
| `spikes.py`, `spikes.txt` | the most a member other than the tank loses to each creature within 5 s |
| `second_sim.py`, `sim.txt`, `sim-exp.txt`, `spawns.tsv` | the simulation of route pulls 16-27, each change alone and together, three damage exponents |
| `drivers.py`, `drivers.txt` | which learned value moves the result, and the floor without a survival limit |
| `projection.py`, `projection.txt`; `forces.py`, `forces.txt` | the whole key; enemy forces per route pull |
| `den-of-nalorakk.guide.diff` | against the root guide, i1903fe's diff included; `...over-i1903fe.guide.diff` is this run's part alone |

`after_clock.py`, `waits.py` and `spikes.py` run with `uv run --no-project --with 'click>=8.5,<9' python3`, the others with plain `python3`.

## 1. Where the seconds go

| part | references +21 to +25, median: s / nobody fights / 8+ alive | +24 reference | ours at +2, median: s / nobody fights / 8+ alive |
|---|---|---|---|
| valley | 143 / 29 / 92 | 143 | 187 / 144 / 28 |
| Enduring Winter | 284 / 18 / 152 | 270 | 440 / 224 / 66 |
| Sentinel of Winter | 200 / 0 / 0 | 223 | 21 (+2 health) |
| Heart of Rage | 164 / 63 / 45 | 158 | 211 / 136 / 0 |
| Nanea | 119 / 9 / 0 | 123 | 62 / 37 / 0 |
| Nalorakk | 199 / 0 / 0 | 222 | 39 (+2 health) |

Totals of the references: 1029, 1088, 1108, 1139, 1327 s at +21 to +25. Deaths in the whole run: 3, 2, 1, 0, 2.

| wait, s | references | ours at +2 | note |
|---|---|---|---|
| boss dead to route pull 16 | 21 | 21 | |
| last of Winter to the Sentinel | 0 | 67 (34-149) | they pull him with the last pack alive; i1903eo's walk fix is expected to leave 25-30 |
| Sentinel to route pull 23 (pyre, hub) | 38 | 31 | the dungeon's own time |
| last pack to Nanea | 5 | 105 (30-187) | i1903eo: g69 under the floor and walk turns, both fixed since; expected 15 |
| Nanea beaten to Nalorakk | 28 | 37 | conversation, 25 s at least |

The +2 parties ran older builds, and their fights say nothing about +24 fights. They show walks, holds and pull order only.

## 2. The losses, ranked

Seconds are the simulated median for route pulls 16-22 (974 s on the merged tree); each row is the change alone, so the rows do not add up.

| cause | alone | state |
|---|---|---|
| `UpdateLeftover` refused the overlap for the whole of Enduring Winter: `BotShelterOrders::Active` is true in the calm too | 197 | fixed |
| Route pull 22 (33 forces, 130M health) stands 95 yd off the way. The route holds 801 forces, 729 are needed | 100 | guide diff |
| The pull chains are an older grouping than the route. The Winter Squall, an Avatar of Determination and seven more route creatures were in no chain and were pulled alone | 97 | fixed |
| A creature without a measured spike counts 10 s of its mean damage. That is 3.41M for The Winter Squall (logs 0.81M), 1.80M for the Grizzled Warbringer (1.01M), 1.54M for the Terra Rumbler (0.53M). A member has 1.47M, so no gather with the first three passed | 54, and 52 in the Heart of Rage | fixed |
| **all four** | **418, and 52** | 974 to 556, 366 to 314 |
| The Sentinel is pulled only after the last pack is dead | about 25 | open |
| Walks at 8.1 yd/s; the references do 12-14 with movement abilities, which our bots use only on a chained gather | 10-25, estimated | open |
| Nanea ends the overlap, so she is fought alone | not simulated | open |

Not a loss: route pull 15 dies with the carried pack beside it (3.5 yd). One chain for route pulls 18-20 gains nothing (574 against 556 s).

Forces: 768 without route pull 22, 39 spare; i1903ff's diff adds 17. Every other route pull has to die, so a creature lost for good costs up to the 39. No surplus pull is
left that the party can walk past: route pulls 23 and 25 stand on the way and the references pass them mounted or under Shroud of Concealment.

## 3. Changes

- `BotDungeonRoute::WholePulls` (tested) and `BotPullApproachOrders::FindChain`: on a route run a chain holds its route pulls whole, and a creature no chain lists
  belongs to the chain of its route pull. `BotGatherCapacity::Choose` still cuts the gather to what the party survives.
- `BotShelterOrders::WindMeets`: the next route pull comes to the fight in the calm if the walk to it and on to the shelter nearest it ends before the wind
  (`BotShelterPlan::Leave`); while the party seeks shelter there is no overlap.
- `2026_12_21_08_characters_bot_gather_incoming_spike_winter.sql`: `other_spike` at +24 for seven creatures. Five runs, 5-17 fights a creature, scaled by 10% a level.
- Guide diff: route pull 22 left out. Its number stays unused.

`spikes.txt` also gives other values than the table for three creatures seeded from our own parties (Thornclaw Gatherer 0.81M against 0.52M, Keen-Eyed Striker 1.47M against
1.00M, Earthwhisper Tender 0.16M against 0.62M). They are left as they are: they decide the first stretch, which i1903fi owns.

## 4. The whole key

`projection.txt`. Medians of parts do not add up exactly.

| part | merged tree, s | this branch, s (10-90%) | width | share of the variance | source |
|---|---|---|---|---|---|
| before The Hoardmonger is pulled | 680 | 680 (602-773) | 170 | 24% | i1903ff: 640 (540-865), drawn as a triangle |
| The Hoardmonger | 249 | 249 (234-275) | 42 | 1% | reference 237, to +25%; lower end assumed |
| walk to route pull 16 | 19 | 19 (15-22) | 6 | 0% | `waits.txt` |
| route pulls 16 to 21 (22) | 980 | 561 (512-707) | 195 | 46% | simulated |
| to the Sentinel | 37 | 37 (26-53) | 28 | 1% | i1903eo, `waits.txt` |
| Sentinel of Winter | 228 | 228 (202-259) | 57 | 2% | 184-280, most likely 223 |
| to route pull 23 | 32 | 32 (29-37) | 8 | 0% | `waits.txt` |
| route pulls 23 to 27 | 368 | 317 (271-362) | 92 | 20% | simulated |
| to Nanea, Nanea, to Nalorakk | 134 | 134 | 41 | 3% | i1903eo, one-creature damage, `waits.txt` |
| Nalorakk | 227 | 227 (207-258) | 52 | 2% | 188-278, most likely 222 |
| **key** | **2953** | **2508 (2347-2710)** | | | |

- **In time without a death: no draw of 300.** Deaths it bears: none. The fastest tenth is still 426 s late.
- With the boss pulled at 540 s, the best end of i1903ff's range, the key is 2361 s.
- **Widest range**: route pulls 16 to 21. Next is the part before The Hoardmonger.
- **The number that narrows it**: the party's damage a second against the creatures alive. Its two values, damage on one creature and the exponent, move route pulls 16-27 by 178 and
  162 s between their outer deciles. Healing capacity moves them by 193 s, but only on its low side: above the median it saves 58 s.
- **Survival is not what keeps the key late.** With every gather and overlap accepted, route pulls 16-27 take 747 s against 856 s; with 25% more damage as well, 618 s.
- What in time would need: 1921 less 889 s to the boss's death (640 + 249), 143 s of waits and 534 s of bosses leaves 355 s for 1654M health after the boss, 4.7M a second.
  The +24 reference does 3.0-3.8M with eight or more alive. Our distance to it has two parts of about the same size:
  The Hoardmonger is pulled at 680 s in the drawn median against 271 s (409 s), and the valley, Enduring Winter and the Heart of Rage with their walks take 966 s against
  571 s (395 s). Neither alone brings the key in time.

## 5. What this cannot show

- Any +24 fight of ours after The Hoardmonger. The learned values come from the first stretch's creatures.
- The simulation: straight walks, no death, no cooldown or Bloodlust, every accepted overlap carried out, no loss of damage while the party shelters. The missing
  cooldowns and Bloodlust make ours look slower than it is, the rest faster. It was not checked against a recorded party in this stretch, as there is none.
- Whether a tank that fetches a pack in the calm comes back before the wind. `WindMeets` counts the walk, not the seconds the creatures need to follow.
- The spike of The Winter Squall is from parties in shelter. A member caught outside loses more.
- `WindMeets` and `FindChain` are server code without an offline test.

## 6. Checks

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903fl` | builds, boots, `running revision ok` |
| `tests/run-offline-tests.sh` in the builder | 738050 assertions in 481 test cases pass |
| `wow-sql-migration check --tree ... --stack i1903fl` | `verdict: ok`; the new file is in `updates`, its values read back |
| `DBErrors.log` against the boot of the merge alone, GUID counters removed | no new line |
| `did not pass Validate` / `Missing name` | 53 as on the merge / 0 |
| `tools/tests/bot-state-teardown.py --ref slice/i1903fl` | 0 findings |
| guide diff | `git apply --check` passes on the root repository; i1903ff's diff applies on top. Compiled only `--offline`, with i1903fe's compiler patch |

Merging: `slice/i1903fi` also has a characters file with id `2026_12_21_08` (another name) and moves the projection to `BotGatherProjection.h`; it reads the same `other_spike`.

## 7. What one combined party run can check

`DB` is its bots-events database, `RUN` its run id, the guide diff compiled in. Parties staged with The Hoardmonger dead answer all rows but the last.

| number | expected | command |
|---|---|---|
| seconds of each part, creatures alive | valley and Winter 512-707 s, Heart of Rage 271-362 s of route pulls | `after_clock.py ours DB RUN --level 24` |
| waits round the bosses | to the Sentinel 25-30, to Nanea 15-20 | `waits.py REF -- DB:RUN:24` |
| overlaps in Enduring Winter | at least two a party on route pulls 19-21 | `sqlite3 DB "select json_extract(payload,'$.route_pull'), count(*) from event where run_id=RUN and feature='pull' and type='leftover' and json_extract(payload,'$.result')='overlap' group by 1"` |
| The Winter Squall fought with other creatures | not alone for more than 20 s | `low_after.py` |
| learned spike of 250478, 241911, 245146 | 0.8M, 0.5M, 1.0M | `sqlite3 DB "select json_extract(payload,'$.entry'), avg(json_extract(payload,'$.other_spike')) from event where run_id=RUN and type='capacity' and json_extract(payload,'$.result')='incoming' group by 1"` |
| **damage on one creature and the exponent on these packs** | 0.83M, 0.61 | the `capacity` rows with result `learn`, field `curve` |
| forces at Nalorakk's death | 729 or more, 768 with every route pull dead | `observe SLICE logs --grep 'Mythic\+'` |
