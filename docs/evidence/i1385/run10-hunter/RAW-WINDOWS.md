# Raw windows (archived, not in the tree)

Archive root: `stacks/evidence-archive-2026-12-08/docs/evidence/i1385/run10-hunter/`

| file | md5 | what |
|---|---|---|
| `bots-events.sqlite` | a2ef7f93908d778453ee9bf61d9a6822 | slice i1385k bot events, every boot (`queries.sql` reads it, `staged-pass.out` is its output) |
| `bots-events-formula.sqlite` | 64a3d1a5d04cfc74c854a3c1481994e1 | the same database after the attack power divisor test (`formula-test.sql` reads it, `formula-test.out` is its output); Hrwarr Fury staged with `.bots summon Hrwarr 225983 1`, the AP/6 build was not committed |
| `Server.log` | e5e86918b2d5f2fd2a2fa5632a0610f4 | slice i1385k worldserver log of the last boot |
| `Bots-autoshot-facing-spam-prefix.log` | 9588f9e3e190aedb6e9ca67965dda3eb | first 3000 `facing_refused ... spell 75` lines of the boot before the stale-Auto-Shot stop: an Auto Shot left queued after its fight ended refused for facing on every update |

`before.out` is `before.sql` against the run 9 archive (`../run9`, `stacks/evidence-archive-2026-12-08/docs/evidence/i1385/run9/bots-events.sqlite`).
`acceptance.out` is `observe i1385k check --since-boot acceptance.check`.

Staging (GM, slice i1385k, no raid): Daelin created `.bots create Daelin 1 3` and `.bots spec Daelin marksmanship`,
Kevyn (Beast Mastery), Wghunt (Survival); `.character level <name> 90`; gear from `../run9/gear-staging.lines`
(Daelin and Kevyn wield the bow 272278 in the main hand, Wghunt the polearm 268215); Dornogal (map 2552)
`.bots teleport` south of the dummy row, `.bots target <bot> victim spawn <spawn>` (10001437, 10001441, 10001498),
`.bots summon Kevyn 225983` (single-target Wild Thrash), then Kevyn at (2240, -2790) on the Cleave Training Dummy
cluster (spawns 10001436/10001446 and their neighbours). Auto Shot pass from unix 1796777977, Wild Thrash cluster pass from 1796778115.

`wcl-ulatek-hits.txt` is `wcl-detail.py.txt` over four raid finder Ula'tek kills (report codes inside) through `tools/lib/wcl.py`; `wcl-probe.py.txt` picked the fights.
