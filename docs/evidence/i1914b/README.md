# i1914b bulk login budget

Slice i1914b, branch slice/i1914b (from slice/i1914a 75d457a90f5). Conf: `Bot.AutoLogin.Races = 1`,
`Classes = 1 2 3 4 5 7 8 9 10 11 12 13`, `Bot.Perf.Enable = 1`, `Bot.Perf.WindowSeconds = 10`.
`Min = 1000` (the roster holds 1000 enabled rows before the raise, so the raise measures logins, not
runtime creation at ~5 bots/s), `Max` 300 -> 1000 -> 300 by `reload config` (`phase.py <slice> <max> <target>
<timeout> <tail>`: one `server info` about every 1.3 s, the console round trip). Bots stopped on a guide step keep
their slot offline (108 `route no_route` after the first raise), so the raise tops out near 860-870 online.

## Per-login cost (events DB `Pool.login.requested|entered|attached`, `Pool.logout.done` `us`; BotPerf windows)

| step | run 1 (4 ms) | run 3 (diff/4) |
|---|---|---|
| request: LoginBot (account name, goal, route, rotation reads) | 316 us mean (sync reads 155 us) | 167 us |
| world entry: HandlePlayerLogin | 26.9 ms mean, max 99 ms | 16.8 ms mean, max 51 ms |
| - Player::LoadFromDB | 10.3 ms | 8.5 ms |
| - SendInitialPacketsBeforeAddToMap | 0.17 ms | 0.15 ms |
| - Map::AddPlayerToMap | 0.21 ms | 0.19 ms |
| - SendInitialPacketsAfterAddToMap (UpdateVisibilityForPlayer with hundreds of players around) | 15.4 ms | 7.5 ms |
| AI attach (BotAI, attach quests, underworld probe) | 128 us | 63 us |
| logout (teardown, LogoutPlayer + save) | 0.6 ms mean, max 2.1 ms | 0.5 ms, max 2.8 ms |

The entry is the cost: 700 entries are 12-19 s of world-thread time. The request's sync reads are ~1% of it.

## Runs (raise 300 -> 1000, lower 1000 -> 300)

| run | budget | raise: online, time | sampled diff max / p95 | world_tick max per 10 s window | lower: time | lower diff max |
|---|---|---|---|---|---|---|
| i1914a | none | 524 logins requested in 91 ms | 3418 | - | - | - |
| 1 | 4 ms per tick | 288 -> 942 not reached in 150 s (679 entered, 4.5/s) | 1196 / 1079 | 1.67 s | 951 -> 249 in 21.3 s | 890 |
| 2 | diff/2 | 173 -> 873 in ~30 s (867 at 26.7 s) | 2059 / 1183 | 2.66 s | 873 -> 173 in 1.6 s | 1130 |
| 3 | diff/4 | 184 -> 860 in 41.9 s (670th entry 39.5 s) | 717 / 507 | 0.92 s | 860 -> 177 in 3.9 s | 124 |

Run 3 BotPerf: bot_mgr_update (the login part of a tick) max 188 ms per window; map_update_0 max 790 ms. Before the
raise, at 184 bots, world_tick max per window is already 218-324 ms (p95 8 ms); at 860 bots map 0 (every Human bot
is on Eastern Kingdoms, one map thread) is 84% of the world tick (run 1: map_update_0 p95 776 ms). The 100 ms world
diff ceiling is above what map 0 alone takes at this bot count, with or without logins.

## Not changed

Moving LoginBot's sync reads (AccountMgr::GetName, LoadBotGoal, LoadBotRoute, LoadBotRotation) into the async
holder: 0.11-0.16 ms per login, ~1% of the entry. It needs a bot login holder (the three bot tables as prepared
statements beside LoginQueryHolder's) and LoadBotGoal's default-goal write moved to the entry.
