# Item 1712: Unholy Death Knight summons against vNkXcCVTYx2p8BZD#1 (The Twin Fangs 3421, raid finder)

Slice `i1712bg`, base bots c1e952d0a6, fix b47780aa10. Each wave: three concurrent raid finder raids from
`docs/reference/wcl/3421-raid-finder-twin-fangs.stage` (`stage-library compose`, `worldstate 31740 5`), auto strategy; the 75 bots
deleted (`reset.stage`) after the restart and re-created (`created` x75) before every wave; one pull per raid, no re-pulls.

| wave | build | pulls | Unholy k/s (vNkX 131.5) | raid ratio to 3418.1 | kill s | deaths |
|---|---|---|---|---|---|---|
| before | c1e952d0a6 | 1 2 3 | 128.7 140.5 133.2 | 0.93 0.93 0.98 | 171.9 172.0 164.0 | 0 0 0 |
| after 1 | b47780aa10 | 22 23 24 | 121.0 144.1 106.0 | 0.95 0.93 0.88 | 168.7 173.4 183.3 | 0 0 0 |
| after 2 | b47780aa10 | 25 26 27 | 129.4 117.0 143.2 | 0.94 0.90 0.94 | 170.8 179.2 170.0 | 0 0 0 |

Per summon spell: `pet-hits-before.txt`, `pet-hits-after.txt` (`pet_hits.py`: pre-critical amount per hit from the
`spells.dmgcalc` lines, hits, crit %, mean and critical hit from telemetry). Per ability: `gap-table.txt`, `unholy-waves.txt`.
Retail per hit by hit type: `wcl_hits.py`, `wcl_lord.py` (per Lord of the Dead instance). Check: `fix.check` (7 of 7).

## Causes

- Dreadblade pet crit 1250728 was counted twice: `ApplyPetCritMastery` cast it with base points = Dreadblade effect 6, and the owner's
  Dreadblade effect 5 (flat points to label 5503, which 1250728 carries) added the same amount again through the summon's spell
  modifier owner: 49-53% instead of 23-27%. Crit multiplier of a summon spell 2 x 1.15 x 1.49 = 3.43 -> 2 x 1.15 x 1.25 = 2.88.
  Now the aura takes its points from the label modifier only.
- Forbidden Sacrifice 1256576 added 3 Mastery points per application; the talent grants 3% of the displayed Mastery
  (SimulationCraft midnight: 3 / 1.8 points). Four overlapping applications were 12 points (Dreadblade minion damage +21.6%),
  now 6.67 (+12%). Dreadblade effects 2/3 (aura 429/531, 1.8 x Mastery) are the minion damage the summons take.
- Risen Ghoul Energy never moved: Claw 47468 carries SPELL_ATTR6_DO_NOT_CONSUME_RESOURCES (SpellMisc Attributes[6] 0x20) - it
  checks 40 Energy and spends none - and the script cast Claw 91776 / Sweeping Claws 91778 with TRIGGERED_FULL_MASK, which
  ignores their 40 Energy cost. The strike now pays its cost; the cooldown pacing is removed. Creature Energy regeneration
  (`Creature::Regenerate`, 20 per 2 s) is hastened by the owner's melee haste for a player-owned creature.

## Left

- Non-critical hits stay above retail after the fixes (Lord 10.0-10.2k vs ~8.2k outside the 4pc window, Magus Necrotic Bolt
  6.6k vs ~5.8k, Disease Cloud 5.7k vs 5.1k). The owner's Mastery is the cause: the staged gear has 586 Mastery rating
  (`bots stats Liagletox`) where retail's combatant info has 240 (haste 822 vs 1035, versatility 679 vs 772); the stage file
  notes it (`crafted-stats-unlogged (residual crit 35 haste 331 mastery -335 versatility 159)`). Dreadblade minion damage at
  ~21 vs ~13 gear points is ~1.15x. The Lord also averages ~33 magus seconds per sacrifice against ~26 estimated from the retail
  summon timeline (D = 15 s).
- Festering Strike (gap 3) and Epidemic Order 1300330 were not worked.
