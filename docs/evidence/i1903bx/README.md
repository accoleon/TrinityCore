# i1903bx: Brewmaster stand sequence, Razor Dive targets, versatility and kick reads (item 1903)

Base: `bots` ef211597822 (i1903bw landed). Staging: i1903bw's `den-key24.stage` / `den-key2.stage` as is, fresh suffixes,
no GM command.

| wave | run_id | build | +24 | +2 |
|---|---|---|---|---|
| 1 | 4 | 799fb198be1 (Brewmaster stand rows: Purifying Brew on charges, Celestial Infusion on cooldown, Black Ox Brew at 0 charges; Blackout Kick ahead of Keg Smash; Tiger Palm filler at 65 Energy) | a-h | j (cut by the wave 2 restart) |
| 2 | 5 | ea01a5e39a9 (+ Razor Dive on players only; stand Black Ox Brew after Celestial Infusion; gather Black Ox Brew at half health) | k-r | s |
| 3 | 5 | ea01a5e39a9 | t-z, ab | ac |

Readers: `survival24/` (the root repo's `i1903-survival24` readers; the party argument takes comma-separated two-letter
suffixes `RUN:k,l,ab` and the 12-character name cut), `stand_check.py`, `recovery_check.py`, `stand_sustain.py` (i1903bw),
`ref_tank_casts.py FROM TO` (the reference Brewmaster's casts: `ref-tank-casts-28-60.txt`), `run_readers.sh DB BW_DB OUTDIR`
(writes `tables/`). `audit/` = `docs/evidence/i1903-audit24/audit24.py` over all 24 +24 parties of the slice.
`tables/bots-stats-wave3-w.txt` = `bots stats` of party w in combat; `tables/razor-dive-cast-results.txt` = SmartAI cast
results of Razor Dive 1238440 (Logger.scripts.ai=2 in the slice's worldserver.conf): 0 ok, 71 SPELL_FAILED_LINE_OF_SIGHT,
172 SPELL_FAILED_PREVENTED_BY_MECHANIC.
Results and the open terms are in the run report of item 1903 (roadmap).
