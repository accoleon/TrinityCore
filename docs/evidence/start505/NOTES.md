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
