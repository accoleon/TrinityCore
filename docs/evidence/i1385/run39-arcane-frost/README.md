# Arcane and Frost mage: 12.1 class sets, Arcane Soul, Touch of the Magi window, Frost rotation (slice i1385ag)

Nek'zali the Soulcoiler (DungeonEncounter 3470), raid finder wing 3316. Retail reference: `../run31-caster-rotations/wcl-nekzali-arcane-low.txt`
(Arcane share and casts/min), `wcl-nekzali-*-per-hit.txt` (`wcl_per_hit.py`: each spell's mean hit over Arcane Blast's / Ice Lance's),
`wcl-nekzali-frost-low.txt` (Frost mix).

| file | what |
|---|---|
| `dummy-ga.stage` / `dummy-before.txt` | Arcane + Frost mage at the lone Raider's Training Dummy (spawn 850249), wing1-bf gear, default builds; bots-branch binary 1332d1f03f; `dummy_mix.py` over 180 s |
| `dummy-gb.stage` / `dummy-after.txt` | the same on binary dd79626a2c (class set scripts, Arcane Soul Barrage, 25-stack Salvo, Frost rotation) |
| `wing1-gc.stage` -> `pull-encounter-1.*` | organic wing 1 run, binary 7a5b7ab98a (dd79626a2c + set_bonus rows): kill 7:03 |
| `wing1-gd.stage` -> `pull-encounter-2.*` | binary c634414361 (+ Touch of the Magi window, Frost 4pc on a successful cast): wipe 9:27 (Latent Cultist deaths) |
| `wing1-ge.stage` -> `pull-encounter-3.*` | binary c634414361: kill 6:46 |
| `set_bonus.py` -> `set-bonus-pull{1,2,3}.txt` | `Combat.metrics.set_bonus` rows per bot and set spell |
| `dmgmods-class-sets.txt`, `dmgmods-cumulative-power.txt` | `.bots dmgmods` reads: each set modifier on its spells, Cumulative Power on Arcane Blast / Prismatic Bolt |
| `dsl/native/62_arcane.dsl`, `dsl/native/64_frost.dsl` | the changed rotations, compiled into `2026_12_09_15_characters_bot_rotation_arcane_frost.sql` |

## Results (vs_ref = DPS / Warcraft Logs raid finder median)

| | run 35 pull 10 | dummy before | dummy after | pull 1 (kill 423 s) | pull 2 (wipe) | pull 3 (kill 406 s) |
|---|---|---|---|---|---|---|
| Arcane | 34643 (0.24) | 107841 | 131187 | 73318 (0.52) | 66176 (0.47) | 72471 (0.51) |
| Frost | 49145 (0.75) | 50812 | 56875 | 52733 (0.81) | 39700 (0.61) | 48127 (0.73) |

Arcane damage share, pull 3 vs retail: Arcane Missiles 30.1 / 31.9, Prismatic Bolt 23.4 / 16.9, Arcane Barrage 20.3 / 21.3,
Arcane Orb 7.8 / 3.6, Arcane Blast 5.2 / 7.9 (casts 2.5/min / 6.6), Touch of the Magi 4.0 / 4.6, Meteorite 2.8 / 5.4.
Mean hit over Arcane Blast's, pull 1 vs retail: Prismatic Bolt 4.44 / 4.27, Arcane Missiles 0.37 / 0.30, Arcane Orb 0.33 / 0.31,
Meteorite 0.08 / 0.08, Arcane Barrage 0.81 / 1.59, Touch of the Magi 2.10 / 4.48. Arcane Blast's own mean hit is 66.8k against
retail's 108k median.

Remaining Arcane gap: Arcane Barrage and Touch of the Magi deal about half of retail's hit relative to Arcane Blast, and every
hit is about 0.6 of retail's absolute size; Prismatic Bolt's share runs 6.5 points over retail because its own per-hit ratio
is right while Barrage and Touch of the Magi are short.

Frost: the old rotation cast no Frostbolt, Flurry, Frozen Orb, Ray of Frost or Glacial Spike (rules without a target, Glacial
Spike gated on `knows(199786)`, which the override never answers). Now Glacial Spike 14.6 / 14.3 retail and Ray of Frost 16.2 /
10.1; Ice Lance still takes every free global cooldown at full mana (Fingers of Frost 44544 read at 2 stacks after `saveall` with
no Frostbolt cast), so Frostbolt and Flurry stay near zero and Shatter is 51-53% against 29.9%.
