# item 503 - off-map guide reselect hot loop

## Diagnosis
- Disagreeing predicate: `BotTravelMgr::CanTravelTo` (BotTravelMgr.cpp ~2193) accepted ANY portal edge from the bot's map to the target map.
  `EstimateTravelTime` (portal candidates, ~1552-1566) drops edges whose source is > PORTAL_SOURCE_MAX_WALK_YD (1500) from the bot.
  Selection said reachable, the estimate said NoPortal -> `UpdateRouteTravel` abandon -> `SelectRoute(bot)` (no exclude) returned the same guide -> loop.
  Fix: CanTravelTo now applies the same distance filter. (Transit branch of CanTravelTo is unchanged; not shown to be involved.)
  Not proven on the exact live bots (Nolen on map 870 etc. were not reproduced: in the slice they travelled fine).
- Hot loop: `abandon` now records the guide key in `State::RefusedRoutes`, passes it as `exclude`, and parks (Finished=true) if the reselection returns the same key. Other selection sites (EnsureStarted ~3560, route-end ~4075) merge RefusedRoutes into their exclude list. State dies with the bot's state erase (logout).
  At most one `travel_reselect` row per actual route change (none when same key).
- Log spam: removed the per-candidate `Bot guide candidate '...' skipped` and `Bot guide chain: ... skipped` DEBUG lines in BotGuideMgr.cpp (summary INFO lines kept).

## Slice numbers (10 min windows, slice has other pool bots online too)
- Bots.log growth: 131059 -> 428246 bytes in 9 min (8 bots) ~ 33 KB/min; later 368742 -> 841378 in ~10 min with ~16 bots. Live before: a 10 MB file per ~2.5 s.
- `bot_route_history` rows with exit_reason='travel_reselect': 0 for every bot. "cannot travel" log lines: 0.
- Nolen (L21 human, map 870, homebind 0): xp 5595 -> 7057, questing The Jade Forest. Gordring (void elf, 1865 -> portal to Stormwind -> map 0): xp 0 -> 380 -> 720. Caalindre / Lithvia / Epirithus (allied) started "travelling to map 0 by portal" (703 s walk estimate) but were repeatedly logged out by the pool cap (Bot.AutoLogin.Max) so did not complete in the window: XP gain for those not demonstrated.
- 0 segfaults. Bots.log `^ERROR`: 2 quest-defect ledger lines + 2 spell-script DBC mismatches (pre-existing, unrelated).
- Slice conf edit: Bot.AutoLogin.Max 2 -> 16 in the slice's configs/bots.d/bots.conf (slice only).

## Left
- The live failure was not reproduced (no slice bot hit the refused-trip path); the fix is by code diagnosis. Verify on live after promote: `travel_reselect` counts and Bots.log growth.
