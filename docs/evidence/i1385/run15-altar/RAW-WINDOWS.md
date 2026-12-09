# Raw windows (archived, not in the tree)

Archive root: `stacks/evidence-archive-2026-12-09/docs/evidence/i1385/run15-altar/`

| file | md5 | what |
|---|---|---|
| `Bots.attempts12.log` | `9e6e057066abcbf30ce8100cfff087e0` | slice i1385x Bots.log (current file) of the same boot |
| `bots-events.attempts12.sqlite` | `426f7067021253c6aac9d8ae5cc65358` | slice i1385x event store (encounters 1-4), sqlite .backup |
| `Server.attempts12.log` | `28dbc24b2a32798a12162c7245ba6676` | slice i1385x Server.log, boot of 11bca02685: attempts 1-2 (encounters 1-4) |

Retail reads: `retail/*.out` come from the Warcraft Logs response cache `$RUNTIME_ROOT/cache/warcraftlogs/`
(gzip JSON keyed by the query's sha256; the scripts in `retail/` re-read them with no API points; `fights.json` and
`fights_ula.json` are the 30 sampled raid finder kill fights telemetry --wcl uses for 3429 and 3492).
