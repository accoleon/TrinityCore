# i1903ep: the offerings before The Hoardmonger are shared out among the party

Offline work: no party ran on this code. The branch holds `slice/i1903ea` (7365d0af4d3), `slice/i1903eg` (dd04ed98f00) and
`slice/i1903eo` (cd802626c4a).

## The reference

`ref-offerings.txt` (`ref_offerings.py`) lists every use of the 24 stored timed runs, `ref-urns.txt` (`ref_urns.py`) the urns.
The runs from +21 up; seconds are from the first Apples cast to The Hoardmonger's pull:

| run | berries by | incense by | gathers begun in a fight | urns placed by | first to last urn s | last urn to pull s | first Apples to pull s | of them nobody fights s |
|---|---|---|---|---|---|---|---|---|
| 22980036 +21 | Subtlety, 27 yd from the tank | Holy, 59 yd | Holy apples (begun again 4 s later) | Holy | 19.9 | 9.6 | 52 | 12 |
| 27700909 +22 | Havoc, 21 yd | Arms, 45 yd | Guardian and Havoc apples | Havoc, Arms | 49.8 | 16.8 | 88 | 19 |
| 27681167 +23 | Subtlety, 36 yd | Arms, 48 yd | Elemental and Holy apples | Holy, Elemental | 14.1 | 13.3 | 44 | 14 |
| 26582959 +24 | Restoration, 51 yd | Feral, 68 yd | none by its user; 4 of 5 fight at the first | Restoration, Feral | 14.5 | 14.9 | 51 | 13 |
| 27596246 +25 | Subtlety, 28 yd | Frost | Arms apples (begun again 5 s later) | Guardian, Subtlety, Arms, Restoration | 23.4 | 12.8 | 49 | 23 |

- The tank keeps fighting or walking while one to three members gather, each at another spawn, 32 to 145 yd from it. In +24,
  Restoration is at the south barrels, Feral at the pool 105 yd from it, and Outlaw and Arms gather in the north 16 to 20 s later.
- The first urn is filled while members still gather: in +24 the counter on the video reads 4/6 when placing starts.
- The healer does many of the uses (+21 and +24 most of them).

**What a use needs.** Gather Berries 1239001 and Gather Apples 1239300 have a 3 s cast, Fishing 1239040/1239227 a channel of up to
22 s, Placing Offering 1239490 2 s, Burn Incense 1271538 4 s. No attribute forbids a start in combat, and the runs start gathers in
combat. The interrupt flags hold movement, damage and entering combat: the +21 and +25 apples begun in a fight were begun
again after it (consistent with a broken cast, which the log does not state), the +22 and +23 ones were not. Warcraft Logs does not
log the end of most gathers. One Fishing took about 17 s, inferred from one stand and the counter on one video.

**The urns' stage.** `ref-urns.txt` counts the gathers known when each urn is filled. From +21 up three or four are known at the first
urn, and Fishing (at most two) is not logged, so urns take offerings before 6/6. Our script spawned the urns at 6/6 only.

## The change

- **Script** (`instance_den_of_nalorakk.cpp`, `den_of_nalorakk.cpp`): the urns stand from the first offering, and one takes an offering
  only while the party holds one that is not placed. The logs show filled urns from three gathers on. That they stand from the *first*
  one, and that each takes one held offering, is an assumption. Six gathers and six urns are still needed.
- **`bot_dungeon_gate_stage`** (`2026_12_21_06_characters_bot_dungeon_gate_stage.sql`): which uses gather, which spend, the world state
  that counts them, and whether a use calls a creature. The guide compiler does not write this table.
- **`BotGateRules`** (pure): `SpawnsWanted`, `LossOf`, `ShareOut`, `ErrandBoundMs`. **`BotGateOrders`** shares the wanted spawns out
  every 500 ms, one order a member. An order ends when its member dies, fights more than what is left of the last pack, is
  controlled or busy, when the way is no longer clear, or at its bound (twice the walk and 15 s); the spawn is then free again. A gate
  that is done cancels the open ones. A real player gets none.
- **No spawn too many**: the open uses and the puller's own spawn count against what the gate wants. In i1903dd run 5, party xa walked
  19 s to a further barrel after its sixth urn.
- The puller's own choice is still `BotOfferingOrders::Pick`, which weighs the fights on the way. The errands do not weigh healing:
  they take only spawns whose way there and back passes no creature's reach.
- **The incense** (`BoonUserLeaves`): within 40 yd its user leaves so that the cast ends as the puller arrives. A farther boon is
  i1903eo's fetch.
- **One way to be away**: `Gates.Away` and `BotPrepOrders::TrackAway` replace i1903eo's `Gates.BoonAwayUser` and serve both lanes, with
  its rule (`FetcherAway`: back within 40 yd of the puller, or 90 s after the order).
- The gate and boon lanes ask `FightsBesidesLeftover` where they asked `IsInCombat()`, i1903eo's condition on the puller included. The
  fetcher's own hold (`BotBoonOrders::HoldsBot`) and stall clock still ask `IsInCombat()`.

