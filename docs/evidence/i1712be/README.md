# Item 1712: Unholy Death Knight pets against vNkXcCVTYx2p8BZD#1 (The Twin Fangs 3421, raid finder)

Slice `i1712be`, base bots cd25374758. Each wave: three concurrent raid finder raids from
`docs/reference/wcl/3421-raid-finder-twin-fangs.stage` (`stage-library compose`, `worldstate 31740 5`), auto strategy, the 75
bots deleted (`reset.stage`) after the restart and re-created (`created` x75) before every wave; one pull per raid, no re-pulls.

| wave | build | pulls | Unholy k/s (vNkX 131.5) | raid k/s / ratio to 3418.1 | kill s | deaths |
|---|---|---|---|---|---|---|
| before | cd25374758 (base) | 1 2 3 | 129.0 135.9 121.7 | 3308 0.97, 3293 0.96, 3088 0.90 | 165.8 166.6 177.6 | 0 0 0 |
| after 1 | c27101d16d pet fixes | 4 5 6 | 158.5 143.5 130.0 | 3068 0.90, 3250 0.95, 3184 0.93 | 178.8 168.8 172.2 | 0 0 0 |
| after 2 | 42a5c4effe + rune pooling | 7 8 9 | 149.8 149.5 140.1 | 3342 0.98, 3219 0.94, 3369 0.99 | 164.1 170.4 162.8 | 0 0 0 |
| after 3 | 72bfa96161 + Sweeping Claws | 10 11 12 | 157.0 144.6 143.9 | 2982 0.87, 3299 0.97, 3214 0.94 | 184.0 166.3 170.6 | 0 0 0 |

Per ability per wave: `gap-table.txt` (`gap_table.py`), with hits, crit % and per hit: `unholy-waves.txt` (`unholy_waves.py`).
Telemetry per pull: `{before,after1,after2,after3}-encN.{txt,json}`. Check: `fix.check`.

## Causes and fixes

- Lesser Ghoul 237409 had no AI: no Claw 199373, unhasted 2.0 s swings. `npc_dk_lesser_ghoul` casts Claw at 40 Energy
  (100 at spawn, 10/s at the owner's haste, 1.5 s global cooldown) and hastes its swings by the owner's melee haste.
  Claw 0 -> 1.6 k/s (457 hits/pull at 598, retail 311 at 626); melee 393 -> 664 hits/pull, 411 -> 589 per hit (retail 568 at 652).
- Pet and guardian melee swings lacked the owner's Versatility (`Unit::MeleeDamageBonusDone`: only spells took it).
- Mastery: Dreadblade 77515 effect 6 (pet crit 1250728) and Grave Mastery 1238900 (1238902) were never on any summon:
  `ApplyPetCritMastery` / `EmpowerSummon` put both on Lesser Ghouls, Magus, Lord of the Dead, Abomination, Blood Beast and the
  Risen Ghoul (SimulationCraft midnight death_knight_pet_t::arise). Death Order per hit 2513 -> 3395 (retail 3361).
- Risen Ghoul 26125: its autocast Claw 47468 is a Dummy (163 casts/pull, 0 damage). `spell_dk_ghoul_claw` strikes with Claw 91776,
  or Sweeping Claws 91778 during Dark Transformation 1233448 (91778's CasterAuraSpell 63560 is ignored: result 26 before);
  the ghoul's Energy is never spent, so each strike puts 47468 on a 40 / (10 x haste) s wait. Its attack power was
  2 x (0.7 x owner Strength) + 0.22 x owner AP (melee 4247 per hit, retail 2044); it is now 0.474 x owner AP
  (SimulationCraft ghoul_pet_t): 2532 per hit.
- Rotation: Festering Strike stays at 6-7 casts/pull (retail 17) with the rune pooling rule; the Festering Scythe buff 1241077
  lasts 25 s (DurationIndex 63) and the rule casts Festering Strike only as it expires or at 0 Lesser Ghoul stacks. The retail
  timeline (`wcl-ref events 3421 --ability 85948,458128,55090,433895,1254252`) shows Festering Strike then Festering Scythe every
  ~4 s from the pull with one Lesser Ghoul stack event per ~4-5 s, so retail's stack economy differs from ours (Festering
  Strike grants 2-3 stacks here).

## Left (after 3 against retail, k/s)

Over: Lord of the Dead +6.1 (per hit 25814 at 33% crit, retail 19599 at 41%: the base is ~1.4x retail's with the crit auras),
Abomination +2.2, Magus +1.2, Perfected Guillotine +6.6 (owner proc, 36 hits vs 27), Scourge Strike +3.1.
Under: Vampiric Strike -2.4, Festering Strike + Scythe -1.9, Dread Plague -2.4, Virulent Plague -1.7, Risen Ghoul -0.8
(Sweeping Claws 23 hits/pull, one target, retail 47), Epidemic Order (retail 1.2, ours 0).
