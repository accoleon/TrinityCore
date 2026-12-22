# i1903ex: the seconds from the key start to The Hoardmonger

Offline work: no party ran on this code. The branch holds `slice/i1903ep` (0ae53a0c0f6), `slice/i1903ea` (9ac5fad7b0e) and the overlap rule below.
Everything about our parties is from archives recorded before those merges; everything after "merged" and "this branch" is projected.

## Where the seconds go

`clock.py` measures ours and the reference on one definition (`ours-*.txt`, `ref.txt`; summons and creatures under 0.5M damage left out).

| mean per party | s | nobody fights | fight | 1 creature alive | 2 | 3-4 | 5-7 | 8 or more |
|---|---|---|---|---|---|---|---|---|
| i1903dd run 5, 18 parties | 1198 | 295 | 902 | 304 s, 0.66M/s | 135, 1.00 | 317, 1.59 | 118, 1.67 | 30, 0.78 |
| i1903df run 2 / run 3 / i1903dg run 5 | 1096 / 959 / 678 | 298 / 178 / 133 | 797 / 781 / 544 | 194 / 244 / 192 | 153 / 134 / 85 | 267 / 281 / 183 | 114 / 78 / 68 | 69 / 44 / 16 |
| reference 26582959, +24 | 270 | 36 | 234 | 1 | 7 | 11 | 23 | 192, 3.71 |
| five timed runs, +21 to +25 | 263 | 46 | 217 | 8 | 11 | 23 | 61 | 114, 4.43 |

- The largest loss is not a hold: 439 of our 902 fighting seconds have one or two creatures alive (reference runs: 19 of 217). 394 of them lie in stretches of
  10 s and more of the same one or two creatures (`low-alive-*.txt`); Spirit of Hunger 245855 is the lone creature for 151 s.
- i1903df and i1903dg mostly end at the gate's failure or the log's end, so their seconds are not times to the boss. The i1903dj parties were staged at the boss
  (`ours-i1903dj-run4.txt` is kept for completeness; its clock is not a run from the key start).

