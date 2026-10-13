# item 497 - off-map levelling guide that no travel mode reaches

## Fix (src/server/game/Bots)
- BotGuideMgr.cpp SelectRoute: the off-map `fallback` is set only for a candidate whose map is unknown, the bot's, or reachable
  (`BotTravelMgr::CanTravelTo` or the new `CanHearthTo`); otherwise the next candidate; none -> nullptr (existing "no guide route" park).
- BotTravelMgr.cpp: new `CanHearthTo(bot, mapId)` (homebind on mapId, item 6948 carried, `SpellHistory::IsReady` = cooldown/charge respected)
  and `CastHearth(bot)` (stop walk, dismount, cast; same constraints as TryStartTravel).
- BotQuestMgr.cpp: resume (was ~3608) always sets RouteTravelActive for an off-map route (it used to only do so when CanTravelTo, then
  silently ran the steps on the wrong map). The step loop sets it too whenever bot map != route map (covers a teleport mid-route).
  UpdateRouteTravel: hearth branch first (one INFO line "hearths from map A to its homebind on map B"), abandon() now parks
  (Finished + INFO) when no route exists on the bot's own map instead of leaving the off-map route in place.

## Evidence (slice offmap497, Bots.log)
- Trailbot (warrior L31, Dreadscar Rift map 1107, homebind map 0, route cursor cleared, Legion Intro disabled):
  `INFO Bot 'Trailbot' hearths from map 1107 to its homebind on map 0 for guide '...Legion Intro'`
  `INFO Bot 'Trailbot' MAP CHANGE 1107 (1269,996,6) -> 0 (-8915,-134,81) options 0x10 spell 8690 ...`
  `INFO Bot 'Trailbot' arrived on map 0 for guide '...Legion Intro'; continuing the route there`
  later `selects guide '...Redridge Mountains (7-70)' on map 0`. xp 607 -> 941 in ~10 min (level 31).
- `grep -c "selects off-map" Bots.log` = 0 after the fix; no step travel estimate with map != route map after the guard.
- Furybot (L21, teleported to Jade Forest map 870): mid-route teleport used to run Redridge steps on 870
  (`step 9 travel estimate to (-9620,-1872) map 870`); now `travelling to map 0 ... by portal` / `cannot travel ... selecting a route on its own map`
  then Jade Forest on map 870. xp 4620 -> 5910 (level 21).

## Not exercised / left
- Pandaria-with-no-guide -> hearth for the L21 bot: `UPDATE bot_guide_map SET enabled=0 WHERE guide LIKE '%Pandaria%'` did not stop
  the Jade Forest selection (the column is not what candidate loading filters on; not investigated), so only the class-hall shape
  hit the hearth branch. The hearth branch is shared, so the code path is the same.
- A portal-mode abandon (Furybot: "no spawned portal within 100 yd") still precedes hearth only when the hearth is not ready.
