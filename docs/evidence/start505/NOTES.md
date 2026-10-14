# item 505 follow-up 2c (slice start505, from bots 218dad77d80c)
Data: import-routes.sh --compile (DB_CONTAINER=wow-start505-db, GUIDE_OUT=slice) -> bot_guide_step 171803, bot_guide_map 660, bot_instance_route 3985. Bot.AutoLogin Min/Max=0 in slice conf.
## Part 1 (commit afda48d0fd)
CHAR_SEL_BOT_GUIDE_START_MAPS (CharacterDatabase.cpp/.h): map_id of each guide's lowest step_order with a located loc_source. BotGuideMgr::_guideStartMaps loaded beside _guideMaps; SelectRoute candidateMap (BotGuideMgr.cpp ~1040) uses the start map, falling back to majority. route.MapId / chain successors still use the majority map.
Boot: "Bot guide maps: 632 guide(s)", "Bot guide start maps: 632 guide(s)", "Bot guide: loaded 21621 step conditions (30 kinds)". No new migration (wow-sql-migration check: verdict ok).
## Part 2 Dark Iron 34 / Mechagnome 37: selection now WORKS, run still FAILS
"selects guide 'Leveling Guides\Starter Guides\Dark Iron Dwarf Starter' ... (9 steps)" (and Mechagnome, 10 steps); before the fix: "has no guide route".
Blocker moved: BotQuestMgr.cpp:4024 treats a bot off route->MapId (majority = 0) as needing a route trip, and the route-start dest is the first located step on route.MapId (step 1, Stormwind -8172,800). Quest defect no_travel_mode at step 0: "no portal on map 2081 lands on map 0 within 1500 yd" (same for 2268). Steps 0 (talk/accept Moira 51486 / Gelbin 58146) are on the start map and never run. End: DI map 2081 xp 0; Mechagnome map 2268 xp 210 (killed matrix after ~10 min; outcome fixed by the defect).
Needed: (a) the route-wide map gate (4024, 3617, 4759) must run steps on their own step map (start-map steps first), and (b) a travel source from 2081/2268 to Stormwind (portal/areatrigger/NPC gossip) - none indexed by BotTravelMgr. Not attempted (no teleport fallback, D1).
## Part 3 (400 s windows, matrix-p3.txt)
earthen 85 (2739): FAIL, stayed on 2739, xp 420, step 12 walking in-zone (teleport price none).
haranir 86 (2694): FAIL, stayed on 2694, xp 1790, step 4 of the guide, in-zone.
allied DK 29/6 (2297): FAIL, stayed on 2297, xp 340 (same as before: 'accept' stall).
Not run: none besides Dracthyr (519). Windows were 400 s, not 15 min, to fit the cap.
## Part 2 follow-up: per-step map gate (commit 309b5f5c36, floor probe commit after)
BotQuestMgr.cpp: StepTargetMap(route, step) = current step's map_id for a located step, else MAP_UNKNOWN (stand/NULL act in place, no trip). Used at: resume (~3617), instance-hold (~3889, also accepts step map), the per-tick trip trigger (~4024), EnterRoute (step 0), persisted-cursor check (~4759, at cursor->Step), and UpdateRouteTravel (target map = current step map, dest = current step's point; abandon/failure count and hearth branch keyed off it). No jump to the first step on the majority map. h.MapId (route history, ~4825) kept as route.MapId (the guide's continent).
BotGuideMgr::ResolveCoordinate: Mechagon City start area floor is z -238 under a +5 heightmap; top-down GetHeight put the grate target at z 5. It now probes from botZ+2 and prefers that floor if within 25 yd of the bot.
Acceptance (Bots.log lines):
- Void Elf far: 'Pcvfar' teleported (2140,3323)->(550,3331) map 1865 (~1600 yd west of the Rift; creature spread on 1865 is <500 yd so ">1500 yd" is only achievable by leaving the populated area). Log: "step 2 walking to the portal (entry 279607) at (2150, 3331, 55), 1185 yd away horizontally" ... PASS 29/1 after 239s map 0 (-8194.4, 756.2). Unmoved Void Elf: PASS 12s.
- Mechagnome 37: runs step 0 ("accepted quest 58146"), walks to the grate, "MAP CHANGE 2268 (729,610,-238) -> 0 (-8187,783,73) ... spell 312593", PASS 37/1 after 12s; quest 58146 status 1 (complete) in character_queststatus. Before the floor fix the bot stood at z 5.28, above the trigger box (z -238, half-height 3), and was parked (cannot travel to map 0). Arrive radius not changed.
- Dark Iron 34: runs step 0: "accepted quest 51486", then step 1 (map 0): "cannot travel to map 0 ... selecting a route on its own map" -> "has no guide route reachable from map 2081; parking". xp 170, stays on 2081. Exit (Mole Machine) belongs to mole505.
- Regression: L25 human 'Pcreg' (Goldshire) selects Tiragarde Sound, one trip (portal/air) to map 1643, XP 0 -> 4800 in 4 min, no route-travel loop (2 travel log lines).
- Lightforged: see final line of report.
