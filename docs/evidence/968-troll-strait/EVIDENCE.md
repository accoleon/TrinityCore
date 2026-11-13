# item 968 - Troll Starter step index 183: the walk to Kijara 37969 made no progress

## Finding
At the Echo Isles ledge (-1341, -5399, 16) every horizon bearing toward Kijara (-1550, -5315) ends over the
strait. `BotSteer::MoveTo`'s far branch probed each leg z with `GetHeight`, which returns the sea bed
(-9.0 .. -15.8). The navmesh polygon there is the water surface (z 0), more than 7 yd above the bed, so
PathGenerator answered the swim shortcut path_type 145 (NORMAL | NOT_USING_PATH | FARFROMPOLY_END) and
`Walkable` refused it for a dry bot: `Travel.steer.blocked` every 10 s, no movement, the 45 s watchdog
(`BotTravelMgr.cpp` ROUTED_WALK_STALL_MS) stopped the route with `hop_failed`. The bot reaches the ledge from
Moraya 38005 because the direct bearing over the strait is refused the same way and the -60 bearing is the
first walkable one (guid 47, arm B: leg to (-1341.8, -5396.9, 16.1)).

Not item 967's mechanism: no leg is accepted and no flip happens; nothing is issued at all.

## Fix
`BotSteer.cpp` far branch: a leg point more than the bot's collision height under a liquid surface uses the
surface z. The leg is then a NORMAL navmesh path (path_type 1) down from the ledge into the strait.

## Runs (legs-step183.txt)
| binary | arm | runs | hop_failed | reached Kijara, 24622 rewarded |
|---|---|---|---|---|
| 27abd29344 | A (ledge) | 1 | 1 | 0 |
| 27abd29344 | B (Moraya) | 1 | 0 | 1 (via a +30 leg that happened to end on shallow bed z -6.5) |
| 0859d68048 | A | 2 | 0 | 2 (49.0 s, 49.0 s) |
| 0859d68048 | B | 2 | 0 | 2 (57.1 s, 57.1 s; the direct bearing, never the ledge) |

`acceptance.check` (observe check --since-boot on 0859d68048): 3 passed, 0 failed.
