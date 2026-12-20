# i1903aw: Arms Deep Wounds and Fervor of Battle, critical chance per spell, Brewmaster Tiger Palm, Feral Ferocious Bite (item 1903)

Base: slice/i1903as 80ae74fd44a (not yet on bots). Staging: `../i1903ai/den-key2.stage` (+2), through The Hoardmonger. Two
copies, one after the other: party a on build 528d9742d75 (all fixes but the Tiger Palm reorder), party b after the Brewmaster
rotation changed again (9ceef3daeda, DSL + rotation migration only, the same binary). Party b is the sequential second copy
because party a's Tiger Palm reading showed Keg Smash taking the Blackout Combo, a DSL change; its other specs pool with a.
Slice loggers `spells.{dmgcalc,warrior,monk,druid}=2`. Check: `i1903aw.check` 6/6 (`check-b.txt`). Raw windows: `RAW-WINDOWS.md`.

Readers: `census.py`, `hit_telemetry.py` (i1903as), `pooled_hits.py` (the same reading pooled over encounters, with the
encounter_spell critical share), `critroll.py` (the new `CritRoll` debug line: the chance the roll used and its outcome per
caster and spell). Reference: Rq8vjW6TXLaMwYPA fight 1, The Hoardmonger window 278.7-515.1 s; `ref-boss-arms-events.txt` is
the reference Arms player's Deep Wounds, Mortal Strike, Execute, Overpower, Slam, Heroic Strike, Cleave and Bladestorm
events on The Hoardmonger.

## Per-spec dps, The Hoardmonger (+2; reference +24)

| spec | i1903as c | d | e | f | i1903aw a | b | ref boss |
|---|---|---|---|---|---|---|---|
| kill time (s) | 26.9 | 29.3 | 31.7 | 30.4 | 30.5 | 33.0 | 236 |
| Arms | 245,889 | 202,465 | 224,742 | 215,468 | 244,520 | 240,507 | 259,096 |
| Feral | 292,545 | 266,094 | 211,958 | 241,122 | 230,246 | 202,917 | 227,323 |
| Outlaw | 212,741 | 187,877 | 196,300 | 224,525 | 184,743 | 167,328 | 210,758 |
| Brewmaster | 137,470 | 157,851 | 109,931 | 106,317 | 118,193 | 109,705 | 115,164 |
| Restoration (dps) | 14,512 | 13,447 | 24,198 | 10,367 | 17,821 | 16,037 | 24,196 |

0 deaths in both pulls. One party per copy over 30-33 s: a single ability is 3-25 hits a pull.

## 1. Arms Deep Wounds uptime

- **Hypothesis refuted (TRIGGERED_FULL_MASK on Bladestorm 50622 and the Unhinged Mortal Strike)**. The proc gate in
  `Aura::GetProcEffectMask` (SpellAuras.cpp, the `spell->IsTriggered()` test) is skipped for auras with
  SPELL_ATTR3_CAN_PROC_FROM_PROCS, and `TriggerAurasProcOnEvent` only sets SetCantProc for the procs' own casts. More to the point,
  neither 262111 (Mastery: Deep Wounds) nor 262304 (Deep Wounds) is an Arms spell in this client: Arms' mastery is
  1258398 Master of Arms (ChrSpecialization 71) and neither is in SpecializationSpells. The two Deep Wounds sources are talents:
  1261060 Deep Wounds ("Execute inflicts Deep Wounds", `spell_proc` SpellFamilyMask0 0x20000000 = Execute 260798) and
  1261062 Mortal Wounds ("Mortal Strike and Slam critical strikes inflict Deep Wounds", `spell_warr_mortal_wounds`: Mortal
  Strike, Slam and Heroic Strike 1269383 critical strikes; DB2 Attributes3 carries CAN_PROC_FROM_PROCS, so triggered Unhinged
  Mortal Strikes count).
- **Retail agrees**: in the reference fight on The Hoardmonger, every Execute (55 of 55) is followed by an apply/refresh;
  Mortal Strike 17-33 of 72 (its critical share is 0.48), Slam 10 of 13, Heroic Strike 19 of 25 (critical shares 0.79/0.77);
  Bladestorm's 82 strikes refresh nothing on their own (the 16 refreshes at a Bladestorm timestamp coincide with an Unhinged
  Mortal Strike). On trash, Bladestorm hitting 12 targets at 36.5 s applies no Deep Wounds anywhere.
