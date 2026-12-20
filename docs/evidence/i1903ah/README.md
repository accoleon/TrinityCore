# i1903ah: Outlaw shared multiplier, Arms Deep Wounds / Master of Warfare / Bloodletting, Brewmaster Spinning Crane Kick (item 1903)

Base bots 4640dc8aab9. Offline: inputs in `RAW-WINDOWS.md`; scripts `refmul.py` / `buffsplit.py` read `i1903q-ref-hoard.json` and
`i1903q-ref-casts.json` from the working directory (output `ref-sinister-strike.txt`). Boot: `boot.check` / `boot-check.txt` 6/6 PASS.

## Outlaw: no shared multiplier besides Mystic Touch

- Coefficients equal SimulationCraft's 12.x data (`sc_spell_data.inc`): Sinister Strike 193315 AP 1.223, Pistol Shot 185763 0.834,
  Dispatch 2098 0.6116, Between the Eyes 315341 0.751 (+4 % Outlaw-bit modifier), Outlaw Rogue 137036 effects 0/1 51, 4 415,
  6 70, 7 50 - the same as our DB2.
- Perfected Guillotine 1306624, rebuilt per hit: damage = item amount x (1 + 2 % x missing health %). Reference base after
  removing Versatility at cast: 50,056 (Farover, 5.9 % missing) and 50,183 (Tomelvis, 8.8 % missing); ours (dmgcalc `base`, the
  amount before Versatility, smallest missing health) 50,541 warrior / 51,119 rogue. Equal: the earlier 0.74 is the boss-health
  mix (reference hits span 6-98 % missing) and Versatility, not a missing multiplier.
- Sinister Strike, non-crit, Adrenaline Rush + Between the Eyes + Triple Threat on both: reference 20,660 before armor = AP 4,080
  x 1.223 x 4.140 with Versatility 30.6 % -> 3.170 without it; ours 15,190 = AP 3,865 x 1.223 x 3.214, pctDone 1.2967 (Versatility
  only: rating + Mark of the Wild 3 + Thief's Versatility 3) x spellmod 2.479 (13750 p20, 315341 p14, 1214935 p20, 137036 p51)
  -> 2.479. Ratio 0.78. Without Adrenaline Rush (reference median 2.406, n 18; ours 2.066) 0.86. No talent or buff of the reference
  build carries a damage modifier on Sinister Strike's class mask (0, 0x400000, 0, 4) or labels (16, 20, 292) beyond the four
  above (talent-audit `rogue-outlaw.txt` scan).
- Found and fixed: Mystic Touch 113746 (Physical damage taken +5 %) was never applied - the monk passive 8647 is a dummy with
  DB2 proc flags and had no script (SimulationCraft `monk_action_t::impact` -> `trigger_mystic_touch` on every monk hit). Every
  Physical hit of the party on a target the monk hit is x1.05: Sinister Strike 0.78 -> 0.82 (0.86 -> 0.90 without Adrenaline Rush).
- Found and fixed: SPELL_AURA_MOD_CRIT_CHANCE_FOR_CASTER_WITH_ABILITIES (308) never applied to melee or ranged abilities
  (`Unit::SpellCritChanceTaken` skipped it for them, assuming `GetUnitCriticalChanceTaken` added it; that function adds only 306).
  This is Fazed 441224 effect 4 for the Trickster abilities and Rend 388539 effect 1 (Bloodletting) for the warrior.
- Still open: the Adrenaline Rush share (reference with/without 1.28 vs ours 1.20: our 13750 p20 is Menacing Rush 1256630's
  effect 1 on Adrenaline Rush effect 3); Fazed uptime (its effect 0, 5 % damage from the rogue on the Outlaw bit, works when applied).

## Arms

- Bloodletting 383154 effect 1 is a flat PointsIndex1 +5 on label 6712, which only Rend 388539 carries: it raises Rend's effect 1,
  MOD_CRIT_CHANCE_FOR_CASTER_WITH_ABILITIES (308) with class mask word 0 0x200, which is target-bound by construction. The defect was
  the opposite of "every target": 308 applied to no melee ability at all. Fixed with the crit-path change above.
- Master of Warfare 1269394: Heroic Strike 1269383 effect 1 triggers one stack; 30 s, 10 stacks, SPELL_ATTR15 separate stack
  durations (each stack expires 30 s after its own Heroic Strike). Reference 20 Heroic Strikes in 236 s (one per 11.8 s) gives ~2.5
  stacks at most, always up; ours 25 Heroic Strikes / 126 Mortal Strikes in the dmgcalc log, stacks seen p5 32, p10 13, p15 16
  (1-3 stacks). The 34/85 uptime is our run's short pulls (The Hoardmonger kill is 29.7 s and starts at 0 stacks), not the aura.
- Deep Wounds 262115 (6 s, 1 s period, rolling): applications are Execute (Deep Wounds 1261060, spell_proc mask word 0 0x20000000)
  and Mortal Strike / Slam / Heroic Strike critical strikes (Mortal Wounds 1261062) - the SimulationCraft sources for a non-Colossus
  build. Reference ticks build smoothly 1,835 -> 12,445 then hold (`ref` 233 ticks, median 8,558, 1 s); ours on the boss
  2,301, 6,546, 6,546, 9,924, 4,579, 4,623, 10,217 ... Reference critical strike rates are 43-72 % (Execute 66 %, Mortal Strike 46 %,
  Heroic Strike 71 %, Slam 72 %); ours on the kill Execute 1/6, Mortal Strike 4/10, so fewer Mortal Wounds applications. The drops
  without a visible application (9,924 -> 4,579 at +6.3 s) are not explained; open.
- Fearless 1271925: Berserker Rage cooldown -50 % (class mask word 0 0x10000000, no player spell carries it) - no damage effect.

## Brewmaster

- Spinning Crane Kick pulses without a cast: Counterstrike 383800 effect 1 is SPELL_AURA_DUMMY whose trigger spell field is
  Spinning Crane Kick 101546 (a marker for the +100 %); `AuraEffect::HandleProc` treats a DUMMY like PROC_TRIGGER_SPELL and cast
  101546 at every Counterstrike proc. Telemetry: each Keg Smash 121253 hit is followed 11 ms later by four 107270 pulses (boss
  window +391/+402 ms, +3269/+2817, +10404/+9953, +16271/+15799, +24437/+23846); 20 pulses, 42,057 damage in the kill, 633 in the run.
- Fix: `spell_monk_counterstrike` prevents the cast and spends the charge only on Tiger Palm; `spell_monk_counterstrike_spinning_crane_kick`
  (322729) consumes it when the Brewmaster channel starts and `spell_monk_counterstrike_spinning_crane_kick_damage` (107270) adds
  effect 1's 100 % to that channel's pulses (SimulationCraft: persistent multiplier snapshot at the channel, expire at cast).
