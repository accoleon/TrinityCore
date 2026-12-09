# Raw windows (archived, not in the tree)

Archive root: `stacks/evidence-archive-2026-12-09/docs/evidence/i1385/run17-altar-retail/`

| file | md5 | what |
|---|---|---|
| `Server.attempts12.log` | `175818481a5da9dd5738643664573228` | slice i1385z Server.log, boot of b10fae0a68: attempts 1-2 (encounters 1-4) |
| `Bots.attempts12.log` | `14799c6cb01d52e8e994f96d87d6238d` | slice i1385z Bots.log (current file) of the same boot |
| `bots-events.attempts12.sqlite` | `686dc470f2739823eb55094a75034e26` | slice i1385z event store (encounters 1-4), sqlite backup |

`stage-lines.txt` is the 3429/3492 stage, maximum-health, Stage Three start and Intermission cast lines of
`Server.attempts12.log`. `stage-damage.py`, `intermission-attackers.py` read the event store; `spec-compare.py` the
`--wcl --json` reports. Retail reads (`recon_*.out`) come from the Warcraft Logs response cache
`$RUNTIME_ROOT/cache/warcraftlogs/` and re-run from it with no API points.
