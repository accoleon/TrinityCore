# Den of Nalorakk: from The Hoardmonger's death to Nalorakk's (item 1903)

An offline run: no party was staged. Reference: raider.io 26582959 (+24, Warcraft Logs `Rq8vjW6TXLaMwYPA#1`, clear 1638 s of 1921). Every
other logged run that reaches Nalorakk is used for the scripted waits. Ours: the ten parties of the archive that went past
the Sentinel of Winter; **all ten ran +2**, on older builds (`RAW-WINDOWS.md`). No +24 party has gone past The Hoardmonger.

| file | what |
|---|---|
| `ref-timelines.txt` (`ref_rest.py`) | +24, +25, +23, +22, +21, +19: every fight and gap, creatures, forces, damage, the tank's walk |
| `ours-timelines.txt` (`ours_rest.py DB RUN`) | the same of our ten parties; `--detail` lists the bots' decisions in each gap |
| `ref-scripted.txt` (`ref_scripted.py`) | 19 logged runs: arrival at the trial, Nanea's fight, her defeat to Nalorakk's first action |
| `ref-trial-distance.txt` (`ref_trial_distance.py`) | the same runs: seconds from the first member within D yards of Zul'jarra to Nanea's first event |
| `projection.txt` (`projection.py`) | the fight time at our +24 damage rate |

The readers run with `uv run --no-project --with click python3 <file>`.

## What cost our parties time

The reference spends 81 s out of combat in the 1138 s of this stretch (+19 to +25: 81-127 s). The eight +2 parties
that killed Nalorakk spent 418-707 s (rj and nj did not kill him).

| cause | seconds per party | where | now |
|---|---|---|---|
| The second Warding Incense: the boon pick and route pull 16 are decided in one tick at The Hoardmonger's death, so the party fights in the valley first, then all five walk back to spawn 11000612 and return | 112-152, every party | `BotBoonOrders.cpp` `Decide` | one member fetches it alone, the puller goes on |
| The guide walk turns back to a waypoint already passed, for a creature the route walks past (Terra Rumbler 12195039) or because the last fight ended between two waypoints | 30-147 | `BotDungeonMgrGuideWalk.cpp` `AdvanceGuidePath`, `WaypointWalkClearTrash` | neither turns it back on a route run |
| Shelter in Enduring Winter: before route pull 21 the tank waited for a calm long enough to walk 122 yd to the pack and 122 back | 41-57 (yj, rj, vj, kj) | `BotShelterOrders::LeaveHolds` | the way out ends at the shelter nearest the pack |
| Nanea beaten but still hostile: the blow that beats her starts the combat again, so the party stays in combat, her pack counts as alive for 24 s, and the pre-pull phase waits 12 s more and is then aborted | 35-37 against the logs' 25-28 | `den_of_nalorakk.cpp`, `BotPrepOrdersPrePull.cpp` | she turns friendly; the countdown ends as Nalorakk turns attackable |
| Nanea's intro starts with a member 30 yd from Zul'jarra | 2-3 | `boss_nalorakk_loa_of_war.cpp` | 50 yd |
| g69 (11000642-645) spawned under the floor: `unreachable`, falls, regroups | 30-280 | spawn data | already in the merged tree (z -27.4, read back) |

Not a problem: route pull 15 (11000591) is dead before The Hoardmonger in all parties of i1903dd; the pyre and the hub take 19-30 s
against the reference's 27; the Water Door and Cave Door open without a wait.

## Scripted events against the logs

- **Trial intro.** Our lines take 10.2 s (85315 3.8 s + 85316 6.4 s). At 30 yd the logs leave 0 s (+2), 2.2 s (+25), 7.2 s (+22),
  7.6 s (+18) and 8.3 s (+12): the event starts farther out. At 50 yd every run leaves 12.0 s or more and six of the 19 lie within
  12.0-15.0 s, the lines plus the first hit. The positions are those of logged events, so the distance is an estimate.
- **Nanea to Nalorakk.** Logs: 25.3-28.3 s in 17 of 19 runs. The +25 and +21 runs take 38.7 and 36.7 s (the +25 party fights g70 in between). Ours: 25.2 s to
  attackable. The conversation's length stands.
- **Nanea's Enemy Forces.** Criteria 117123 (KillCreature 244889) gives 35 under the dungeon's criteria tree 224224. She is beaten, not
  killed, so our server gave none. She now counts when beaten.

## Enemy forces

729 are needed. The merged route holds 801, 35 of them Nanea's. Without the credit it was 766: a party that skipped
more than 37 forces of route pulls would have ended Nalorakk with the key still open. Order: 184 before The Hoardmonger, 367 to the
Sentinel, 250 in Heart of Rage (Nanea included). The reference ends on 764, without g67 and g69 (37 forces). No pull beyond the route is needed.

## Steps

Seconds. "Ours +2" is the range of the ten parties; "expected" is this tree at +24. Fights are in the next table.

