# Raw windows (not in the tree)

Written under `stacks/evidence-archive-2026-12-17/docs/evidence/i1782d/`; the before / after 1 / after 2 windows (and
i1777k's) were moved during the run to `$RUNTIME_ROOT/evidence/i1782d/` (`/home/accoleon/wowmidnight-runtime/evidence/`,
same md5); after 3 is still at the first path. Each side is one
worldserver boot of slice i1782d with three Den of Nalorakk Normal Finder runs; a later side's sqlite holds the earlier
boots too, so its scripts read from the side's start (`--since-ms`, the `*-window.txt` beside its tables).

| side | build | window | file | md5 |
|---|---|---|---|---|
| before | 2b2ef49655 (bots tip + the enemy_cast/enemy_heal events) | whole file | `before/bots-events.sqlite` | 7bcb37b083cd54c5f4f14dbe3a7fd8fe |
| before | | boot | `before/Server.log` | 9242688bec00521240311f0fca112b93 |
| before (all sides) | | the slice's bots.conf | `before/bots.conf` | dfa3218feeb516455d662c863ee89070 |
| after 1 | c02b314201 (heal danger, due chaining, due refresh, 800 ms lead, caster death skip) | from 1797523772810 | `after1/bots-events.sqlite` | c2b74931b21715c79bf7d67969e6d00b |
| after 1 | | boot | `after1/Server.log` | f479b535a5b55d90e85e0ed6e7db8bd9 |
| after 2 | 1d436f406b (+ school lockout, kicker hold) | from 1797525403541 | `after2/bots-events.sqlite` | fc08762cc18fb69a567040e88364f710 |
| after 2 | | boot | `after2/Server.log` | bee3ead24e2233585a8f646989b85b6a |
| after 3 | 89430f2941 (after 2 + the `kick_unassigned` event) | from 1797527025856 | `after3/bots-events.sqlite` | 51033966db92277b5a1741f0cdbddb42 |
| after 3 | | boot | `after3/Server.log` | f40815b53bbf7d430608fa2015b08550 |

The i1777k tables read i1777k's `bots-events.sqlite` (now `$RUNTIME_ROOT/evidence/i1777k/`)
(md5 a605c6f270ee2f02d04d34f54fa28ddc).
