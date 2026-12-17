# Raw windows (not in the tree)

Archive root: `stacks/evidence-archive-2026-12-17/docs/evidence/i1777i/` (the main checkout). References: `stacks/evidence-archive-2026-12-17/docs/evidence/i1777h/refs/*.json` (i1777h's schema 4 exports; md5s in slice/i1777h `docs/evidence/i1777h/RAW-WINDOWS.md`).

| window | file | md5 |
|---|---|---|
| before wave (6012fa0c28, encounters 1-5) | `before/bots-events.sqlite` | 3ce07489a3e2ada4ac0d401dd357df37 |
| before wave (6012fa0c28, encounters 1-5) | `before/Server.log` | 697ca80f7cf405864d89ebaf7be186d0 |
| before wave (6012fa0c28, encounters 1-5) | `before/Bots.log` | 62d03c2e717354bd658204e6986e4e1e |
| after wave (3c0d82cf4c, encounters 6-10; the event log holds encounters 1-10) | `after/bots-events.sqlite` | c84ae67be5dbd21cc9781a5c1e97fed7 |
| after wave (3c0d82cf4c, encounters 6-10; the event log holds encounters 1-10) | `after/Server.log` | ccff89f1284a870dbc1e96440be8a79b |
| after wave (3c0d82cf4c, encounters 6-10; the event log holds encounters 1-10) | `after/Bots.log` | 4e3ac6e7158400c7e786f63f2109cd9d |

`echo-<w>.txt` is `echo.py <w>/bots-events.sqlite <w>/Server.log <refs> <ids>`; `nekzali-<w>.txt` is `nekzali.py` with the same arguments; `telemetry/encounter-N-ref.*` is `telemetry <w>/bots-events.sqlite encounter N --ref [--json]`; `compare.txt` is `compare.py telemetry 1,2,3,4,5 6,7,8,9,10`.
