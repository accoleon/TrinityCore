# i1903ix: the seconds between The Hoardmonger and the Sentinel of Winter (Den of Nalorakk, map 2825)

Base `slice/i1903it` fd713739ef5 with `slice/i1903iv` 8b18660ebd8 merged (d9c5cde8033). Measured in party run 7 (`slice/i1903im`) and party
run 8 (`slice/i1903it`, the base without i1903iv); reference 26582959 at +24. Creatures are spawn ids 12195xxx.

## Merge

- `BotGateOrders.h`, `BotOfferingOrders.h`: comments and signature combined.
- `CarryOutUse`: i1903iv's walk to a spawn beyond `GATE_ARRIVE_YARDS` is dropped. i1903io's hop names the spawn; out of the hop's search range it
  walks to the hop's source, the spawn itself. No case is left for the second walk.

## Left-out packs (`left-out.txt`, run 7 and run 8)

| pack | parties, run 7 | seconds | why | another way | the reference |
|---|---|---|---|---|---|
| 031-035 | 6 of 6 at +20, 5 of 5 at +24 | 29-44, 41-71 | the leg to route pull 18 finds no way round: `way_pull` at (4234,-5562) | none outside the aggro radii | ran past at 636-650 s with Stealth, two Saps, Prowl and Stampeding Roar |
| 022-024 | 4 of 6, 5 of 5 | 29-33, 35-42 | taken with 031-035 as the same way pull | yes, once 031-035 are drawn | the same run |
| 062-064 | vc, vd; wc | 27-54 | the walk back after route pull 21 (below); wc in the fight with 069-070 | not needed | passed at 780-788 s under Shroud of Concealment |
| 069-070, patrol | vc, vf on the walk back; vb, vd, wb, wc, wd in the Avatar's fight; wa taken along | 30-102 | as named | patrol: wait or fight | the same |
| 074-075 | va, vc; wa | 110-120 | vc taken along at 1475 s, va and wa in pull 21's fight | not searched | not fought |
| 039-040 | vc, wd | 25, 57 | aggro radius of the walk to route pull 18 | not searched | not fought |
| 073 | vb | 59 | added by a way pull | none found | not fought |

**The walk back** (`walk-back.txt`): the Sentinel's guide step opens after route pull 21; its first walk tick did not ask which of its 9 waypoints
lie behind the puller. 4 of 5 parties of run 7 and 6 of 6 of run 8 went from (4518,-5300) back to waypoint 5 at (4462,-5454) and returned: 71-126 s
from the pull's last death to the boss's pull, against 25 s for `ve`, whose step was open already.

## Stands of 5 s and more (`stands.txt`)

| row | where | seconds a +20 party |
|---|---|---|
| `shelter.leave` hold `wind_first` (Harsh Winds) | after pull 20 | run 7 vb 43, vc 30, vd 16, ve 21; run 8 vb 33, vc 15, vd 31, vf 26: about 18 |
| `pull.healer_hold` | after pull 20 | va 3, vb 6, vc 35, vd 42, ve 14, vf 45; +24 wa 73, wc 160 |
| `patrol_wait` off_route, 069/070 | after pull 20 | ve 51 |
| `lead.regroup`, healer hold and walk before route pull 18 | (4265,-5614), all parties | 14-31 with the walk (regroup 7-10, healer 3-8) |
| recovery, wipe | both | mean 24 and 59 |

Healer mana (`refmana.txt`): the reference pulls 18-20 at 86 %, 21 at 70 %, 22 at 69 %, the Sentinel at 78 % and is never under 53 %. Ours holds at
14-62 %: the holds follow the damage taken, not the gate.

## Ranking (estimate before the build, seconds a party)

| rule | +20 | +24 | built |
|---|---|---|---|
| no walk back after route pull 21 | about 74 in 10 of 11 parties | not reached | yes |
| a gather a way pull ends begins again, the way's pack in it | 35-45 | 35-45 | yes |
| the untouched pack of a way pull is left standing | about 30 in 4 of 6 | about 39 in 5 of 5 | yes |
| a gather goes on to the next route pulls inside the bound | 25-35 | 25-35 | yes |
| while held for the wind, walk to the farthest shelter reachable in time | 8-10 | - | no |

