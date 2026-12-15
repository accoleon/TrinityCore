# Item 1712: Demonology Warlock on The Twin Fangs (3421, raid finder) against vNkXcCVTYx2p8BZD#1

Slice `i1712aw`. Each wave is three concurrent raid finder raids from `docs/reference/wcl/3421-raid-finder-twin-fangs.stage`
(`stage-library compose`, three copies; `finder` + `cleared` + `worldstate 31740 5`), logged out with `park.stage` (one
`.bots logout` per bot) after each wave. `Logger.spells.warlock=2` and `Logger.spells.dmgcalc` (own DmgCalc.log) in the slice
config only.

| wave | build | pulls |
|---|---|---|
| before | 60d30bb53d (base) | 1 2 3 |
| after | 5532c3d814 (Deadly Venom players only, live Demonic Power) | 4 5 6 |

Files: `before-enc*.txt|json`, `after-enc*.txt|json` (`telemetry encounter N --ref`), `demonology-abilities.txt` (ours per
player: k/s, hits/min, per hit, crit %, casts/min; `spec_abilities.py`), `retail-abilities.txt` (the reference player and
its demons, `retail_abilities.py` over `wcl-ref events 3421 --type damage`; the Felguard's player-given name is replaced).

## Per pull

| enc | side | kill s | raid k/s | vs vNkX 3418 | Demonology k/s | vs 248.1 | deaths |
|---|---|---|---|---|---|---|---|
| 1 | before | 201.8 | 2719.0 | 0.80 | 203.1 | 0.82 | 0 |
| 2 | before | 199.8 | 2745.1 | 0.80 | 200.4 | 0.81 | 0 |
| 3 | before | 204.6 | 2680.9 | 0.78 | 182.4 | 0.74 | 0 |
| 4 | after | 193.4 | 2835.9 | 0.83 | 194.4 | 0.78 | 0 |
| 5 | after | 198.5 | 2764.0 | 0.81 | 226.6 | 0.91 | 0 |
| 6 | after | 193.9 | 2829.5 | 0.83 | 210.1 | 0.85 | 0 |

Demonology median 200.4 -> 210.1 k/s, worst 182.4 -> 194.4. Deadly Venom 1297338 ticks on non-player units: 3123 (141
kills: 36 Dreadstalkers, 6 Felguards, 3 Demonic Tyrants, hunter pets, ghouls, Chi-Ji ...) before, 0 after; the reference
kill has none on a non-player.

## Causes and fixes

- Deadly Venom: the venom liquid (LiquidType 1294, SpellID 1315732) applied its aura to every unit `IsControlledByPlayer`
  (`Unit::ProcessTerrainStatusUpdate`), so melee demons standing at the twins died in it (a Felguard had ~211k health against
  20k a tick). Retail deals it to players only ("while players are within it"). Fix: `spell_deadly_venom_liquid_contact`
  (boss_the_venomous_abyss.cpp) fails 1315732 on a non-player caster.
- Demonic Power 1276788 was snapshotted at the Tyrant's arrival; SimulationCraft triggers it on each Wild Imp / Dreadstalker
  arise and decrements it on demise. Fix: the Tyrant re-reads the live count every 250 ms.

## Open (read, not fixed)

1. Burning Cleave per hit 128k (after) against retail 54.5k: the Tyrant's `pctDone` is ~2.3 before Demonic Power (DmgCalc:
   steps of ~0.7 per 3 imps) against retail's ~1.2-1.5 total; the extra modifier is not identified. Hits/min 15.4 against
   34.5: the first Tyrant reaches one twin only (the tanks hold them apart), a later one loses its target when a twin submerges.
2. Felstorm 89751 (retail 1.9 k/s, 22.5 ticks/min): the Felguard never learns it. `SpellMgr::LoadPetLevelupSpellMap`
   skips a family skill line spell whose `SpellLevel` is 0 (Felstorm's SpellLevels row is all 0), no `creature_template_spell`
   row gives it to 17252, and its Attributes9 has AUTOCAST_OFF_BY_DEFAULT, so it also needs a rotation `petcast`.
3. Melee demons re-path: the warlock's target flips between Ithraz, Vexhul and Spawn of Vexhul every few seconds
   (`Combat target assist` events), and the Dreadstalkers, Felguard and Tyrant follow each switch (`UpdateOwnerVictim`, BotAI
   pet assist): some Dreadstalker pairs swing 2-6 times in a 12 s life. Dreadbite 18.6 hits/min against 43.1.
4. Felguard melee every 2.0 s (no haste) against retail 1.47 s (40.8 hits/min).
5. Infernal Bolt 0.9 casts/min against 1.5: one proc per Mother of Chaos ritual; the rate follows the ritual count, and one
   cast a pull was lost to its target dying.
6. Charhound (Bile Spit 267997, 1.7 k/s retail) is never summoned here.
