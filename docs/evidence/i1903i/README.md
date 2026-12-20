# i1903i: reference roster rotations against the +24 Den of Nalorakk run (item 1903)

Reference: run 26582959, Warcraft Logs Rq8vjW6TXLaMwYPA#1 (+24). Per-boss windows of that fight built with wcl-ref's own
`build` (`refwindow.py`): `3207-...-the-hoardmonger-...json` (236 s), `3208-...-sentinel-of-winter-...json` (221 s),
`3209-...-nalorakk-...json` (221 s, copied from slice/i1903g).

## Offline comparison (before)

`cpm_compare.py` pools our pulls per boss and prints casts per minute per ability against the reference player of the
same spec: `before-cpm.txt` / `before-cpm.json` (i1903d pulls 1-6 on +2: The Hoardmonger, Sentinel of Winter, Nalorakk;
i1903g pulls 1-3 Nalorakk Mythic). Ranked gaps, by expected kill-time effect:

1. **Rogue-Outlaw, Restless Blades 79096 did nothing.** `spell_rog_restless_blades` failed `Validate()` at every boot
   (`Spell 79096 did not pass Validate() function of script spell_rog_restless_blades`): its list held
   SPELL_ROGUE_BETWEEN_THE_EYES 199804, which is not in the client data. Between the Eyes ran at its bare 37 s cooldown
   (0.10-0.22 of the reference's 11-14 per minute), Adrenaline Rush, Killing Spree, Blade Rush, Blade Flurry and Roll the
   Bones the same. Fixed in C++ (`spell_rogue.cpp`, current ids only).
2. **Monk-Brewmaster, Sal'salabim's Strength 383697 unimplemented** (a dummy aura, no script): Breath of Fire was capped
   by its 15 s cooldown at 4.1-4.4 per minute vs 10-11.7. Implemented in `spell_monk_keg_smash` (AfterCast resets
   115181), as SimulationCraft's `keg_smash_t::execute` does. Tiger Palm 0.15-0.26 of the reference: the Blackout Combo
   Tiger Palm waited for 65 Energy; DSL now also spends it at 25 Energy while Keg Smash is not ready.
3. **Warrior-Arms Mortal Strike 0.25-0.52**: mostly measurement. The reference counts Unhinged 386628's Mortal Strikes
   (Bladestorm) as casts; ours records them as hits only (i1903e encounter 11: 14 casts, 23 hits). Unhinged works
   (`Unhinged: ... Bladestorm strike -> Mortal Strike` 33 lines this run). Not changed.
4. **Druid-Feral** Ferocious Bite/Ravage 0.4-0.6 on The Hoardmonger and Sentinel of Winter, Shred 0.9-1.4: the reference
   gets about 1.3 generators per finisher, ours about 2. Cause not found (combo point generation: Primal Fury,
   Twin Claw 1271635, Frantic Frenzy); not changed.
5. **Shaman-Restoration** Chain Heal 0.04-0.11, Lava Burst/Riptide high: healing demand at +24 vs Mythic, not a rotation
   defect by itself.

Unimplemented Outlaw talents found on the way (dummy auras, no script): Ace Up Your Sleeve 381828 (Between the Eyes resets
itself, 3% per combo point), Gravedigger 1265863 (Dispatch hides bullets; 6 make the next Between the Eyes free and reset
it).

## Staged check (after)

`den-nalorakk-mythic-x3-round2.stage` (the i1903e round 3 roster, copies g, h, i; Nalorakk Mythic, The Hoardmonger and
Sentinel of Winter cleared). Round 1 (`den-nalorakk-mythic-x3.stage`, copies d, e, f) was interrupted by the rebuild that
fixed Restless Blades (encounters 1-3, `interrupted`), not counted.

| copy | encounter | result | time |
|---|---|---|---|
| g | 4 | wipe (5 Spectral Slash deaths) | 134.6 s |
| h | 5 | wipe | 198.7 s |
| i | 6 | kill (Outlaw died) | 180.1 s |
| h | 8 | kill (re-pull) | 131.7 s |

Before (i1903e round 3, same stage, same base build): 3/3 kills 142.0, 130.0, 132.0 s. Kills after: 180.1, 131.7 s.
Nalorakk's kill time is set by Spectral Slash deaths and the cover movement (active 25-63%), not by the rotations;
slice/i1903g holds the Spectral Slash fix, which this base does not carry.

`nalorakk-before-after-kills.txt` (kills only) and `-allpulls.txt`: Brewmaster Tiger Palm 1.77 -> 6.74 per minute
(0.15 -> 0.56), Breath of Fire 4.14 -> 8.47 (0.35 -> 0.72); Outlaw Between the Eyes 1.48 -> 2.12 (0.10 -> 0.15), Blade
Flurry 0.35 -> 0.48. In-game reads: `Restless Blades 79096` 63 lines (e.g. `Saedragliaxi spent 6 combo points on 315341,
cooldowns -8399 ms`), `Sal'salabim's Strength 383697` 113 lines.

Pass (each spec's top-5 within 0.75-1.33): **fail** - 1/5 for Restoration, 0/5 for the others on Nalorakk.

## Next

- Measure rotations on The Hoardmonger or Sentinel of Winter (simple fights, active time near 100%), not Nalorakk: the
  before side is i1903d pulls 1-4 (+2) in `before-cpm.txt`; a +2 keystone stage at that boss is needed.
- Outlaw: implement Ace Up Your Sleeve 381828 and Gravedigger 1265863 on Between the Eyes 315341 / Dispatch 2098
  (SimulationCraft `between_the_eyes_t::execute`); then re-measure Between the Eyes.
- Telemetry: count triggered casts (Unhinged's Mortal Strike) the way Warcraft Logs does, or compare Arms by hits.
- Feral: compare combo point gains per minute by source with the reference (`wcl-ref resources`/events).
- The other Validate() failures of roster classes at boot: `spell_warr_sweeping_strikes` (18765, 35429),
  `spell_warr_improved_whirlwind_cleave`, `spell_dru_eclipse_aura`, `spell_gen_trigger_exclude_caster_aura_spell` on Tiger
  Palm 100780 / Blackout Kick 205523: each needs a look whether a current spell id lost its script.
