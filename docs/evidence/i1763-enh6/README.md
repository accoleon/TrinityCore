# i1763-enh6: Enhancement (spec 263) damage per hit against retail, per attack power

Slice i1763e6. Before: build 3c5c437d49 plus the `spells.dmgcalc` debug line (encounters 1, 2). After: 6087b798cd
(Voracious Heart of Ula'tek procs Devour Morsel and Devoured Strength; encounters 3, 4). Raids staged from
`docs/reference/wcl/3470-raid-finder-nekzali.stage` with suffixes a/b (before) and c/d (after), 25 s apart.

Files:
- `retail-perap.py` -> `retail-perap.txt`: the retail Enhancement player's pre-crit damage per hit (unmitigatedAmount)
  divided by its attack power at the latest cast event.
- `ours-perap.py` -> `before-ours-perap.txt`, `after-ours-perap.txt`: ours, `post` of the dmgcalc line divided by its
  `ap`, beside the retail value.
- `wclres.py`, `wclcast.py`, `wclbuff.py`: the Warcraft Logs queries of the archived retail dumps (RAW-WINDOWS.md).
- `before-encounter-{1,2}-ref.*`, `after-encounter-{3,4}-ref.*`: `telemetry i1763e6 encounter N --ref [--json]`.
- `teardown-ab.stage`: the `.bots delete` set run before the restart so no raid stayed in an instance.