- **What did differ**: Fervor of Battle 202316 (in the reference build and ours) had no script (talent-audit
  `dummy-unhandled`). The reference Arms player's Cleave is followed 0.5 s later by a Slam with no cast event on every
  multi-target Cleave (Slam damage events 258 against 33 Slam casts over the run); those Slams crit at 0.79 and refresh Deep
  Wounds. Fix: `spell_warr_fervor_of_battle` (845 Cleave: hit 3 or more targets -> triggered Slam 1464 at the primary target)
  and `spell_warr_fervor_of_battle_slam` (1464: +50 % from effect 1, through the cast's custom argument);
  `2026_12_20_10_world_warrior_fervor_of_battle.sql`. Server.log: `Fervor of Battle: Tretrarreisb Cleave hit 4 targets -> Slam
  at ...` (3 in a, 6 in b, all on trash: the +2 Hoardmonger is fought alone).
- **After**: Deep Wounds ticks on the boss per second after the first application: i1903as c-f 0.90/0.77/0.89/0.86 (pooled
  0.86), i1903aw a 26 ticks in 27.1 s (0.96); reference 233 in 236 s (0.99). Per tick after armor pooled a+b 0.56 (i1903as
  0.53): the tick size follows the rolling carry, which retail builds from an Execute or a critical Mortal Strike/Slam/Heroic
  Strike every 2-3 s at +24 with adds (Fervor Slams), and from the attack power and the target's taken modifiers.

## 2. Arms Mortal Strike critical share

New debug line `CritRoll` (Spell::PreprocessSpellLaunch, logger spells.dmgcalc) prints the chance the roll used. Mortal Strike's
chance is the warrior's melee critical strike chance with no Mortal Strike modifier, as retail (the reference's Mortal Strike
critical share 0.48 equals its Deep Wounds share 0.44 and its melee share 0.39-0.47): a 39.3 % mean over 73 rolls, 0.41
critical; b 39.4 % over 74, 0.35; on the boss b 43.3 %, 0.45 (n 11). The i1903as 0.09-0.30 per round (pooled 10 of 42) was
the roll on a small sample. Overpower 51 %, Execute 53-54 % (Critical Thinking), Slam/Heroic Strike 48-53 % carry their talent
bonuses. The remaining gap is the base: our Arms rolls 39-43 % where the reference lands 0.44-0.48 on spells without a bonus;
the stage's critical strike rating (1038) and the reference player's stats are the next read (no client-data modifier is
missing: talent-audit lists none on Mortal Strike's crit). Pooled a+b Mortal Strike per hit after armor 0.67, critical 0.36.

## 3. Brewmaster Tiger Palm

The reference casts 46 of its 47 Tiger Palms on a Blackout Combo (each straight after a Blackout Kick), 91 % with the
Counterstrike charge. Ours (i1903as f) cast the filler Tiger Palm at 65 Energy whenever Counterstrike was up, and the combo
Tiger Palm stood below Keg Smash in the priority, so Keg Smash spent the combo (Blackout Combo empowers the next Tiger Palm or
Keg Smash). Party a (filler at 90 Energy only, combo row unchanged): on the boss 3 of 8 Tiger Palms with Blackout Combo,
median 0.46 of the reference. Fix (DSL, `268_brewmaster.dsl` section 7): the Tiger Palm that spends Blackout Combo goes before
Keg Smash at 25 Energy; the filler Tiger Palm only at 90 Energy. Party b: on the boss 7 of 9 Tiger Palms with Blackout Combo
(4 with Counterstrike), 16.4/min against Blackout Kick 12.7, per hit after armor 0.77 (i1903as pooled 0.78 with 0.26 critical,
party a 0.46). The other two are Energy-cap Tiger Palms: the +2 Brewmaster sits at 80-100 Energy all pull (rotation
`power_before`). The Counterstrike share is the fight's (dodges and parries of one boss), not the rotation's.
Critical: `CritRoll` Tiger Palm 37.7 % over 68 rolls (0.46 critical) in a, 35.6 % over 57 (0.39) in b; the reference 0.40.
The i1903as 0.25 was the roll on 34 hits.

## 4. Feral Ferocious Bite

- **Energy**: the finisher row bit at 5 combo points with any Energy; i1903as bites (rotation `power_before`, all targets)
  include 18-30 Energy casts, a 0-20 % extra-Energy multiplier; the reference bites at a median of 106 Energy (classResources at
  the cast). Fix (DSL, `103_feral.dsl` step 13): Ferocious Bite at 50 Energy or more (25 cost + 25 extra); the builders need 4
  combo points or fewer, so at 5 the druid pools. Apex Predator's Craving bites stay free (step 10). Party a bites: 112, 120,
  114, 104, 75, 82, 96, 91, 50, 50 and one free bite at 20.
- **Incarnation**: `spell_dru_ferocious_bite` and `spell_dru_ferocious_bite_talents` read Incarnation 102543 effect 1 (a trigger
  spell effect, never an aura effect), so the extra Energy was never scaled. The tooltip is `${$s2*(1+$102543s3/100)}`:
  effect 2 (-25 % Energy cost) - both scripts now read EFFECT_2.
- **After**: casts per minute on the boss a 9.8, b 10.9 (i1903as 5.7-10.2; reference 10.7). Per hit after armor pooled a+b
  0.83 (critical 0.18 on 11 hits; `CritRoll` chance 37-40 %), i1903as pooled 0.84. Ravage 2.0-3.6/min (n 1-2 a pull) against
  7.4.

## 5. Restoration Chain Heal

Not addressed (the +2 Hoardmonger deals no party-wide damage).
