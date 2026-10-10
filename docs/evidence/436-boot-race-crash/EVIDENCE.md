# 436 boot race crash (slice bootcrash436)
Hypothesis: shared lazily-written caches/per-bot tables on 4 map-update threads (MapUpdate.Threads=4).
Repro baseline (bots 4be4479c04ff, 20 bots, 15 restarts x 75 s, kernel segfault grep): 0 segfaults - NOT reproduced.
After fix (6043d24e1e, 10 restarts x 120 s, 20 bots logging in): 0 segfaults, RestartCount 0. Soak not run (50 min cap).
Per-boot lines: raw/boots-*.txt in the archive (RAW-WINDOWS.md).
## Shared containers written at runtime
| container | writer threads | lock before | fix |
|---|---|---|---|
| BotGuideMgr _routes/_routeIndex (LoadRoute, GetRouteByKey, GetNextRoute) | map-update (BotQuestMgr tick) | none | recursive_mutex _cacheMutex |
| BotGuideMgr _dungeonRoutes/_dungeonRouteIndex | map-update (instance bots) | none | same |
| BotGuideMgr _lethalGuides (reload) | GM/world | none | same |
| BotQuestMgr _states (insert/erase/find) | map-update, world (logout) | none | mutex _statesMutex (node refs stable) |
| BotQuestMgr static caches (10+) | map-update | static mutex each | unchanged |
| BotTravelMgr _mountSpellByBot, _nextMountCheckMs (unordered_map, rehash) | map-update | none | recursive_mutex _stateMutex |
| BotTravelMgr _measuredHops | map-update | none | same |
| BotTravelMgr _transitRoutes/_teleports/_portals | load only | n/a | n/a |
| BotMgr _botGoals,_botRoutes,_bagsEnsured,_resurrectAnswered,_botProblems,_closedProblems | map-update + login/logout | none | recursive_mutex _tablesMutex |
| BotMgr _botSessions | world thread (login/logout), read by others | none | NOT changed |
| BotDungeonMgr _navHops,_navLinkCooldown,_navProbeMs,_navStall | map-update | none | recursive_mutex _navMutex |
| BotDungeonMgr _runs,_botRun | map-update (per instance) + world | none | NOT changed (re-entrant, large) |
Crashing frame: not pinned (no repro). Live crash was segfault at 10 in libstdc++ (a null node deref in a map/hash walk), consistent with these races.