**Holds** (`holds.txt`, i1903eg's `split.py`, i1903dd run 5, s per party): offerings 140, walk to the pack 33, wipe 30, incense 18, key start 17, top-up 16,
healers' mana 15, dead member 11, loot 10, no decision 8, patrol 3, regroup 0.

**After route pull 12** (`after12-i1903dd-run5.txt`, median of the 16 parties that cleared it and reached the boss): cleared at 712 s, the boss at 1105 s, so 374 s between
the two (medians of each column), 176 of them fighting. Every party fights the same creatures there one fight after another:

| fight | s | why | reference |
|---|---|---|---|
| Keen-Eyed Striker 245752 alone | about 33 | the Berry Bush use calls it | no hit on 245752 in five timed runs; berries are gathered at 21-22 s, during the first gather |
| 2 Earthwhisper Tenders + 2 Thornclaw Gatherers | about 62 | they stand at Barrel 11000453 | carried into the boss |
| Spirit of Hunger 11000593, alone or with route pull 14's pack | about 60 | it stands 4 yd from Salmon Pool 11000498 | never fought (i1903dc) |

Five timed runs fight two Spirits before the boss. Ours engage 11000504 and 11000625 (18 of 18), 11000593 (18), the patrol 11000565 (13) and 11000518 (5).

## Pull boundaries

`pulls-i1903dd-run5.txt` (ours, medians) against `ref.txt` (+24):

| | ours | reference +24 |
|---|---|---|
| route pulls 1-9 | five fights of 10, 2, 3, 6 and 1 creatures at (4314,-5029), (4313,-5040), (4273,-5055), (4310,-5108), (4296,-5100), from 17 s to about 360 s | one stand from 20 s, 18 creatures hit by 69 s, dead by 149 s |
| route pulls 10-12 | three fights of 6, 5 and 6 at (4207,-5063), (4145,-5127), (4142,-5084), from 360 s to about 712 s | joined to the same stand from 115 s, 15 creatures, stand at (4129,-5124) (i1903bp), dead by 219 s |
| before the boss | the three fights above | 8 creatures from 235 s, carried into the boss |

The draw distance of our recorded pulls was not measured.

**What stops the reference's gather**: `BotGatherCapacity::Choose` takes the longest prefix of the route that `ProjectFight` lets every member live through. In the recorded first
gather it chose 4 of 17 creatures: `2:57.0/inf+ 4:79.0/142.8t+ 6:93.0/14.5t-` (6 creatures kill the tank after 14.5 s). With the merged numbers the first refusal is mostly the
member's health line: a Spirit of Hunger's largest hit (1.337M) and 5 s of the other creatures' damage exceed a member's 1.466M, so a Gatherer and a Striker beside it
(1.479M) are refused and a Matriarch with two Yearlings (1.347M) passes. `ProjectFight` also starts every member at its maximum health. The numbers are i1903eu's.

## Holds against the merged rules

| hold | i1903dd run 5, s | merged | what remains |
|---|---|---|---|
| offerings | 140 | i1903ep: 82-105 | walking after the route |
| walk, loot, leftover | 33 + 10 | i1903eg saves 38 in all | walks between pulls |
| Spirit 11000593 at the pool | about 60 fighting | i1903dt picks Barrel 11000479 | expected in at most 3 of 18 |
| Striker 245752 | about 33 fighting | only if the bush is used during a route pull (i1903ep, within 60 yd) | else unchanged |
| one pull after another | 439 fighting with one or two alive | larger gathers, 4 s leftover | **this branch** |
| patrol 11000565 into route pull 12 | engaged in 13 of 18 | counted as a joiner, not avoided | open |
| pack at Barrel 11000453 | about 62 fighting | weighed twice (carried pack) | open: 11000479 first, the pack carried |
| regroup give-ups | 0 | - | see below; none before the boss in a party without a wipe |
| run-back after a wipe | 30 mean, 50-140 in a party that wipes | resurrection hold, walk 217 yd in 39-46 s (party xg) | not a hold: the way is walked |

**Regroup give-ups** in these archives are 45 s walk holds after a wipe or late in the run; the only 10 s one is a +2 party past the boss. One cause is found and fixed: in
i1903dd run 5 the tank of party yi waited 45 s for Saedragliayi, who stood 0 yd from it and 1.8 yd higher (z 102.7 against 100.9), without sight; that an object between them cut it off is inferred from the heights. The sight part of these holds is
small: 37 s over all parties of i1903dd run 5, 134 s in i1903df run 2, 57 s in i1903dg run 5. Give-ups at other distances were not traced.

## The change

- **Overlap** (`BotPrepOrders::UpdateLeftover`, `NextBeside`): in a keystone run without a real player the tank brings the next route pull to the fight. Asked once a second from 5 s after the pull began, when
  every creature is on the tank, none is a boss, nobody is dead, the healers are ready, no raid buff is missing, the tank has 70% and the others 60% health (`BotDungeonPrepRules::AsksOverlap`).
  Of the next two route pulls it takes the first within `Bot.Dungeon.OverlapPullYards` (80) that fits; the second only over a way that wakes nothing. A pull that holds a boss or is
  carried into one ends the search.
- **Fits** (`BotGatherCapacity::FitsBeside`): the merged projection with the fighting creatures at the health they have, the next pack after the learned draw, the patrols that join, and
  the members at the health they have. `Choose` counts the same creatures when it sizes the gather. No constant changed.
- The two packs are one from the moment the new one fights (`Overlap::Joined`). Without a pull after 4 s, or after 45 s, the fight is the party's again and nothing is asked for 10 s.
- Offerings and the incense treat the overlapped fight as a fight (`FightsForErrand`), and the guide walk does not go on from it.
- **Beside the tank** (`WithPuller`): a member within 2 yd counts as gathered without sight. This and nothing else here also applies to a real player's party.

**Tried and left out**: one damage dealer sent for the offerings during the last route pull (`offerings-early.txt`): 23 s slower on the mean. One dealer using them during the later small fights: not
built; it removes about a third of the party's damage for the time saved, and the merged rule already shares that work among five.

## Projection

`overlap-sim.txt` (200 draws from the values the parties of i1903dd run 5 learned), seconds at which route pull 12 is dead:

| | median (10th-90th) | nobody fights | one or two alive |
|---|---|---|---|
| old rules (recorded: 712) | 759 (714-844) | 154 | 362 |
| merged | 550 (495-634) | 55 | 214 |
| this branch | 429 (384-488) | 22 | 102 |
| first ask 15 s / 30 s into the pull | 442 / 468 (90th 526) | 22 / 25 | 118 / 146 |

From there to the boss: 374 recorded. With i1903ep's 36-58 s, i1903dt's Spirit (60 s) and the bush used on the way (about 50 s with its Striker), 206 to 338; middle 260.

| s | The Hoardmonger pulled | dead, with the reference's 237 s fight |
|---|---|---|
| before (recorded median) | 1105 | 1342 |
| merged | 810 (700-970) | 1050 (940-1210) |
| this branch | 690 (590-865) | 930 (830-1100) |

**The goal, dead at 573-875 s, needs the pull by 638 s with that fight. Only the fast end of this branch's range is inside it; the middle is about 50 s late.** What is left after it is mostly damage: the
reference has 8 and more creatures alive for 192 s at 3.71M/s.

Assumed: damage as measured, straight walks at 8.1 yd/s, no death and no wipe (30 s on the mean in i1903dd run 5), every overlap the projection allows is carried out, and our boss fight as long as the
reference's, although no +24 party of ours has killed it. The ranges add the ends of both parts and are not a confidence interval. The simulation overstates the recorded old rules by 47 s; that is not corrected.

## What this cannot show

- Whether the damage dealers and the healer keep up with a tank that walks up to 80 yd with creatures on it, and whether those creatures stay on it. Melee members who follow can wake the next pack early.
- Deaths. The overlap raises the damage taken at once; the projection that allows it is the one i1903eu is changing.
- Whether the 11000565 patrol meets the new fights more or less often.

## Checks

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903ex` | builds, boots, runs the tree |
| `tests/run-offline-tests.sh /tmp/i1903ex-t` | 719439 assertions in 426 cases pass |
| `wow-sql-migration check --tree ... --stack i1903ex` | `verdict: ok`; no new SQL |
| `DBErrors.log` against this slice's boot of 75e66390504 (before the merges) and a full boot of the i1903ep slice, GUID counters removed | no new line (a boot stopped within its first minute lacks four waypoint lines of map 2444) |
| `Validate` lines of `Server.log` against the i1903ep slice | only the script validation time differs |
| `Missing name` | 0 |
| `tools/tests/bot-state-teardown.py --ref slice/i1903ex` | fails with 19 findings, the count i1903ep recorded for its branch |

The pure rules have tests. `NextBeside`, `FitsBeside` and the joining of the packs are server code without one.

## What one combined party run can check

`DB` is its bots-events database, `RUN` its run id; the parties play from the key start.

| number | i1903dd run 5 | expected | command (in `docs/evidence/i1903ex`) |
|---|---|---|---|
| The Hoardmonger pulled, mean s; seconds with 1 / 2 alive | 1198; 304 / 135 | median 590-865; clearly fewer | `python3 clock.py ours DB RUN` |
| route pull 12 cleared; from there to the boss | 712; 374 | 384-526; 206-338 | `python3 after12.py DB RUN` |
| overlaps by result | none | several `overlap` a party, most followed by `joined`; many `no_pull` means the pull does not open | `sqlite3 DB "select json_extract(payload,'$.result'), count(*), avg(json_extract(payload,'$.seconds')) from event where run_id=RUN and feature='pull' and type='leftover' group by 1"` |
| Spirits 11000593 and 11000565 engaged | 18 and 13 of 18 | at most 3; fewer than 13 | `sqlite3 DB "select json_extract(payload,'$.spawn_id'), count(distinct guid) from event where run_id=RUN and feature='pull' and type='engaged' and json_extract(payload,'$.entry')=245855 group by 1"` |
| deaths within 30 s of a `joined` row | - | not more per pull than without; else set the key to 0 | `Group.pull.leftover` against the death rows |

`Bot.Dungeon.OverlapPullYards = 0` turns the overlap off, so the two sides can be compared on one build.

Sources: `$RUNTIME_ROOT/evidence/i1903dd`, `i1903df`, `i1903dg`, `i1903dj` (their own `RAW-WINDOWS.md`).
