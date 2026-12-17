# Raw windows (not in the tree)

| file | md5 | what |
|---|---|---|
| `stacks/evidence-archive-2026-12-16/docs/evidence/i1778g/bots-events.sqlite.zst` | 7439953b203c4e4ed9c20fbc60334ce4 | the slice's bots-events database (zstd), run 2 = base wave pa-pe (f48e71438a8c), run 3 = after wave qa-qe (4febde2e0953); every row id cited in `base/`, `after/` and `README.md` |

Read: `zstd -d bots-events.sqlite.zst`, then `python3 scripts/gather_mana.py bots-events.sqlite <label> --suffixes pa,pb,pc,pd,pe --run-id 2` (`qa,...,qe --run-id 3`).
