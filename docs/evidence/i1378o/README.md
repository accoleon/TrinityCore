# The Coiled Isle: its hunts 95021 to 95024, and bots on the isle

`isle.check` is the acceptance check, `check.txt` its last output, `lines.txt` the log and event lines it rests on.

## Stage files
- `islequest-1378.stage`: four bots of four classes at Astalor Bloodsworn, the quest line from 96466 on.
- `islefull-1378.stage`: four bots of four classes at the giver of 96004, the quest line from its first quest, the hunt included.
- `lastleg-1378.stage`: one bot at the spot where a 4 yd last leg was refused.
- `ralkala-1378.stage`: a party of five beside the Image of Astalor Bloodsworn (266481), who gives the curse the brazier asks for;
  a stage file cannot give the curse, so the party rides 880 yd to the brazier instead of starting 60 yd from it.
- `islehunts-1378.stage`, `islehunts2-1378.stage`: one bot per hunt, Prey: Anguish Season (96004) in the log.
- `islejanoa-1378.stage`: 95021 alone; `prey offer 95021 5` on the console while the bot stands at the table, since the offers are
  computed again every minute.

## What the videos and DB2 rows give (`prey-{janoa,kursak,batani,kadani}-blizzplanet-*.mp4`, reference/media)
- The hunts are offered at the Hunt Table. World states 30629 to 30632 (PlayerCondition 159203 to 159206, 159515): 3, 6, 9, 12 for
  the four zones, 0 for the isle. Hard isle places: values 13 and 14 of the Hard quests' states.
- Lines read from the videos: `You will die...` (Janoa), `You are in my clutches!` (Kursak), `A single prick will do...` (Batani),
  `Cornered but not beaten...` (Kadani); deaths `No! Not possible!`, `Failure...`, `No! No no no no...`.
- `Preystalker Ambusher` (`You see me?!`, `No attack! Only ambush!`) belongs to the area quests `Prey: Venom Ambush` (95942,
  96588 to 96591, "Ambush Foiled"), which run in the four zones beside a hunt. They are not built here.
- Not found: a spoken line of the hunts' own ambushers (268756 to 268759), and the amount a kill on the isle gives.

## Estimates
Repeat timers of the targets' casts and all timers of the ambushers; the trap per target; area trigger radii 42090 (4 yd) and 42101
(3 yd); the two Hard crystal points on the isle (the map's pins stand off the walkable ground) and which target takes which;
that the isle has traps; the daily period of the offers.

## Runs (PST, solo unless a party is named)
| part | result |
|---|---|
| 95024 Kadani | Islhdru, balance druid, Eversong Woods, 381.6 s, fight 39.4 s, no death |
| 95022 Kursak | Islhhun, beast mastery hunter, Voidstorm, 440.2 s, fight 45.8 s, no death |
| 95023 Batani | Isljhun, beast mastery hunter, the isle, fight 53.3 s, no death; Islhlok, destruction warlock, had died twice before |
| 95021 Janoa | Islkpale, retribution paladin, the isle (zone set with `prey offer 95021 5`), 470.9 s, no death |
| quest line 96466 to 96503, daily 96528 | first full wave 3 of 4, last wave (Isleq*f) 4 of 4, each with 96528 |
| the whole quest line, 96004 to 96503 with the hunt (Islt*) | 3 of 4: retribution paladin 05:05:55, balance druid 05:07:29, beast mastery hunter 05:16:34 (after a server restart got him past the 05:06:24 stall). The destruction warlock lost Kadani three times and then Batani three times, so 96004 never completed for him |
| Ral'kala, party of five | last run (Islr*h): 5 contributors, killed after 20.0 s, credit and loot for all five |

`isle.check` counts every wave of this database for the quest line (every Isleq* bot) and the last boot's log for Ral'kala.

## Stalls longer than two minutes
| when, who | cause | state |
|---|---|---|
| 03:32, 4 quest bots, until the next build | no route from Silvermoon City to the isle | portal edges added |
| 03:43 to 03:56, Isleq* and Islh* at guide row 23 | the walk aimed at the top of the arch over Sanctum Attendant Ethrandil (265529) | fixed, `PreferStepCreatureFloor` |
| 04:05:59, Isljhun, 207 s | a remnant at his feet had no line of sight; 45 s were counted, why the other 160 s were not is not explained | fixed, `AT_FEET_YD` |
| 04:09:40, Isljhun, 209 s | a trap set on a rock 16 yd over the ground | fixed, `SpawnActivity` |
| 04:01 and 04:05 to 04:11, Islrwarr | the brazier was full before he had a part in it, so Ral'kala gave him no credit | fixed, group wait and small first offers |
| 04:24:20 and 04:24:32, Isljhun and Isleqhund, 180 s and 300 s | the daily and the relic rows had been passed as `ground_hazard`: Recuperate, another player's heal, counted as harmful ground | fixed by the commits of slice i1378m, on which this branch stands; the last wave has no such row |
| 05:06:24, Islthun, stopped until the restart at 05:13 | 5.11 yd from the walk's end, outside its 5 yd arrival; the 4 yd last leg ended within 5 yd of him and was refused as a leg that ends where the bot stands | fixed, `BotSteer.cpp` `hereLeg`; `bots moveto` from that spot now arrives |
| Islhpal 03:47:48, Isljpal 04:08:12 | the Harandar trip, below | open |
| after the quest line, off the isle | rows of 86510 (Void Researcher Anomander 248328), 88719 and 91281 | open, not of this work |

A bot that has burned its relics and lost Ral'kala has no way back to collecting them: the route's relic row is behind it.

## Open
- Harandar: a bot that arrives by the portal at (-266.8, -444.9, 934.1) reaches no crystal in the north. The walk ends at (-277, -365,
  983), the nearest walkable point to the goal, and every flight is refused, because the hollow it stands in has models over it
  (`vmap obstacle on the climb`) and the zone's sky model at z 4589 to 4619 is read as the surface from above, so no point there
  counts as open sky. The navmesh does lead out: `bots navpath` reaches (144, 179, 1148) and (-688, -594, 1075) from there.
