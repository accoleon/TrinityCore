# Planner slice 1 (item 521) - NOTES

## Built (commit on slice/planner521)
- Migration `sql/updates/characters/master/2026_10_14_03_characters_bot_travel_planner.sql`: bot_travel_gate / bot_travel_edge exactly as doc 6.1 (applied through the real updater on boot).
- BotTravelMgr.cpp (end of file, "Item 521" block): LoadPlanner (both tables, missing = no edges; own JSON reader; undeclared predicate rejects the gate),
  EvalGate (all v1 predicates; `area_poi` = logged unsupported -> false; `chromie_time` = m_activePlayerData->UiChromieTimeExpansionID),
  PlanTravel (Dijkstra, local O(V^2), nodes = clustered edge endpoints, cluster radius 40 yd, + the 44 engine portals as synthetic kind-1 edges
  + the bot's known teleport spells joined per bot at plan time; same-map nodes linked by dist*1.3/run speed),
  cost order: measured hop (kind 3 key, nothing records it yet) -> SpellInfo cast time + remaining cooldown -> cost_s -> dist/run speed -> 30 s,
  GetPlanHop, ExecutePlanHop (kind 2 spellclick via Creature::HandleSpellClick after walking in range; kind 1 via UsePortal; no-src spell hop casts spell).
- BotQuestMgr: BotTravelMode::Planned, UpdatePlannedPlan (walk, execute, wait, finish => route travel replans = replan at every hop), planner tried first in UpdateRouteTravel when Bot.Travel.Planner=1.
- CanTravelTo and EstimateTravelTime (new `estimate.Planned`; PickTravelMode does NOT choose it yet) consult the planner; flag 0 = untouched paths.
- Loader line (Bots.log): `BotTravelMgr: planner enabled: 45 edge(s) (1 from bot_travel_edge, 44 engine portal(s)), 1 gate(s) (0 rejected), 58 node(s) (cluster radius 40 yd); teleport spells (710) join per bot at plan time`
- Conf: `Bot.Travel.Planner` documented in the slice configs/bots.d/bots.conf (slice value 1; documented default 0). worldserver.conf.dist has no Bot.* keys at all, so nothing was added there. The root configs/bots.d/bots.conf must get the same comment block (default 0) - slice cannot write it.
- fixture.sql seeds the Mole Machine edge (not a migration).

## NOT proven (honest)
End-to-end Mole Machine hop was NOT observed. Bot Moleboy (race 34, created via `.bots create Moleboy 34 1`, teleported to 1680,483,202 map 2081) selects guide
'Leveling Guides\Battle for Azeroth (10-70)\Kul Tiras\Tiragarde Sound (10-70)' whose map resolves to MAP_UNKNOWN (4294967295, "on map 4294967295" in the select line),
so UpdateRouteTravel (the only place the planner is invoked for a route) never runs for it: it just executes steps on map 2081, and it never "parks". The
Planner=0 park baseline was therefore also not reproduced. Next run: choose/force a guide with a known target map (e.g. a Stormwind-side guide) or
log in a bot with a route whose StepTargetMap != 2081, or call the planner from the unknown-map / CanTravelTo callers (BotGuideMgr.cpp:1052) so
the candidate set includes it. Then watch for `planner: map 2081 -> map 0` and `planner hop 1 'Mole Machine...' executed` in Bots.log.
Also: Bot.AutoLogin pool logs out any bot beyond the lowest-guid set; to keep a new bot online, disable other rows in character_bot_roster (done in the slice DB) and Max=2.

## TODOs
- kinds 3,4,5,6,7,9,10 (areatrigger, gossip, ship, zeppelin, tram, item, dungeon entrance) have no executor (ExecutePlanHop logs TODO); engine taxi/transit nodes not in the graph.
- area_poi predicate unsupported; measured-hop recording for planner edges (kind 3) not written; PickTravelMode ignores estimate.Planned.
- two_way reverse edges are searched but only kind 1/2/8 execution exists; hearth (no-src, no spell) hop unsupported.
- Root bots.conf comment block; the doc-comment of BotTravelMgr class in the header now sits above BotTravelGateNode (cosmetic).
