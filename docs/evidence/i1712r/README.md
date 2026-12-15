# Item 1712: Unholy Death Knight on The Twin Fangs (3421, raid finder): magus sources, Blightburst, Soul Reaper

Slice `i1712r`. Each wave is concurrent raids composed by `../i1712p/mkwave.py` (two-letter suffixes): vNkXcCVTYx2p8BZD#1
three times + YrXcwT3CxzbGtPQg#6 (`finder 3316`, `cleared 3470`, `worldstate 31740 5`); the final wave adds Nek'zali
4FPYv9xTKHgcLfrM#2 and T39wyHdYvPLpJMRG#43 (both rosters hold an Unholy Death Knight). Each wave's bots were logged out
(`park-*.stage`) before the next restart. The YrXc roster has no Unholy Death Knight (pulls 4, 8, 12).

| wave | build | pulls |
|---|---|---|
| before | 8716ef91ce (base) | 1 2 3 (4) |
| after | 133b829ad2, rebased as 5d9840fecf (magus sources, Forbidden Knowledge, Blightburst, Reaping, Soul Reaper ghouls and gate) | 5 6 7 (8) |
| final | f435a04df5, rebased as 18a24859f1 (after + 12.1 Class Set 4pc on Necrotic Bolt / Withering Grasp) | 9 10 11 (12); Nek'zali 13 14 |

Files: `pulls.txt` (`pulls.py`: kill time, raid k/s against vNkX 3418.1 k/s, Unholy k/s, deaths), `unholy-abilities.txt`
(`../i1712p/spec_abilities.py`, per Unholy player), `dk-activity.txt` (`dk.py`: active %, casts/min, Soul Reaper casts and
refusals, idle gaps, out_of_range skips), `magus-sources.txt` (Server.log `spells.dk` debug lines per wave), telemetry
per pull `*-enc<N>.txt|json` (`telemetry encounter N --ref`; Nek'zali against its own roster's reference),
`RAW-WINDOWS.md`. Retail rows: `../i1712p/retail-unholy.txt` (vNkX DeathKnight-Unholy 1, 131.5 k/s).

## Per ability (k/s per Unholy player; hits/min where it matters)

| ability | retail | before (1-3) | after (5-7) | final (9-11) |
|---|---|---|---|---|
| Lord of the Dead Necrotic Bolt 1297086 | 22.9 (70/min, 19.6 k) | 1.3 (8.7/min, 8.7 k) | 4.6 (26.4/min, 10.4 k) | 6.5 (28.4/min, 13.7 k) |
| Putrefy strike 1277016 + explosion 390220 | 9.3 (table, all putrefies) | 3.1 | 6.8 | 7.5 |
| Blightburst erupts 1241171 + 1241167 | (in the plagues) | 1.6 (Blightfall only) | 1.9 | 1.8 |
| Dread Plague 1240996 | 4.8 (33/min) | 2.4 (22/min) | 2.5 (18/min) | 2.4 (18/min) |
| Virulent Plague 191587 | 4.3 (71/min) | 1.9 (42/min) | 2.0 (36/min) | 1.9 (36/min) |
| Vampiric Strike 433895 | 4.4 | 1.3 | 2.5 | 1.9 |
| Soul Reaper 343294 | 1.8 (1.9 casts/min) | 0.9 (1.0) | 1.9 (2.4) | 1.5 (1.6) |
| Magus Necrotic Bolt 1297055 | - | 0.2 | 0.5 | 0.6 |
| melee (owner + pets, spell 0) | 7.8 owner, 2.4 Lesser Ghoul | 24.6 | 36.3 | 28.6 |
| total | 131.5 | 55.8 | 85.5 | 72.2 |

The after/final difference is not the 4pc: the final wave's pull 10 Death Knight idled 48 % of the pull (below) and the
item proc Perfected Guillotine 1306604 fell 11.8 -> 7.7 k/s. Necrotic Bolt per hit rose 10.4 -> 13.7 k with the 4pc.

