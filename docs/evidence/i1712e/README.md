# Item 1712: The Twin Fangs raid damage against Nek'zali, per spec

Roster: the vNkXcCVTYx2p8BZD#1 stage (`docs/reference/wcl/3421-raid-finder-twin-fangs.stage`), three concurrent copies
per side; Nek'zali: `3470-raid-finder-nekzali.stage`, two copies per after wave. Base bots 410dcb5963 (i1712d + i1794).

| side | build | enc | kill s | raid k/s | ratio vs vNkX 3418 |
|---|---|---|---|---|---|
| before | 410dcb5963 | 1 / 2 / 3 | 260.8 / 258.1 / 258.0 | 2131 / 2153 / 2154 | 0.62 / 0.63 / 0.63 |
| after1 (Ret DS 2+, Balance Starfall 2+, Feral 5 CP) | 366a89ff5a | 4 / 5 / 6 | 269.6 / 272.6 / 264.0 | 2061 / 2039 / 2105 | 0.60 / 0.60 / 0.62 |
| after2 (+ Apex Predator's Craving 4 %, Balance reverted, Ret Arbiter guard) | 27461569b8 | 9 / 10 / 11 | 264.1 / 271.1 / 264.6 | 2105 / 2050 / 2101 | 0.62 / 0.60 / 0.61 |
| Nek'zali after1 | 366a89ff5a | 7 / 8 | 141.8 / 143.1 | 2178 / 2158 | 1.07 / 1.06 (ref 2042) |
| Nek'zali after2 | 27461569b8 | 12 / 13 | 134.5 / 136.8 | 2297 / 2258 | 1.12 / 1.11 |

Per-spec k/s (spec_casts.py, pooled per side): Retribution 110.0 / 107.1 / 101.1; Balance 136.3 / 114.9 / 132.0;
Feral 75.5 / 76.3 / 58.5. The final branch keeps only the Feral changes (Retribution and Balance are back to the base).

Findings (`spec-casts-*.txt`, `*-move-refusals.txt`, telemetry files):
1. Our per-spec k/s is the same on both bosses (Shadow 84 vs 96, Arcane 166 vs 145, Balance 134 vs 114, Ret 111 vs 123);
   the retail references differ (Shadow 185 vs 91, Arcane 217 vs 131, Balance 207 vs 108). Retail's Twin Fangs per-cast
   is higher even for single-target spells at the same item level (Arcane Missiles 340 k vs 258 k per cast, Blade of
   Justice 223-395 k vs 179-185 k); ours per hit is unchanged between the bosses (Arcane Missiles 29.0 k vs 30.7 k).
2. Retail switches spenders on two targets (Ret Divine Storm 18-22/min over Final Verdict 9; Balance Starfall 15.7 over
   Starsurge 1.5). Ours made to do the same lost damage: our Divine Storm deals 32 k per target (retail 45-62 k), our
   Starfall 68 k per cast (retail 171 k) against 143 k per Starsurge. The defect is the spells' damage, not the gate.
3. Feral: Apex Predator's Craving 391881 had no spell_proc row: 100 % on every periodic tick, 391882 up 268 of 269 s
   (1 application, 396 refreshes), Ferocious Bite 36/min at 19-20 Energy. Fixed to Rip ticks at 4 %; Feral then plays
   energy-starved (Rake 15/min, NO_POWER refusals 30/min) and deals 58 k/s against the bugged 75 k/s (retail 205 k/s).
4. Demonology 31 k/s vs 248: Wild Imp Fel Firebolt 1.2 k per hit (5 k/s vs retail 63 k/s), no Felguard Burning Cleave.
5. Beast Mastery Wild Thrash 1264355 hits one twin per cast (25 hits / 28 casts, 23 k per cast; retail 590 k per cast):
   the pet stands at one twin, so the 300 % two-target bonus never applies.
6. Ranged movement on Twin Fangs is 2-3x Nek'zali's (Balance 141 vs 61 yd/min, Arcane 111 vs 51), casts/min 10-20 % lower.
   Balance Fury of Elune refused LINE_OF_SIGHT 7/min (its ground destination under the platform edge).
   Enhancement Flame Shock UNIT_NOT_INFRONT 8/min at the cleave spot (the other twin at 100-116 degrees).
