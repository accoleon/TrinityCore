# item 614 - residual travel_reselect cascade (allied-race bots)

## Root cause
- Why travel refuses (Bots.log abandon() line): `cannot travel to map 0 for guide '...Chromie Time'; ... (the trip to map 0 failed 2 time(s); no travel mode completes it)`;
  preceded by `planner hop 'Portal to Stormwind' failed: no spawned portal (entry 411616) within 100 yd` and
  `step 0 could not use the portal: no spawned portal (entry 414929) within 100 yd` (Orgrimmar).
  The portal EDGE exists (estimate: "portal ... walk 0 yd to it"), the portal GameObject is not spawned where the allied
  bot stands (Jade Forest map 870), so CanTravelTo/CanHearthTo stay true for every guide on maps 0/1 while execution always fails.
- Why selection still offers them: (1) SelectRouteInternal's fallback (BotGuideMgr.cpp, CanTravelTo||CanHearthTo) is per-guide, so
  each refusal only excludes ONE key (RefusedRoutes) and the next guide on the same unreachable map is chosen: one travel_reselect per guide (live: 35-40).
  (2) The chain successor (BotQuestMgr end-of-route, GetNextRoute / GetNextRouteRaw) ignored RefusedRoutes, so
  Lightforged Draenei Starter -> next_chain -> Chromie Time (just refused) -> reselect -> ... ping-pong (baseline: 5 travel_reselect in 3 s for Ascuulpius).
- Slice staging note: the DB has no allied-race bot at L20-34 (max L16); used the L10-16 allied bots (live offenders include L10 Ascuulpius).
  Only Ascuulpius (guid 116, race 30, map 870, guide Chromie Time on map 0) hit the refusal path; the others quest Jade Forest on-map.
  Bot.AutoLogin.Max raised in the slice conf only (the pool cap logs test bots out within seconds).

## Fix
- BotGuideMgr: `NoteTravelRefused(guid,map)` / `ClearRefusedMaps(guid)`; SelectRouteInternal skips fallback candidates whose start map was refused for the bot (session only).
- BotQuestMgr: abandon() calls NoteTravelRefused(tgtMap); StopBot clears; the chain successor (both GetNextRoute and the raw off-map one) is skipped when in RefusedRoutes.

## Numbers (bot_route_history, id > marker)
- Baseline (unpatched), one login of Ascuulpius: 5 x travel_reselect (Chromie Time -> Lightforged Draenei Starter) in 3 s, 5+ "cannot travel" lines.
- Patched, two sessions of Ascuulpius: per login next_chain 1 + travel_reselect 2 (Chromie Time, Desolace) then ONE park line
  (`finished guide ... Lightforged Draenei Starter with no successor and no other guide fits it (level 10); parking`); "cannot travel" 2 per login (4 total).
- 0 segfaults (the 2 grep hits are spell-script names with "crash"), no new DBErrors beyond pre-existing waypoint lines.

## Left
- Why the portal GOs (411616, 414929) are unspawned for these bots (phase/faction-limited spawn?) is not investigated; the estimate still says "walk 0 yd"
  for them. Live verification: vplan (travel_reselect < 100 rows/h, top bot <= 3 per login).
- Patched run: still 2 reselects per login (bounded); a CanTravelTo that checks a spawned portal within range would make it 0.