Where this leaves the starting design: the healer takes part (last in the order; it gathers only within 40 yd of the puller and
not while the puller fights), because the reference healers do. During the route's pulls an errand may cost its member at most 40 yd
of detour, so a member is not sent across the map as the +24 Feral is. The Berry Bush, which calls a Keen-Eyed Striker, is asked only within
60 yd of the puller. No bot begins a gather in a fight other than against a leftover.

## The replay

`replay.py` moves five members from the first offering each recorded party chose after its route, with the uses it made, and keeps the
recorded wait from the last urn to the gate's end. Mean seconds per party:

| run | parties that reached the offerings | recorded walk + click | replayed | saved | saved if the Berry Bush was taken on the way |
|---|---|---|---|---|---|
| i1903dd run 5 | 18 of 18 | 140 | 82 | 58 | 74 |
| i1903dd run 5, 28 yd | 18 of 18 | 140 | 105 | 36 | 51 |
| i1903df run 2 | 4 of 9 | 52 | 40 | 11 | 23 |
| i1903df run 2, 28 yd | 4 of 9 | 52 | 44 | 7 | 21 |
| i1903df run 3 | 5 of 9 | 35 | 47 | -12 | -3 |
| i1903df run 3, 28 yd | 5 of 9 | 35 | 48 | -13 | -4 |

The first version of the replay used a 28 yd reach round each creature's spawn point and gave the i1903dd row marked "28 yd". That
reach also blocked 42 ways the server had priced as free (`replay-reach.txt`), so I lowered it to 22 yd and took creatures off a way the
same party had walked free. This was done after seeing the first result, and the second part uses what the party found out later; read the
two i1903dd rows as a range, not the lower one as a correction.

- In i1903dd run 5 one party (xe) is slower in the replay in both columns; yg, whose recorded 262 s are the highest, gives 200 s of the
  summed saving.
- The i1903df runs say little: no party there placed an urn, most gates end `failed`, and in run 3 two parties had gathered during fights
  or walks that the recorded seconds do not count, so the replay reads slower than the record.
- Assumed: straight ways at the measured speed, 1 s a gather and 2.5 s an urn, all members free and beside the puller at the start.
- Not shown: fights an errand wakes, a healer's absence, orders lost and given again, uses during the route's pulls (only the
  last column guesses at one), the boon, and whether the bots carry the orders out at all.

**Against the goal**: the reference parties have 12 to 23 s in which nobody fights between the first Apples and the pull. The replay
leaves 66 to 105 s, so it does not show the goal met. What is left is mostly walking after the route: the reference gathers the south barrels and
the pool while the tank finishes its pulls.

## Checks

Run in the slice after the merges:

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903ep` | builds, boots, runs the tree's HEAD |
| `wow-sql-migration check --tree ... --stack i1903ep` | `verdict: ok`; the `updates` row of `2026_12_21_06_characters_bot_dungeon_gate_stage.sql` is `RELEASED`, the table holds six rows |
| `bots navlinks reload` | `Map 2825: gate of boss 241812, world state 921911 >= 1, 6 spawn entr(ies).` and `Map 3004: gate of boss 257361, world state 31579 >= 100, 1 spawn entr(ies).` |
| `DBErrors.log` against the i1903eo slice's boot | no line differs |
| `Validate` lines of `Server.log` against the same | only the script validation time differs |
| `tests/run-offline-tests.sh /tmp/i1903ep-t` | 719381 assertions in 414 cases pass |
| `tools/tests/bot-state-teardown.py --ref slice/i1903ep` | 19 findings, the same as `slice/i1903eo` (15 on `slice/i1903eg`) |

`BotGateRules` and `BotDungeonPrepRules` have the order rules' tests. The cancelling of open orders when the gate is done, and the
walk and click themselves, are server code without a test.

## What a combined party run can check

`DB` is that run's bots-events database, `RUN` its run id.

| number | i1903dd run 5 | expected | command |
|---|---|---|---|
| offering walk + click, mean s per party | 140 | 66 to 105 | `cd docs/evidence/i1903eg && python3 split.py DB RUN` |
| errands issued, by member | none | several per party, none by the tank | `sqlite3 DB "select guid, json_extract(payload,'$.leads'), count(*) from event where run_id=RUN and subsystem='Group' and feature='gate' and type='errand' group by 1,2"` |
| uses by result | - | `used` 12 a finished gate, never more | `sqlite3 DB "select json_extract(payload,'$.result'), json_extract(payload,'$.reason'), count(*) from event where run_id=RUN and feature='gate' and type='use' group by 1,2"` |
| gates given up | - | no `no_spawn_left` | `sqlite3 DB "select type, json_extract(payload,'$.reason'), count(*) from event where run_id=RUN and feature='gate' and type in ('done','failed') group by 1,2"` |

Also to look at: a death or a new fight within 10 s of an `errand` row of the same member, and whether an urn is placed before
Offerings Acquired reads 6/6.

## Open

- Fishing gives its offering at once here; the one reference sample took about 17 s. Not changed.
- Nanea's line 297472 plays before 6/6 in the +24 video; ours was not changed.
