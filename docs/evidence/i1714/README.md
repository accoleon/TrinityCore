# Ula'tek (DungeonEncounter 3492), raid finder wing 3319

Reference: the stored kill `docs/reference/venomous-abyss-wcl/3492-ulatek.txt` (415.5 s, stages at 0, 153.6, 294.9,
348.3 s, raid damage done 1.14 M/s, 17 deaths). Band: 415.5-519.4 s.

| pulls | code | kill s | deaths | raid dps | dps specs vs reference (median) |
|---|---|---|---|---|---|
| e4-e6 | branch point | 273.8 / 271.3 / 278.4 | 0 | | `spec-baseline.txt` |
| e10-e12 | raid finder timeline | 354.8 / 357.8 / 351.6 | 0 | 1.29-1.30 M | `spec-fix1.txt` (Warcraft Logs median) |
| e22-e24 | + Mother's Wrath damage | 353.8 / 356.1 / 357.7 | 0 | 1.29-1.30 M | 1.31 / 1.40 / 1.34 (`spec-mw-vs-reference.txt`) |
| e31-e33 | + Stage Three abilities | 357.7 / 353.9 / 353.3 | 0 | 1.29-1.31 M | 1.34 / 1.37 / 1.32 (`spec-stage3-vs-reference.txt`) |

Every pull is faster than the band. Shared health pool (Ula'tek, Gore Rattle and on retail the Venomous Heart):
Stage One ends at 157 s with the pool at 29.8-30.3% here, at 39.5% on retail (`wcl/ulatek_health_position.out`);
Stage Two after Ula'tek surfaces takes 23 s here to reach 20% (retail 39-55 s); Stage Three takes 44-48 s here
(retail 66-67 s) and ends before Circling Prey (49.7 s) and Submerge (57.8 s), so those two never fire in a pull.

Files: `pull-3492-eN.{txt,json}` (telemetry encounter report, `--wcl`), `taken-3492-eN-vs-reference.txt` (damage taken
by ability against the reference kill; the column header says "retail raid finder median" but the file read is the
reference kill), `wcl/spec_vs_reference.py` (spec ratios and band), `acceptance.check` / `acceptance-stage3.out`.
