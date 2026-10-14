# item 505 step 2b-1 (slice guide505)
## Part 0 bands (tooling/typings508 @ f6439da, run read-only from the root worktree)
compile: compile_guides.py --kind routes --coverage --sql --allow-unresolved --db <SELECT-only wrapper on slice world> --dbc data/dbc/enUS -> 7516+ rows; import-routes.sh with DB_CONTAINER=wow-guide505-db.
bands file run twice: dumps IDENTICAL (660 rows); Earthen Exploration = races 84+85 (10-71), no race-0 row; 50 Starter Guides rows; non-starter kind identical before run1 and after run2 (167 zone / 493 side).
FINDING (not fixed, root file untouched): import-routes.sh's schema loop re-applies 2026_09_24_02 bot_guide_map (DELETE FROM bot_guide_map), so kind is lost on import; step 5 (kind) reads $repo/trinitycore/sql/... which does not exist in the typings worktree, so kind stays 'zone' until the kind migration is applied by hand. The bands file itself keeps kind.
## Part 1 sql/updates/characters/master/2026_10_14_02_characters_bot_guide_step_locations_conditions.sql (re-homed from 2026_10_13_04 after 492/512)
## Part 2 BotGuideMgr.cpp/.h, CharacterDatabase, BotQuestMgr.cpp: loader reads id,map_id,area_id,loc_source,sticky; conditions stored (BotGuideStepCondition); route map = majority step.MapId; HasCoordinate() = located (world_x/y + loc_source zone|manual|inherited|npc|poi), stand/unresolved/NULL act in place. FindAreaIdByName/FindZoneMapId/ResolveRouteCoordinate removed. Route-start dest = first located step on the route's own map (first version mixed maps -> fixed).
Boot: "Bot guide: loaded 21621 step conditions (30 kinds)"; "Bot guide maps: 632 guide(s) resolved from the steps' map_id".
## Part 3 matrix (matrix-result.txt, cases.tsv; AutoLogin Min/Max set 0 in the slice conf so startcheck bots are not logged out)
PASS 29 Void Elf (1865) 12s -> Stormwind; PASS 30 Lightforged (1860) 24s -> Stormwind.
FAIL (D1, no fallback): 34 Dark Iron 2081, 37 Mechagnome 2268: no guide route chosen. Starter guide's majority map is 0 (step 0/1 on 2081/2268, remaining steps in Stormwind), the bot is on 2081 with no travel mode to map 0 (no portal source), so SelectRouteInternal (BotGuideMgr.cpp ~1027) skips it: "has no guide route for race 34 class 1 level 10", xp 0/210.
Not a pass within 200s (guide runs on the start map, XP rises 390-420): 85 Earthen, 86 Haranir; 52 Evoker/non-Evoker and allied DK 29/6: guide selected, step 'accept' timed out (180 s) -> skipped; XP 0 for Dracthyr, 340 for DK.
Portal distance: Void Elf 32 yd to 'Rift to Stormwind'; Lightforged 46 yd (planned walk 150 yd) to 'Portal to Stormwind'. PORTAL_SOURCE_MAX_WALK_YD unchanged.
Earthen Exploration only for races 84/85 (bot_guide_map).
