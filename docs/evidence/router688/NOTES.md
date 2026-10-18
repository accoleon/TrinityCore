# item 688 - BotRouter core (S1a) - NOTES

Result: `harness diff lua:tools/librover-harness/cases/smoke docs/evidence/router688/routes --pair lua~cpp --no-ledger` =
**6/10 match (60.0%)**, not 10/10. All 10 routes validate (exit 0 x10). The 4 mismatches are data/clause-b, listed below.

## What was built (tree files)
- `src/server/game/Bots/BotRouter.{h,cpp}` (~560 lines): `BotPlayerState` (+`BotPlayerStateLive` over Player*, `BotPlayerStateProfile` over a case JSON),
  lazy table load (`bot_travel_edge` kinds 1-4,10 = portal links, 12/13 = hardwired walk links; side tables region/greenborder/wall/zone_meta),
  LibRover link rules (Node.lua:135 DoLinkage, :413 CanWalkTo: wall, dark, greenborder, region green border, region equality, same UiMap or ZoneMeta ms,
  border one-way start/end), Dijkstra with lazily generated implicit walk links, librover-mode costs (portal `cost_s` or 10; walk dist/7*1.2; explicit
  `{cost:N}` from `walk_extra` x1.2), route JSON, `BotRouter route <json>` + `BotRouter plan case=.. plan_ms=..` Server.log lines.
- `BotTravelMgr.cpp/.h`: `EvalGate` is now a wrapper over `EvalGateState(BotPlayerState const&, node)` (one evaluator, reads through PlayerState) and
  `ParseGateJson` exposes the planner's gate parser. Old behaviour unchanged.
- `BotCommands.cpp`: `.bots travel plan <case-file>` (reuses `RBAC_PERM_COMMAND_BOTS_LIST` like `.bots guide`; console-only use, no auth migration).
- `BotMgr.cpp`: `sBotRouter->Load()` after `sBotTravelMgr->Load()`; reads `Bot.Travel.Router` (default 0); the plan command loads lazily regardless.
- `sql/updates/characters/master/2026_10_18_01_characters_bot_travel_walkgraph.sql`: idempotent (column adds guarded through information_schema in a
  temporary procedure, `CREATE TABLE IF NOT EXISTS`). Applied by the updater (`updates` row present).
- CMake: Bots dir globbed; no list edit. Bot.Travel.Router is NOT in the slice conf (absent = 0); the key comment block is the main session's at integrate
  (also add it to `worldserver.conf.dist`: the code reads it).

## Data (slice characters DB only, not in the tree)
Compiler: `compile_travel.py --db "docker exec wow-slice-router688-db mysql -uroot -ptrinitycore world -N -e" --out stacks/active/slice-router688/travel-edges`,
loaded with `mysql characters < characters_bot_travel_edges.sql`. `## Walk graph` counts: border 227/227, floorcrossing 200/196 (4 dropped), region 86,
greenborder 162 rows -> 225 pairs, wall 8, zone_meta 127/126, floor 1558, inn 470; 4 endpoints of 7443 NULL uimap.
Loaded rows: bot_travel_edge 3748, bot_travel_gate 184, region 86, greenborder 225, wall 8, zone_meta 126, floor 1558, inn 470.
`--check-routes /tmp/lua688` printed `check-routes: 103/104 walk endpoints within 25 yd, 1 at a classified world-DB gap`
(KNOWN-GAP smoke-02 hop8 dst 870 828.3 176.9 missing-spawn data_transit.lua:2005; item 703/704 made this a known gap, not 104/104). I proceeded.

## Old planner line (acceptance 2)
Before data: `planner enabled: 446 edge(s) loaded (402 from bot_travel_edge, 44 engine portal(s)), 223 refused (no executor yet), ... 126 gate(s)`
After data:  `planner enabled: 3792 edge(s) loaded (3748 from bot_travel_edge, 44 engine portal(s)), 3569 refused (no executor yet), ... 184 gate(s)`
+3346 edges, +3346 refused: every new row is refused by `HasPlannerExecutor` (kinds 11-13 and the new kind-3/other rows have no executor), so the old
planner's traversable edge set is unchanged (446-223 = 223 = 3792-3569). BotTravelMgr.cpp LoadPlanner needed no skip.

## Mismatches (docs/librover-port.md section 7 clauses)
| case | clause | cause |
|---|---|---|
| smoke-02 | a (found true vs false) | the Vale of Eternal Blossoms portal to Stormwind (`D:data_transit.lua:2005`, 870 828.3 176.9) is dropped by the compiler: `missing-spawn`, item 704. DB gap, not a router bug. |
| smoke-09 | a | JF -> Orgrimmar portal (`D:data_transit.lua:2025`, `no gameobject/creature/areatrigger near source`, unclassified in dropped.tsv). DB gap. |
| smoke-05, smoke-06 | b | Deeprun Tram: Lua hop is `0->0` (Stormwind <-> Ironforge map 0); the compiled 703 areatrigger-chain edge goes via instance map 369 (hop 0 `0->369`, then a second portal). Same coarse kind but different dst map. Router follows the compiled edges; harness side or compiler decides (item 703 area). Costs within 15%. |
Not mismatches after fixes: smoke-01/03 were +30 s (border `{cost:5}` from `walk_extra` ignored); fixed.

## Not implemented here (scope / time)
- Region polygons, `zonematch` regions, flying (`CanFlyTo`; the smoke cases are ground), hostile-zone/comfort multipliers (COSTMOD_HOSTILE is 1, comfort 0 in
  the cases), phases by name (profile phase names do not resolve to ids), `mud` dark start/end, multi-border nodes (`Border == -2` is stored, not honoured).
- Start/end UiMap = UiMap of the nearest compiled endpoint on the same world map (not `DB2Manager::GetUiMapPosition`).
- Kinds 5-7, 8, 9, 11 are not loaded as links (item 689).

## Timing (informational; `BotRouter plan ... plan_ms=` field)
plan_ms per case: 4, 0, 5, 10, 11, 12, 5, 2, 1, 1 (first call also loaded the tables: `load_ms=4` is not the real load cost - the load happened at the
earlier boot-lazy call; see Server.log `BotRouter: loaded` line).

## Recipe
`/tmp/run688.sh` equivalent: copy the 10 cases to `logs/worldserver/v688/`, `observe slice-router688 console ".bots travel plan /logs/v688/<case>.json"` x10,
`grep -o 'BotRouter route {.*' Server.log | sed 's/^BotRouter route //'` -> routes/.
