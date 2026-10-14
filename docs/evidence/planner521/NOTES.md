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

## Follow-up run (same slice) - still NOT proven
- Guide steps (bot_guide_step, 'Dark Iron Dwarf Starter', 9 rows): idx0 talk 144152, 1 accept 51486, 2 talk 133362, 3 turnin 51486, 4 accept 53500, 5 talk 167032, 6 objective 53500, 7 talk 143978, 8 turnin 53500. The step rows have NO world_x/world_y (NULL); targets come from NPC/quest resolution.
- Reproduction attempts on Moleboy (guid 171, race 34, lvl 10, character_bot_route key stored with single backslashes in SQL `'Leveling Guides\\Starter Guides\\Dark Iron Dwarf Starter'`):
  step 2 with 51486 status 1 -> turn-in loops ("requeueing unfinished quest 51486 at step 3 (turnin), rewind N"), then advances to Chromie Time -> Tiragarde Sound;
  step 6 with 51486 rewarded + 53500 status 3 -> "retrying quest 53500 objectives" x3, "giving up on quest 53500 ... objective_no_credit", advances to next guide.
  In neither run did UpdateRouteTravel run for a map-0 target, so there was never a "route travel estimate"/"cannot travel to map 0" line, in the slice with Planner=1 (and Planner=0 was not run). Live's bot reaches that line; the slice bot's state differs in something not identified (the slice world DB / quest 53500 objective handling). Next run: read the live bot's full log around the 'travel estimate to (-8172, 800)' line (observe live logs --grep Sjardin) to see which step/branch precedes it, and replicate that.
- Predicates added (loader accepts; cmd 1f8d252 vocabulary): `indoors` = !IsOutdoors(); `ui_map`, `valid_dhs_map`, `achievement_criterion` = logged unsupported -> false (no accessor found quickly). Built clean, boots.

## Third run - ACCEPTED
Cause of the earlier miss: the slice template's characters.bot_guide_step has map_id NULL for ALL rows (count(map_id not null) = 0 vs 149096 on live), i.e. the 2026_10_14_02 locations import is not applied in the slice template. Fixed for the test only with docs/evidence/planner521/guide_locations_fixture.sql (9 UPDATEs copied from live ids 7312-7320).
State: Moleboy (guid 171, race 34, lvl 10), character_bot_route row index 2, quest 51486 status 3 (incomplete), parked at 1632.3,524.5 map 2081.

Bot.Travel.Planner = 1 (Bots.log):
  guide '...Dark Iron Dwarf Starter' step 2 is on map 0 (bot on map 2081); a travel mode crosses: yes
  planner: map 2081 -> map 0 for guide '...Dark Iron Dwarf Starter' in 1 hop(s), 26 s; first hop 1 'Mole Machine: Shadowforge City to Stormwind' (kind 2)
  planner hop 1 'Mole Machine: ...' walking to (1684, 484, 202)
  planner hop 1 'Mole Machine: ...' executed: spellclicked creature 143567 'Mole Machine to Stormwind' (spell 288150)
  planner hop 1 'Mole Machine: ...' done: now on map 0 at (-8195, 776, 72)
  arrived on map 0 for guide '...Dark Iron Dwarf Starter'; continuing the route there
Bot.Travel.Planner = 0, same state:
  step 2 is on map 0 (bot on map 2081); a travel mode crosses: no
  route travel estimate ... to (-8172, 800) map 0: walk n/a ... hearth n/a ... portal n/a ...
  cannot travel to map 0 for guide '...Dark Iron Dwarf Starter'; selecting a route on its own map (...)

## Fourth run - review fixes (commit 4baa3fe470)
Fixed: (1) edges with no executor are loaded but not traversable (HasPlannerExecutor: kind2+creature+src, kind1+gameobject+src, kind8 instant+spell); per-bot bad-hop memory (5 min, MarkPlanHopBad) fed from every failure branch incl. the plan hold timeout; failures return false so the existing RouteTravelFailures/abandon counter still fires; a finished hop resets the counter; unready spells are not offered.
(2) Dijkstra: std::priority_queue, per-call lazy per-edge usability/price memo, static adjacency + per-map node lists built at load, no node copy, instant edges only from start, 5 s positive+negative per-bot plan cache, PlannerEnabled cached at Load (conf read once, NOT hot-reloaded), PlanTravel wall time at DEBUG ("planner: PlanTravel ... took N us").
(3) static warned set removed; unsupported predicates warned at load. (4) tables not queried when Planner=0. (5) HasDstZ -> 2D completion distance. (6) destination point node; search ends at it (map-only queries end at first node on the map). (7) HasSrc = src_map NOT NULL, malformed counted; GateId uint32+HasGate. (8) JSON/gate depth cap 64.

Full live data (edges-live-402.sql): loader line:
  BotTravelMgr: planner enabled: 446 edge(s) loaded (402 from bot_travel_edge, 44 engine portal(s)), 223 refused (no executor yet), 0 malformed rejected, 126 gate(s) (0 rejected), 157 node(s) (cluster radius 40 yd); teleport spells (710) join per bot at plan time
  WARN BotTravelMgr: planner predicate 'area_poi' is unsupported; it evaluates false
Planner=1 acceptance re-run with the full data (Moleboy, run-3 state):
  planner: PlanTravel Moleboy -> map 0 took 62 us (158 node(s), found)   [then 11 us for the second call]
  Bot 'Moleboy' planner: map 2081 -> map 0 ... in 1 hop(s), 47 s; first hop 189 'Click the Mole Machine to Stormwind City' (kind 2)
  planner hop 189 ... walking to (1684, 484, 202) / executed: spellclicked creature 143567 'Mole Machine to Stormwind' (spell 288150) / done: now on map 0 at (-8186, 776, 72)
  Bot 'Moleboy' arrived on map 0 for guide '...Dark Iron Dwarf Starter'; continuing the route there
Planner=0 (same state): `planner disabled ... not read`, `step 2 is on map 0 ... a travel mode crosses: no`, `cannot travel to map 0 for guide '...Dark Iron Dwarf Starter'; selecting a route on its own map (...`.

NOT achieved: the 60-bot / 5 min stress. 60 bots were online ~10 min with Planner=1 and the full data; no bot other than Moleboy ever needed a cross-map plan (0 PlanTravel lines), and my attempts to push 37 bots onto the DID starter guide were overwritten by the bots' own save on shutdown. So timing = only Moleboy's samples: min 11 us, max 62 us (n=2; 158 nodes). No per-bot failure-loop counts exist (no failures occurred). Next run: set character_bot_route for many bots while the worldserver is stopped (stack down, then DB write, then up), not online.
