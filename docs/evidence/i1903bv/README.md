# i1903bv: stand lust, stand opener, ranged tag, wipe recovery (item 1903)

Base: `slice/i1903bu` cbb720272bf. Staging: `den-key24.stage` / `den-key2.stage` (i1903bu's), fresh one-letter suffixes, no GM command.
Readers: `stand_check.py DB RUN SUFFIX...` (stand, swings, tank health per 5 s of the stand, lust, opener casts, tags,
route pull 10, wipe rows); `ref_tank_hp.py` (reference tank: 7 swings 16-31 s, min health 53/85/75 % over 0-5/5-10/10-15 s
of its stand at 31.0 s); `audit/` = `docs/evidence/i1903-audit24/audit24.py` + `bands.py` over waves 1-2 (17 +24 parties).

| wave | run_id | build | +24 | +2 | table |
|---|---|---|---|---|---|
| 1 | 3 | 2e0b381ef79 (stand lust, opener, ranged tag, wipe hold) | a-i | j | `wave1-stand.txt` |
| 2 | 4 | ff15edf09d4 (+ rotation holds the opener's spells in the gather; far idle combat is no fight) | k-r | s | `wave2-stand.txt` |
| 3 | 5 | 5761e5e79a4 (+ wipe hold bounded to 45 s) | t-w | - | `wave3-stand.txt` |

Results and the open terms are in the run report of item 1903 (roadmap).
