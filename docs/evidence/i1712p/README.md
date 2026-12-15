# Item 1712: destination line of sight (Fury of Elune, Implosion) and Unholy on The Twin Fangs (3421, raid finder)

Slice `i1712p`. Each wave is concurrent raids composed by `mkwave.py` (two-letter suffixes): vNkX twice + YrXcwT3CxzbGtPQg#6
(`finder 3316`, `cleared 3470`, `worldstate 31740 5`); the final wave adds Nek'zali vNkX#3 and 4FPYv9xTKHgcLfrM#2. Each
wave's bots were logged out (`park-*.stage`) before the next restart.

| wave | build | pulls |
|---|---|---|
| before | c85db5b4e5 (base) | 1 2 3 |
| after | bd6fac453d (destination line of sight) | 4 5 6 |
| final | fb047de4e0 (rebased on bots bf33e5875b + Putrefy / Lord of the Dead) | 7 8 9; Nek'zali 10 11 |

Files: `pulls.txt` (`pulls.py`), `before-los.txt` / `after-los.txt` / `final-los.txt` (`los.py`: Fury of Elune 202770
casts and line-of-sight refusals per minute per Balance Druid, and every SPELL_FAILED_LINE_OF_SIGHT refusal of the pull),
`balance-abilities.txt`, `demonology-abilities.txt`, `unholy-abilities.txt` (`spec_abilities.py`), `retail-unholy.txt`
(`retail_abilities.py` over `retail-events-unholy.json`), `wall-case.txt`, `research-unholy.md` (SimulationCraft
midnight reading), telemetry per pull `*-enc<N>.txt|json` (`telemetry encounter N --ref`; Nek'zali against its own
roster's reference), `final.check` / `final-check.txt`, `RAW-WINDOWS.md`.

## A. Destination line of sight

`Spell::CheckCast` tested a destination with `WorldObject::IsWithinLOS(x, y, z)`: the caster's eye to the destination
raised by the caster's own collision height. Fury of Elune and Implosion take the target's feet as the destination;
the twins stand in the venom (z 464.55) below the platform edge (z 468.4), so the edge hides the feet while the unit
check (eye to the boss's hit sphere) passes. Upstream TrinityCore has the same check since 16300d0914 (2012); AzerothCore,
CataclysmPreservationProject, RoleplayCore and LoA-Pandaria do the same (AzerothCore adds an owner-height variant for
game objects). Fix: when the raw check fails, a destination that the explicit object target stands on (2D within its
combat reach, z within its height), else one a live unit stands on, is measured with the unit-to-unit check
(`Spell::IsDestAtUnitWithinLOS`). A destination with no unit on it keeps the raw check.

| | Fury of Elune casts/min | line-of-sight refusals/min | Fury of Elune 211545 k/s per Balance | Implosion 196278 |
|---|---|---|---|---|
| retail (Druid-Balance 1) | 2.62 | - | - | - |
| before (1-3) | 1.06 / 1.33 / 1.05 | 5.58 / 4.26 / 4.99 | 2.5 | 0 (12-13 Implosion casts per pull, no explosion) |
| after (4-6) | 2.33 / 2.14 / 2.26 | 0 / 0 / 0 | 10.2 | 5.7 k/s, 38.2 hits/min |
| final (7-9) | 2.34 / 2.40 / 2.22 | 0 / 0 / 0 | | |

The Implosion `disables` row (i1712n) is dropped by `2026_12_14_30_world_unholy_putrefy_lord_of_the_dead.sql`.
Wall case (`wall-case.txt`): a Kobold Vermin through the Gilded Rose wall refuses Fury of Elune and Moonfire with 71;
the same summon in the open takes Fury of Elune (0).

## B. Unholy (retail DeathKnight-Unholy 1, 131.5 k/s; vNkX table)

Retail breakdown (`retail-unholy.txt`, events of the listed abilities): Lord of the Dead's Necrotic Bolt 1297086 22.9 k/s
(70 hits/min, 19.6 k mean), Perfected Guillotine 17.2 (item effect), Melee 7.8, Dread Plague 4.8, Vampiric Strike 4.4,
Virulent Plague 4.3, Epidemic 2.9, Lesser Ghoul melee 2.4, Abomination 1.8, Festering Scythe 1.8, Soul Reaper 1.8,
Scourge Strike 1.2, Festering Strike 0.9; the table adds Putrefy 1247378 9.3 k/s (8 casts, 187 k a cast).

| ability | retail k/s | before k/s | final k/s | cause | fix |
|---|---|---|---|---|---|
| Putrefy 1277016 + 390220 | 9.3 | 0 (3.6 casts/min, dummy with no script) | 3.2 (strike 19.6 k, explosion 17.5 k) | no script | `spell_dk_putrefy`: per ghoul (Putrid Echoes consumes up to 2 charges) the strike and the explosion after 0.5 s |
| Lord of the Dead 1297086 | 22.9 (70 hits/min) | 0 | 1.3 (8.4 hits/min, 9.2 k) | no magus or lord: talent 1256813 unscripted, creatures 163366 / 264321 with no AI | each putrefied ghoul raises a Magus (15 s); 3 magi become the Lord (15 s, +1% per second they had left); `npc_dk_magus_of_the_dead` casts Necrotic Bolt / Withering Grasp with the 12.1 2pc |
| Magus of the Dead (1297055, 1297091) | 3.8 % share at 3470 (i1716) | 0 | ~0.4 | as above | as above |
| total (`unholy-abilities.txt`) | 131.5 | 51.6 | 53.0 | | |

Open (not fixed, see report): retail's Lord casts 70 bolts a minute (more than one Lord at a time): the other putrefy
sources (Soul Reaper's ghouls, Forbidden Knowledge's ghouls, Army of the Dead orders; SimulationCraft
`summon_lesser_ghoul_t`) are not ported; Putrefy per cast 1/3 of retail; Unholy active 63 %; Soul Reaper refused for
TARGET_AURASTATE (below 35 % only) 6.2/min, the rotation falls through.
