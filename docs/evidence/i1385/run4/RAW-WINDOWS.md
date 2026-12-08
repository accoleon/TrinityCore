# Item 1385 run 4 raw windows

Archived under `stacks/evidence-archive-2026-12-07/docs/evidence/i1385/run4/` (paths relative to the root repo). Every
attempt ran `run4/restage.sql` (worldserver stopped) and a restart first; the gear of `gear-staging.lines` /
`gear-retry.lines` stayed on the bots (raid mean item level 314.1, `gear-after.txt`). Attempt windows are epoch ms for
`telemetry.sql` / `damage.sql` (`.parameter set :boot_ms` / `:end_ms`), read against the slice's
`logs/worldserver/bots-events.sqlite` (archived as `bots-events.run4.sqlite`).

| file | md5 | what |
|---|---|---|
| `Server.attempt1.log` | a744e664ffe71bd1e27d5b6a56c3be00 | window 1796702990000-1796704184964. Nek'zali DONE (fight 312.1 s); The Twin Fangs DONE (fight 414.2 s); all four Spawn of Vexhul waves (t=44, 120, 213.5, 289.5 s) dead within 6 s; Twin Fangs deaths: Vile Flood 1294605 x1 |
| `Server.attempt2.log` | e9f7413e03865aeaee08f22530ed5d62 | window 1796704206984-1796705464623. Nek'zali DONE (298.5 s); The Twin Fangs DONE (442.2 s); deaths Vile Flood x2, Caustic Deluge 1289994 x1 |
| `Server.attempt3.log` | 1dfa80849931406ebc0e3f7abecdd071 | window 1796705475553-1796706703466. Nek'zali DONE (297.5 s); The Twin Fangs DONE (427.2 s); deaths Caustic Deluge x2 |
| `Server.attempt4.log` | 9e8a3487fdfe75182cc7a59f02b79844 | window 1796706716113-1796708069844. Nek'zali DONE (313.7 s); The Twin Fangs DONE (481.0 s); no death in either fight |
| `bots-events.run4.sqlite` | 5777c092e376c797c7fcf07dc443f33e | the slice's bot events for all four attempts (`telemetry.sql`, `damage.sql` read it with the windows above) |

The two Power of Goldrinn 394046 kills in the deaths lists (Sarsam and Wgdruid; Sarsam only in attempt 2) are logged at the instance entrance (-45, 0, 558) at the boot's first second, before any pull: no fight death.
