# i1903fu: a stand clear of patrols, and the Berry Bush asks the projection

Offline work: no party ran on this code. The branch is commit 1128125bf53 of `slice/i1903ea` plus the change below. Recorded numbers are from i1903dd run 5
(18 parties at +24, `RAW-WINDOWS.md`), recorded before i1903ff's wait for patrols. Everything after that is a replay or a projection.

## The patrol 11000565 (Spirit of Hunger 245855)

It walks path 24585501 (`patrols.tsv`) at 2.5 yd/s: (4194,-5152) - (4168,-5133) - (4161,-5116) - (4162,-5091) - (4167,-5071) and back, with a pause of 5.3 s at each end;
one lap is 87.3 s. The aggro radius of the server is 5 yd, 7.5 yd centre to centre with both combat reaches. The 18.5 yd of the earlier replays
(i1903dc, i1903ff) is the planning distance, not aggro, so i1903ff's "at most 9 of 18" rested on a wrong distance.

13 of the 18 parties engaged it, 14 times (`engagements.txt`: every member's place at each engagement; it also lists the excluded parties xj and yj):

| cause | parties | after i1903ff's wait |
|---|---|---|
| a member walks into it: on the way to route pull 11 (yh, yi, ya; ye by the Arms Warrior's Heroic Leap 52174) or to an offering after route pull 12 (xe, xf, xg, ye again) | 8 | about 3% of the walks still meet it: the wait keeps 8 yd for a contact at 7.5 and takes the last member to be 12 yd behind, recorded 12-34 yd |
| area damage from the stand hits it: Acid Rain 378597 (xd, yb, xa), Harmonic Surge 1271011 (yg, 18 yd), Rampant Ferocity 391710 (yd, 15 yd) | 5 | unchanged: this is what remains |
| pulled by the picker (xc) | 1 | gone |

Why the stand was there: the hold spot for the formation 11000608 was its head's own point (4165,-5153), 17.8 yd from the path. It counted as clear because
sight was tested from the one nearest point of the path only, and the distance asked was aggro, not the reach of area damage. Two of the five tanks then stopped 10 and 13 yd
short of the spot, on the patrol's side.

## The references

- No stored run at +16 to +25 fights 11000565; six runs at +4 to +15 hit a second Spirit of Hunger on its south half at 116-157 s (`../i1903dc/ref-spirits.txt`).
- Run 26582959 (+24) walks past it at 116-118 s and stands at (4129.5,-5124.2) from 122 s, 31 yd from the path. It avoids it.

| | avoid | take it with the pull (joins at 15 s) |
|---|---|---|
| the formation 11000608 | 42 s | 71 s |
| route pull 11 / route pull 12 | 80 / 63 s | 91 / 79 s |
| route pulls 10-12 together | 122 s, all live | 130 s; at 204k healing a member other than the tank dies at 27 s, at 245k and 290k all live |
| enemy forces | the route has 773 of 729 without it (`../i1903d/README.md`) | 25 more, not needed |

Avoiding it is better in seconds and in survival, and its forces are not needed.

## Changes

- `BotPatrolRules.h` (pure, tested): `StandReach`, `FirstReach`, `PickStand`, `Roams`, `PlaceAt`.
- `BotPatrolOrders::WatchOf` / `ReachedAt`: every waypoint patrol outside the pull, on its own clock, over the projected fight. A stand keeps 33 yd from it: the tank up to
  12 yd short of the stand, area damage 18 yd from the tank, 3 yd margin. A creature whose walk stays within 10 yd counts as standing (the Thornclaw Gatherers). Keystone runs only.
- `BotDungeonMgr::PickHoldSpot`: a spot a watched patrol comes near is refused; with none left the nearest free point within 25 yd of the head is taken, else the spot reached last.
- `BotPullApproachOrders::MakePlan`: a gather's `party` stand, or the place of the last draw of a `tank` stand, moves the same way (rows `stand_patrol`, `stand_patrol_none`).
- `BotPatrolOrders::Joiners`: the gather projection tests the place of the fight, not the pack's centre, and counts a patrol only when no free place is near. For route
  pulls 10-12 the centre lies on the patrol's path, so the patrol was counted although the fight is 41 yd away.
- `BotPatrolOrders::WalkHolds` / `WalkMeets`: 10.5 yd and the last member's real distance (12 to 30 yd).
- Berry Bush: `BotGatherCapacity::FitsCalled`, `BotGateRules::CallsNow`, column `bot_dungeon_gate_stage.calls_entry` (migration `2026_12_21_10`).

No guide change: the rule finds a stand for every pull below, so there is no guide diff.

## Stands the rule changes (`stand-replay.txt`)

| route pull | patrol | moved |
|---|---|---|
| 11 (formation 11000608) and 12 | 11000565 | 15 yd (5-20 by the patrol's place) |
| 2, 3, 5, 6, 8, 9, and the guide's `party` stand (4303,-5033) of chain 12 | Spirit of Hunger 11000504 of route pull 7, only while that Spirit is not in the gather | 5-25 yd |
| 20 and 21 | 12195069 | 25 yd |

The move of the guide's own stand of chain 12 is the one to watch: it is a place taken from the references.

## Before and after

| | before i1903ff | i1903ff | this branch |
|---|---|---|---|
| recorded tank places at the formation within 18 yd of the patrol, fight of 45 s | 92% | 92% | 0% |
| walks that meet it | 22-28% | 3% | 0% |
| parties of 18 that engage it, median (10th-90th) | 11 (9-14), recorded 13 | 7 (4-10) | 0 (0-0) |
| The Hoardmonger's pull, s | 634 (590-688) | 630 (586-684) | 622 (585-674) |
| by 638 s | 54% | 58% | 66% |

The second starts from i1903ea's 619 (551-709), drawn as a triangle, and adds 8-50 s for an engagement, the waits and 3 s of longer walk; read the differences, not the
absolute seconds. **0 of 18 is what the model gives, not a forecast**: it was built on the same recorded fights, on flat ground.

Deaths in the projection of the moved stands' fights (median party, healing 204k, 245k, 290k): none for tank or healer, with the stand kept or moved 10 yd (1-2 s longer).
With the patrol in it, only route pulls 10-12 at 204k lose a member. i1903fi's 939 recorded gathers were not replayed: their creatures do not change with the stand.

## The Berry Bush

Each bush gives one of the six offerings (world state 28803); eight spawns can give one, so no single bush is needed. On our server the use summons a Keen-Eyed Striker
245752 that attacks the user (24.5M health, about 26 s alone in the projection, 33 s recorded).

**The references do not fight that Striker at high keys** (`ref-bush.txt`). It stands at the bush before the use. Every run from +19 to +25 puts it under Sap 6770 or Imprison
217832 at 19-23 s, takes the berries at 24-27 s and leaves; no damage on it. Runs up to +18 mostly fight it. The use falls in the first gather (route pulls 1-8).

Until the gate leads the walk the use now waits for a fight the party lives through with the Striker in it, at its health and healing of that moment; otherwise the timing is as before
(row `Group.gate.called`, `fits` or `waits`). The rates of 245752 are copied from 241816, which has the same health modifier and Razor Dive. In the projection the
Striker changes the result once: route pulls 1-6 at 204k healing with the Striker at 30 s end in the tank's death at 114 s. All 17 creatures of route pulls 1-8 fail with or without it.

## What this cannot show

- Ground, walls and sight at the moved stands: the replay is flat; the server tests them.
- Whether the tank reaches a stand 15-25 yd behind the pack; the replay shifts the recorded places by the stand's move.
- The Heroic Leap ahead of the party, and area damage at a stand while the pack is still being drawn.
- How often the bush waits, and what a late use costs.

## Checks for one later combined party run

| number | recorded | expect | command |
|---|---|---|---|
| parties that engage 11000565 | 13 of 18 | clearly under i1903ff's 7 | `sqlite3 DB "select count(distinct json_extract(payload,'$.group')) from event where run_id=RUN and feature='pull' and type='engaged' and json_extract(payload,'$.spawn_id')=11000565"` |
| stands moved, and none found | - | `beside_head` at route pull 11; few `stand_patrol_none` | `sqlite3 DB "select type, json_extract(payload,'$.result'), json_extract(payload,'$.beside_head'), count(*) from event where run_id=RUN and feature='pull' and type in ('hold_spot','chain') group by 1,2,3"` |
| waits for a patrol | - | mean 2-3 s, longest under 20 | `sqlite3 DB "select json_extract(payload,'$.result'), avg(json_extract(payload,'$.waited_ms')), max(json_extract(payload,'$.waited_ms')) from event where run_id=RUN and feature='pull' and type='patrol_pass' group by 1"` |
| the bush's answers | - | mostly `fits` | `sqlite3 DB "select json_extract(payload,'$.result'), count(*) from event where run_id=RUN and feature='gate' and type='called' group by 1"` |

## Reproduce

`sh ../i1903fi/build.sh`, then `python3 stand_replay.py`; `python3 ref_bush.py`; `python3 extract_stands.py <unpacked archive> > stands.json`.