## Causes and fixes (`src/server/scripts/Spells/spell_dk.cpp`, `spell_dk_lord_of_the_dead_impl`)

1. **Magus sources.** Only Putrefy's ghouls raised a magus, and the Lord check ran only then. SimulationCraft midnight
   `magus_pet_t::arise` counts every magus; `lesser_ghoul_pet_t::putrefy_ghoul` runs for Putrefy's ghouls and for
   Forbidden Knowledge 1256566's ghouls (`dread_plague_t::tick`: effect 2 = 20 % per Dread Plague tick); Soul Reaper's
   ghouls putrefy only with the MID3 2pc (not in this tier), Army of the Dead's ghouls take Orders, not putrefy. Fixes:
   `SummonLordIfReady` after every magus; `spell_dk_dread_plague_forbidden_knowledge` (1240996 tick roll -> putrefy after
   0.5 s); Magus of the Dead 390196 on Dark Transformation (`spell_dk_dark_transformation_magus`) and Army of the Dead
   (`spell_dk_army_of_the_dead_magus`), 15 s (effect 0). Magi per Death Knight per minute after: Putrefy 3.5, Forbidden
   Knowledge 3.4, Dark Transformation 1.4, Army 0.8; Lords 2.3/min (`magus-sources.txt`).
2. **Forbidden Knowledge 1256565** (each putrefy): +1 Lesser Ghoul stack (effect 1) and Forbidden Sacrifice 1256576 with
   3 Mastery points (effect 0), overlapping applications summed (`AddForbiddenSacrifice`).
3. **Blightburst 1254552** (missing): the strike extends Dread Plague, the explosion Virulent Plague by 3 s (effect 0)
   and deals 35 % (effect 1) of those 3 s through the erupt spells; an unaffected target gets the plague
   (`spell_dk_putrefy_blightburst` on 1277016 and 390220). The tick is taken before the caster's percent modifiers, which
   the erupt applies itself.
4. **Soul Reaper.** Refused SPELL_FAILED_TARGET_AURASTATE 5.0-6.3/min: the AoE rule cast it at any health. Rotation:
   both Soul Reaper rules gate on `target_hp_pct < 35 or has_aura(1242654)`; Reaping 377514 now grants Reaping 1242654 on
   Dark Transformation (any target, cooldown reset by its effect 1). Soul Reaper consumes up to 3 Lesser Ghoul stacks
   into Lesser Ghouls 275430 (`spell_dk_soul_reaper_lesser_ghoul`, SimulationCraft `soul_reaper_t::execute`). Refusals
   -> 0-0.5/min, casts 1.0 -> 1.6-2.7/min.
5. **12.1 Class Set 4pc 1296655**: Necrotic Bolt +130 % (effect 0) and Withering Grasp +130 % (effect 1) below 35 %
   (effect 2) health (`ApplyClassSet4pc`).

## Open

- **Unholy idle 32-48 % of the pull (active 50-69 % vs retail 96 %).** `dk-activity.txt`: the long idle windows are
  `out_of_range` skips of Festering Strike 85948 and Soul Reaper 343294 (Combat Range, max 30.83 yd centre to centre on
  the twins) while the bot stands 36.27 yd from Vexhul's centre, where melee-range spells (Vampiric Strike, Death Coil at
  `cast_distance` 6.8) still land. The stand is set by `pull melee_gate {"what":"stand","why":"ledge_drop"}` and
  `spacing posture take_spot_behind`; with no Festering Strike there are no Lesser Ghoul stacks, so Scourge Strike is
  false too and the rotation runs dry (pull 10: four windows of 9-13 s, 106 s idle). Framework positioning (item 1712
  scope; not a Death Knight script), not changed here.
- Lord of the Dead 28 vs 70 bolts/min: retail's Dread Plague ticks every ~1.45 s on its host (Ebon Fever gives ours
  2.25 s, measured), so Forbidden Knowledge rouses ~2x as many ghouls in retail. The retail period is not explained by
  Ebon Fever 207269 alone; Dread Plague has no haste-affects-periodic attribute in the DB2.