A search for the one pack that opens a closed way was built, never opened one (8 of 8 "none without") and was removed again (87c9e85011e).

## Waves (`stretch-waves.txt`, `wave-parties.txt`, `rules.txt`, `division-wave*.txt`)

Staging: `i1903ho/den-key20.stage` and `i1903ea/den-key24.stage`, then `.bots afterboss <tank> 3207` in the running key (i1903iu's
`after-hoardmonger.stage`), carry off, `GatherMaxCreatures = 10`, `GatherLearn = 0`, `Bot.Dungeon.KeystoneForces = 0`. A first staging with the
forces lane on was discarded: the staged kills credit no forces and the lane added 181 of them in packs. Not the same as an organic run: cooldowns
are reset at the start, route pulls 16-17 take 200-366 s (organic 108-125 s), and the Sentinel's step is open from the start, so the walk back
shows only in the parties from the key's start. The base was not waved beside it (no one-line switch); runs 7 and 8 are the comparison.

| +20 | runs 7 and 8 | waves |
|---|---|---|
| route pulls 18-20, seconds | median 338, 276-572, 12 parties | median 262, 233-574, 16 parties |
| pull 20 to the Sentinel's pull, parties that pulled him | median 612, 306-704, 11 of 12 | median 283, 219-589, 13 of 16 |
| The Hoardmonger's death to the Sentinel's pull | median 1037, 735-1173, 11 of 12 | from the key's start 600 and 646; staged median 884, 701-1064, 11 of 12 |
| pull 21's last death to his pull, from the key's start | 71-126 (10), 25 (1) | 26 and 19 |
| parties with a wipe between 18 and him | 7 of 12 | 6 of 16 |

Mean seconds beyond the reference at +20: pulls 18-20 212 and 234 (runs 7, 8), 172 (wave 1), 125 (wave 2); pull 20 to him 316 and 412, 163 and 240.

| +24 | runs 7 and 8 | waves |
|---|---|---|
| route pulls 18-20, seconds | median 488, 382-644, 10 parties | median 582, 412-865, 8 parties |
| wipe within 180 s of route pull 20's first gather | 4 of 10 | 6 of 8 |
| pulled the Sentinel | 0 of 10 | 0 of 8 |

The +24 wipes of the waves are in route pull 20 or 21 with the Avatar of Determination, none in a gather the new rules changed. `avatar.txt`: the
gather of pull 20 has the same size (4-7), healer mana (95-100 %) and cooldowns as in runs 7 and 8. Why more of them wiped there is not known.

Rules fired (`rules.txt`): in wave 2 the gather began again in 10 of 10 parties, 022-024 were left standing in 8 of 8 whose way pull held them, and
the way was not closed by them again.

**Key's start to The Hoardmonger's pull**: 560, 579, 743, 807 s (median 661) against i1903iv's median 544 (440-898, 8 parties). Not shown to hold.
`db` and `dd` lost 271 s and 140 s to recoveries after a member's death; none of the new rules has a row before route pull 18 in these parties.

## Long cooldowns with one or two creatures alive (`cdcount.txt`)

The reference begins 62 of 336 there, +20 635 of 2523, +24 999 of 3203. Its seconds with one or two alive are 252, ours 434 and 609 a party: 0.25,
0.24 and 0.27 begun a second. Not far higher by time; the count follows the longer tails. Most: Outlaw 271877, 51690, 13750, Arms 446035, 107574.

## Checks

| check | result |
|---|---|
| offline tests, new directory `/build/ix-tests-2`, on 87c9e85011e | 749768 assertions in 769 cases pass |
| `bot-state-teardown`, `bot-event-log-schema` (`--ref slice/i1903ix`) | 0 failing (run on aae44ecc127) |
| `wow-sql-migration check` | ok, 0 pending; no SQL in this slice |
| boot of 87c9e85011e | FATAL 0, ASSERT 0, `Missing name` 0 |

87c9e85011e itself was booted, not waved: it only removes the search that never acted.
