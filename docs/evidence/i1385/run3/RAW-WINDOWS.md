# Item 1385 run 3 raw windows

Archived under `stacks/evidence-archive-2026-12-07/docs/evidence/i1385/run3/` (paths relative to the root repo). Every
attempt ran `run2/restage.sql` (worldserver stopped) and a restart first; the run-2 gear stayed on the bots (raid mean
item level 312.8, `.bots gear all`). Attempt windows (UTC, epoch ms for `telemetry.sql` / `damage.sql`) are listed per file.

| file | md5 | what |
|---|---|---|
| `Server.attempt1.log` | ef9551029ddaf9a15cc390f764c9e3ea | 00:17-00:32 (tip d10b44ff71: magma/slime end fallback + floor-exit landing gain). Nek'zali DONE (last line t=266.4 s). The tank walks the wide path (path type 1, `wide:ok`), then Charges a Hatchling of Vexhul standing in the venom pool; the charge ends at z 459.4 and LandFromStoppedLeap drops it to the collision floor z 444.8 |
| `Server.attempt2.log` | 5637055d41cda4ea45670a6648cf9902 | 00:37-00:51 (f6c748d379: walk check / landing on navmesh liquid polygons). Nek'zali DONE (t=242.1 s). The charge lands at z 466.5; BotSteer's hover rule (`Travel.steer.fall why=hover`) drops the tank to z 444.8 |
| `Server.attempt3.log` | 6a6b1529211ea1c1a189053fe1655f0c | 00:51-01:04 (9c1c2d3c99: hover rule). Nek'zali DONE. The charge ends at z 464.0 under the surface; the next path starts on the lower floor and walks the tank down |
| `Server.attempt4.log` | 3989dba6084ef87a95fb12b1961a920e | 01:05-01:28, window 1796691916000-1796693300000 (fe2cad29c2: start-side relaxation, 4 yd stand band). Nek'zali DONE t=170.9 s; The Twin Fangs pulled 01:16:16 with 25 alive, never killed (t=727.9 s when stopped): deaths Corrosive Spit 1293295 x94, Ravenous Feast 1290662 x21, Stone Breaker 1310371 x15; the Spawn of Vexhul stood on z 444.8 (UpdateAllowedPositionZ) |
| `Server.attempt6.log` | 02bf63f2a9ed5a4bd40e5e46a300bba3 | 01:30-01:45, window 1796693457000-1796694300000 (37d7cbdc3b: cast_line hazard + Spawn of Vexhul at Vexhul's depth). Nek'zali DONE (fight 146.5 s), The Twin Fangs DONE (fight 137.2 s, pull 01:42:0x); 6 deaths, all Ravenous Feast 1290662; no lfg.dungeon.finish line |
| `Server.attempt7.log` | c84acced5640b4691aafed61ac5cd1c8 | 01:46-02:10 (9b97dfa443: LFG debug lines), from 1796694370000. Nek'zali DONE (~252 s). The Twin Fangs pulled ~01:59:4x, not killed (stopped at the next restart): Corrosive Spit x223, Stone Breaker x11, Ravenous Feast x11, Sanguine Storm 1306876 x9, Vile Flood 1294605 x6; the 213.5 s and 289.5 s Spawn of Vexhul waves never died |
| `Server.attempt8.log` | d479c1a583b5ef338c3080be103ac0dd | 02:10-02:38 (ec19503142: finish logged without a reward row), from 1796695806000. Nek'zali DONE (fight 295.5 s). The Twin Fangs pulled ~02:23, wiped (IN_PROGRESS -> NOT_STARTED ~02:38, 775.6 s): Venomfang Juggernaut and Venomfang Seer trash joined the fight; deaths Sanguine Storm 1306876 x15, Eternal Venom 1290480 x6, Stone Breaker x5, Vile Flood x5 |
| `Server.attempt9.log` | 507780c32f5f8b01dfa533d733e68e79 | 02:37-02:57, from 1796697416000. Nek'zali DONE (fight 229.2 s). The Twin Fangs pulled 02:50:3x, stopped at t=355 s with Vexhul 118.3M / Ithraz 68.8M health (budget end); deaths Vile Flood 1294605 x11, Ravenous Feast x6 |
| `bots-events.run3.sqlite` | 617b5e8094e972141aabd298a987d151 | the slice's bot events for all attempts (`telemetry.sql`, `damage.sql` read it with the windows above) |

Attempt 5 (01:29-01:30) was stopped 1.5 min after boot to deploy the Spawn of Vexhul fix; its log is not kept.
