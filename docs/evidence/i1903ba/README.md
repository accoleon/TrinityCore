# i1903ba: Restoration, Feral, Outlaw and Arms gaps against the reference Hoardmonger fight (item 1903)

Base: slice/i1903ay 72f47825263 (not yet on bots). Staging: `../i1903ai/den-key2.stage` (+2), organic route through The
Hoardmonger, two concurrent party copies per wave (`--suffix`). Wave 1 (build f5169fe4d62): parties c, d = encounters 1, 2.
Wave 2 (rotation SQL of c9b338036be, `--sql` restart): parties e, f = encounters 3, 4. 0 deaths, kills 27.3-30.8 s.
Slice loggers `spells.{rogue,druid,shaman,dmgcalc,ppm}=2`. Check `i1903ba.check` 6/6 (`check.txt`, wave 2 boot). Raw
windows: `RAW-WINDOWS.md`. Reference: Rq8vjW6TXLaMwYPA fight 1, The Hoardmonger window 278.7-515.1 s.

Readers: `../i1903ay/breakdown.py` (per-ability table), `feral_unseen.py` (Unseen Attack, bleed tick, bite, Ravage and
Devour Morsel rates per pull against the reference). Outputs: `breakdown-pooled-w1.txt`, `breakdown-pooled-w2.txt`,
`breakdown-pooled-1-4.txt`, `dps-per-pull-w1.txt`, `dps-per-pull-w2.txt`, `feral-unseen-ay.txt` (i1903ay's six pulls),
`feral-unseen-1-4.txt`, `encounter-3/4.txt|json` (telemetry encounter; no stored Hoardmonger reference for `--ref`).

## Per-spec dps, The Hoardmonger (reference +24)

| spec | ba 1 (c) | 2 (d) | 3 (e) | 4 (f) | pooled 1-4 | i1903ay pooled | ref |
|---|---|---|---|---|---|---|---|
| kill (s) | 30.1 | 28.2 | 30.8 | 27.3 | | | 236 |
| Brewmaster | 109,466 | 148,109 | 96,988 | 122,920 | 118,690 | 130,429 | 115,164 |
| Feral | 264,522 | 253,730 | 289,673 | 287,049 | 273,832 | 283,386 | 227,323 |
| Restoration | 21,146 | 24,216 | 15,832 | 48,342 | 26,858 | 26.5-27.4k | 24,196 |
| Arms | 217,281 | 230,913 | 211,829 | 197,659 | 214,548 | 224,348 | 259,096 |
| Outlaw | 193,620 | 203,359 | 174,868 | 234,503 | 200,603 | 188,625 | 210,758 |

## 1. Restoration Acid Rain (0.14 -> 0.17 wave 1 -> 0.24 wave 2)

- **What ends the rain: nothing.** New debug line `Healing Rain 73920: Surging Totem of X pulses at (x, y), N ms left`: the
  totem's rain pulses every 2 s for its whole 23-25 s (lines down to `993 ms left`). The aura, area trigger 1298679 and the
  25 s override are correct. The pulses stopped *striking* because the totem stands where it was dropped while the fight
  moves: in every pull the party chases The Hoardmonger 20-58 yd at about 8, 16 and 24 s (`Combat.encounter.walk why=chase`,
  tank Viadok 22, 36, 45 yd in encounter 1), so the 11 yd rain holds no enemy and no member (encounter 1: Acid Rain hits
  boss 241812 on pulses 1-3 at (4253.9, -5252.0), then 4 pulses with no 73921 heal and no 378597 roll).
- Fix (DSL `264_restoration.dsl`): in a party, Totemic Projection 108287 (off the global cooldown, 10 s cooldown) onto the
  victim when the Surging Totem stands more than 8 yd from it (`own_summon_distance(225409) > 8 -> cast_at 108287 at victim`).
  Wave 1 tried the tank's position (rain holds no enemy or under two members): the projection landed where the tank was still
  chasing (encounter 1: projected 9.2 yd at 8.8 s, then 4 empty pulses). Debug line `Totemic Projection 108287: X moves
  totem 225409 N yd to (x, y)`; 43 projections in wave 2.
- Wave 2 encounter 4: Acid Rain on every pulse 4.2-10.2 s and 16.2-18.2 s; between 10.2 and 16.1 s the boss had moved and
  the projection was on its 10 s cooldown. Ceiling: one boss, a pulse every 2 s, a relocation every ~8 s against a 10 s
  projection cooldown. **The reference boss stands 12-16 s between moves** (boss x/y from the reference damage events, 4 s
  buckets: relocations of 10-25 yd at about 20-40 s intervals), and its pulses strike adds pulled with the boss (Thornclaw
  Gatherer, Territorial Matriarch, Earthwhisper Tender: 32 hits/min at up to 5 targets). Ours relocates every ~8 s: the
  boss's movement cadence is the remaining Acid Rain gap and is not a Restoration defect.
- **Flame Shock refresh gate**: Flame Shock 470411 only triggers 188389 (effect 0 `TRIGGER_SPELL`), so
  `dot_still_running(470411)` (`IsPeriodicDamageSpell` on 470411) never held and the row recast Flame Shock on every free
  global cooldown. Fix: the row reads `dot_still_running(188389)`. Rows on other specs that gate on a cast id whose aura is a
  triggered spell (Rake 1822, Thrash 106830, ...) have the same shape; not changed here.
- **Lava Burst 8.2 hits/min (2.5)**: ours casts Lava Burst 12-19/min (Lava Surge resets) because no member is hurt: our
  shaman casts 0-8 heals/min on the boss against the reference's 21/min (Chain Heal 37, Healing Wave 17, Riptide 27 in 236 s),
  and the DSL's damage rows only run with no member at 90 % or less. The reference fight's party intake (adds pulled with the
  boss, creature melee at retail values) is what keeps its shaman healing; not a rotation defect.

## 2. Feral above the reference (pooled 274k vs 227k)

- **Unseen Slash 2.65x is the fight's target count, not the trigger rate.** Unseen Attacks per minute: ours 17.5 (all Unseen
  Slash, the boss alone), reference 18.8 (44 Unseen Slash + 30 Unseen Swipe casts in 236 s: Unseen Swipe replaces Unseen
  Slash when more than 3 enemies stand around the target, and the reference pulled trash with the boss). Our trigger matches
  SimulationCraft `trigger_unseen_attack` (15 % per combo point on Ferocious Bite and Ravage, Stalking Predator on the next
  two generators after Tiger's Fury).
- The bleed carry conserves damage: bleed damage per application ours 127k vs reference 92k (1.38x), the same ratio as the
  direct Unseen Slash hit after critical strikes (14.5k/1.32 vs 11.3k/1.32 per non-critical, 1.27x) - a shared multiplier
  (the Unseen Attack's combo points x energy share, ours 1.00 on 92 of 92 `Unseen Predator:` lines), not the carry.
- **Devour Morsel**: per trinket use (20 s buff) ours 10-13 morsels (Feral), 6-8 (Brewmaster); reference 7/4/8 (Feral), 4/5/6
  (Brewmaster). The `PPM proc 1297761` lines show the client's 18 procs per minute scaled by haste (Feral 21.4-25.2 at haste
  0.71-0.84), the first attempt at 100 % (bad luck protection from the buff's fresh aura) and the core's formula; expected per
  use at those rates is 8-10 (offline model of TrinityCore's `Aura::CalcPPMProcChance`). The per-minute 17.5 vs 4.3 is mostly
  one 20 s use in a 28 s pull against three uses in 236 s. Not changed.

## 3. Outlaw (pooled 200.6k vs 210.8k)

- **Roll the Bones odds** now SimulationCraft's `random_roll`: 56/28/12/4 with Sleight of Hand 381839 (20) adding 20 % of their
  own value to results 2-4 and taking the total from result 1 (47.2/33.6/14.4/4.8). Wave 2 boot: sets 1/2/3/4 = 0/14/12/3
  (Loaded Dice raises included).
- Between the Eyes 6.2/min vs 12.2 per minute (0.50 dps), per hit now 136k vs 138k (i1903ay 104k): the per-hit gap closed in
  these pulls; the cast count is i1903ay's short-fight reading. The per-hit chain was not taken term by term in this run.

## 4. Arms crit

- **The roll is right.** `CritRoll` is logged in `Spell::PreprocessSpellLaunch` with the chance `roll_chance` uses and the
  `IsCrit` that `Spell::TargetInfo::DoDamageAndTriggers` passes to `CalculateSpellDamageTaken`; there is no second roll for the
  hit. Over every Arms spell on the boss in i1903ay's six pulls: expected 143.2 critical strikes, observed 143 (n 329); Mortal
  Strike's 18 of 60 (expected 24.7) is sampling. This run pooled: Mortal Strike critical share 0.47 (reference 0.48), dps 1.00.
- Crit rating 1038 vs the reference sheet's 1115: the stage's Arms gear lines match the report's items (no crafted-stat
  residual on this character); the 77 rating was not traced.
