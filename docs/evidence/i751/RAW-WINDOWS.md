# i751 raw windows (phase 2)

Slice `i751`, `Bot.Travel.Router = 1`, pool inactive (bots logged in by hand). Raw logs are archived outside the tree:

| file | md5 | what |
|---|---|---|
| `stacks/evidence-archive-2026-10-22/docs/evidence/i751/Bots.final-boot.log` | 1495c8d5413780c4f2595fc7219a9eff | boot 04c0163a1968: per-kind 11/1/12/10 and the soak |
| `stacks/evidence-archive-2026-10-22/docs/evidence/i751/Bots.soak-window.log` | 47c05ea95f12d9ab51ac8a82b7ac5b19 | the same file cut at 01:34:00 UTC (40 min after the last soak login, 00:54:00); `soak.txt` = `soak.py` over it |
| `stacks/evidence-archive-2026-10-22/docs/evidence/i751/Server.final-boot.log` | 756dbbe57741d2d064b5d566bd5e8786 | boot 04c0163a1968: the router load line |
| `stacks/evidence-archive-2026-10-22/docs/evidence/i751/DBErrors.final-boot.log` | 34902d5cbe6f6ed149a19949cfb435b2 | boot 04c0163a1968: 0 lines naming `bot_travel` |
| `stacks/evidence-archive-2026-10-22/docs/evidence/i751/Bots.boot-45d5aae3.log` | f6f37615f14aaa3bf358e9c8d9373973 | boot 45d5aae3fb5a: kind 3 (edge 46) done/arrived, kind 10 (edge 217) cannot_enter |
| `stacks/evidence-archive-2026-10-22/docs/evidence/i751/Bots.soak-attempt-1.log` | cb679e89ee6ce6fc75f0099843760c05 | boot 45d5aae3fb5a's first soak attempt (12 of 16 trips stalled: step budget, z-less walk targets) |

`acceptance.check` is run with `observe i751 check --since-boot`.