| step | reference +24 | ours +2 | expected | difference and cause |
|---|---|---|---|---|
| Hoardmonger's death to the first hit of route pull 16 (about 200 yd) | 9 | 8-13 | 13 | +4: 8 yd/s against 12-14 |
| the second Warding Incense | 0 (the shaman burns it alone, cast at 516.2 s) | 112-152 | 0 | the Feral is away about 50 s: 92 yd out, 4 s cast, 295 yd back to the valley |
| valley to Enduring Winter (130 yd) | 10 | 13-20 | 16 | +6: speed |
| between pulls 18, 19, 20 | 0 (one stand) | 20-60 | 15 | +15: three pulls instead of one; walk holds of 10 s (`lead.regroup hold=walk`) are the readiness rules' |
| to route pull 21 (122 yd) | 13 | 10-57 | 17-36 | the wind: 17 with 26 s of calm left, else until the next calm |
| pull 21 to 22, The Winter Squall | 0 | 15-35 | 20 | +20: pulled one after the other |
| to the Sentinel (140-190 yd) | 0 (pulled with the last pack alive) | 32-147 | 25-30 | +25: the walk and the 5 s countdown |
| Sentinel's death to Heart of Rage | 27 | 19-30 | 25 | 0 |
| g67, g68, g69 | 12 (ridden or Shrouded past) | 50-300 | 40 | +28: three packs pulled; g68 alone is on the reference's path |
| to Nanea, her intro | 0 (pulled with the last pack) | 25-35 | 15 | +15 |
| Nanea beaten to Nalorakk pulled | 10 (26 s pass, 16 of them still in combat) | 35-37 | 25 | +15: idle, but the clock's time is the same |
| **sum** | **81** | **418-707** | **211-235** | |

Fight time (`projection.txt`): the health the reference removed, at our rate. ONE = 0.97 M/s on one creature is the pooled rate of
i1903dg runs 5 and 6 at +24. The capacity model fits exponent 0.66 over the creature count; the pooled rates of whole pulls rise with about 0.4.

| part | health, M | reference s | ours, exponent 0.66 | ours, 0.4 |
|---|---|---|---|---|
| valley | 374 | 116 | 82 | 151 |
| Enduring Winter, pulls 18-20 | 468 | 124 | 88 | 172 |
| pulls 21-22, The Winter Squall | 427 | 265 with the Sentinel | 137 | 217 |
| Sentinel of Winter | 178 | 223 | 184 | 184 |
| Heart of Rage g70-g72 | 249 | 157 with Nanea | 88 | 134 |
| Loa Speaker Nanea | 65 | 97 | 67 | 67 |
| Nalorakk | 182 | 224 | 188 | 188 |
| **sum** | 1943 | 1059 in combat | **835** | **1113** |

**Projected total from The Hoardmonger's death: 1046 s to 1348 s** (reference 1138). The key is in time when The Hoardmonger dies before
875 s in the first case and 573 s in the second (reference 507 s). 0.4 is what our pulls measured, 0.66 needs packs of the
reference's size.

Assumptions: no death (each costs the key's 15 s and the run back below); every route pull is gathered at the reference's size; g67-g69's
health (not in the reference's damage) is left out, about 10-20 s; the bosses' damage rate is that of one-creature trash pulls; reaction
to mechanics costs what it costs on trash; both bloodlusts are left out, which favours the reference.

## Deaths

The run back is long and only the Waystones shorten it (yards along the guide's walk points):

| checkpoint | to |
|---|---|
| Waystone 912192 (after The Hoardmonger) | valley 169, Enduring Winter entry 484, middle 600, upper 696, Sentinel 876 |
| hub Waystone 912193 | stairs 136, g69 236, g70 341, g71-g72 410, Nanea 504, Nalorakk 534 |

A death without a battle resurrection in upper Enduring Winter costs about 90 s of walking at 8 yd/s.

## Changes

- `BotBoonOrders`: a boon more than 40 yd from the puller on a route run is fetched by one member (not the puller, not the healer) through the
  puller's pulls and fights; `PartyGathered` leaves it out until it is back within 40 yd, at most 90 s. With no such member the party walks as before.
- `AdvanceGuidePath`, `WaypointWalkClearTrash`: see above. `BotDungeonPrepRules::WaypointBehind` needs a complete navmesh path.
- `BotShelterOrders::LeaveHolds`, `BotShelterPlan::Leave`.
- `InstanceScript::GetBotBossAttackableInMs`, `BotPrePull::AwaitsBoss`: the countdown on a boss that turns attackable at a known moment.
- Den of Nalorakk scripts: Nanea friendly and credited when beaten, trial range 50 yd.
- No guide change, no new SQL file; `2026_11_14_02_characters_bot_boss_event_cast.sql` is regenerated (line numbers).

## What one combined party run can check

Stage at The Hoardmonger with the route pulls before it done, +24, and end at Nalorakk. `DB` is the run's archive.

| number | expected | command |
|---|---|---|
| the incense | `at=fetch`, then `used` by a member within 40 s of the kill; the puller's pull 16 in between | `sqlite3 DB "select t,type,payload from event where subsystem='Group' and feature='boon' order by t"` |
| out of combat, valley to the Sentinel pull | 110-140 s | `ours_rest.py DB RUN --level 24` |
| out of combat, Heart of Rage to Nalorakk | 105 s or less | the same |
| turning back | no `path_kept` row naming a creature off the route | `... where type='path_kept'` |
| shelter | no `hold` row over 25 s before route pull 21 | `... where feature='shelter' and type='leave'` |
| Nanea to Nalorakk | `prepull` `started`, no `settling` or `aborted`, pull 25-26 s after her defeat | `... where type='prepull'` |
| the key | `Mythic+` completion line in `Server.log`, forces 729 or more | `observe SLICE logs --grep 'Mythic\+'` |

## Not shown offline

That the fetching member survives alone and the party holds pull 16 without it for about 30 s; that the tank reaches the shelter nearest a
pack while fighting; the new paths on the live navmesh; Nanea's credit and the key's completion (no archived party has a completion row:
telemetry writes none, and the +2 runs ended on their own full-clear rule); every projected second above.
