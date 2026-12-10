# Raw windows of run 52 (archived outside the tree)

Archive: `stacks/evidence-archive-2026-12-09/docs/evidence/i1385/run52-hero-talents/`

| file | md5 | what |
|---|---|---|
| bots-events.sqlite | d2c35931262ed77a7e9c51c58dec3fd0 | the slice's bot events (metrics spellhit, rotation casts) the dummy windows are computed from |
| bots-events.sqlite-wal | d69c5d564a1349d848ec2e09b13e54d6 | its write-ahead log (copy beside the database before opening) |
| bots-events.sqlite-shm | 539eaf71ea2a4b2cc5d1b60fb390e9f5 | its shared-memory index |
| server-hellcaller-conduit.log | 6fc0e6a1e4ea6f3d760e8e251948038a | Server.log lines of the second boot (Windwalker window 3: Celestial Conduit, Heart of the Jade Serpent, Courage of the White Tiger); the first boot's Hellcaller lines were in that boot's Server.log, replaced at the restart |
| wcl-265.json, wcl-269.json | fdab6aea0841bdf5060708a01a3f9910, 5fb872406f5fa3ca4b3dd3befe0b28f4 | Warcraft Logs Nek'zali raid finder damage tables per player, grouped by hero tree (`scripts/wclbreak.py`); aggregated in `wcl-breakdown.txt` |

Recompute a window: `python3 -I scripts/dummy_mix.py <bots-events.sqlite> <since epoch ms> 180 <bot> ...`
(window 1: since 0; window 2: since 1796877105000; window 3: since 1796877540000).
