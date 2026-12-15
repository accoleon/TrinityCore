# Item 1712: Unholy Death Knight on The Twin Fangs (3421, raid finder): Festering Scythe, plague erupts, magus cast speed, Lesser Ghoul damage

Slice `i1712ar`. Each wave: vNkXcCVTYx2p8BZD#1 three times + YrXcwT3CxzbGtPQg#6 (no Unholy) + Nek'zali 4FPYv9xTKHgcLfrM#2 and
T39wyHdYvPLpJMRG#43 (after waves), composed by `../i1712p/mkwave.py`; each wave logged out (`park-*.stage`) before a restart.

| wave | build | Twin Fangs pulls | Nek'zali |
|---|---|---|---|
| before | 8eea19493f (base) | 1 2 3 (4) | - |
| after1 | 64acec7079 Festering Scythe, Scourge Strike / Vampiric Strike erupt (one tick), magus/Lord owner cast speed, Unholy Aura | 5 6 7 (8) | 9 10 |
| after2 | e143577921 + Lesser Ghoul owner attack power share, Festering Strike keep-up rule | 11 12 13 (14) | 15 |
| after3 | be7ecfee81 + erupt at 35% of the plague's full-duration damage | 17 18 19 (20) | 21 22 |

Files: `pulls.txt` (kill, raid k/s vs vNkX 3418 k/s, Unholy k/s, deaths), `*-unholy-abilities.txt` (per ability k/s, hits/min, per
hit, crit, casts/min), `*-dk-activity.txt`, telemetry `*-enc<N>.txt|json`, `RAW-WINDOWS.md`.

Retail per ability (vNkX DeathKnight-Unholy, `wcl-ref events`): Lord Necrotic Bolt 22.9 (70/min), Perfected Guillotine 17.2,
Dread Plague erupt 6.8, Withering Grasp 5.7, Putrefy 5.4+3.9, Dread Plague 4.8 (33/min, 1.46 s), Virulent Plague erupt 4.8,
Vampiric Strike 4.4, Virulent Plague 4.3 (71/min), Epidemic 2.9, Festering Scythe 1.8 (6/min), melee (owner + pets) ~14.5.
