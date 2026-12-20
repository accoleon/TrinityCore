# i1903ad: Outlaw Blade Flurry, Main Gauche and Killing Spree off-hand, offline (item 1903)

Base: slice/i1903ab 5df5319baac (not yet on bots). Scope: the Outlaw gaps of i1903ab against the reference rogue (Tomelvis,
Warcraft Logs Rq8vjW6TXLaMwYPA#1, The Hoardmonger window 278677-515079 ms, 236.4 s). No staged fight: the inputs are the
archived dmgcalc lines of i1903ab party e (`$RUNTIME_ROOT/evidence/i1903ab/i1903ab-dmgcalc-ef.log.zst`) and the reference
damage events (`$RUNTIME_ROOT/evidence/i1903q/i1903q-ref-hoard.json.zst`); scripts here read `dmg.log` / `ref-hoard.json`
from the working directory. Output: `offline-math.txt`. Boot: `boot.check` / `boot-check.txt` 7/7 PASS.

## What the reference shows

Blade Flurry 22482 (`ref-bf-ratio.py`, `ref-bf-sources.py`):

- Every copy of one proc carries the same amount, never crits (hitType 1 on all 2108), lands ~30 ms after its source and is
  armor-mitigated on its own target (amount/unmitigated 0.735).
- Copy (before armor) / source hit (before armor, critical strike included): 0.360 with neither Flawless Form nor Adrenaline
  Rush (34 procs), 0.477 with Flawless Form (179), 0.522 with Flawless Form and Adrenaline Rush (330). 0.360 = 28 % (13877
  EFFECT_1) x 1.286, the reference's Versatility (27.7 % on its casts); Flawless Form x1.25-1.33 = Nimble Flurry 441367
  (+25 to Flawless Form's EFFECT_2, label 2941). SimulationCraft `trigger_blade_flurry`: residual action on `result_total`
  (before armor) x the buff value, then the copy's own player multipliers - the same result.
- Sources: ~40 % of every Outlaw ability hit and of melee swings (the share of time Blade Flurry is up with two or more
  enemies); 0-3 % of Instant Poison 315585, Venomfang 1306635/1306639, Rune of Unleashed Fire 1286970, Perfected Guillotine
  1306624, Void Eruption, Blade Rush 271881, Blade Flurry's own strikes 331850/429951. The abilities that copy all carry
  SpellFamilyFlags[1] 0x400000 (the Outlaw bit, also on Grand Melee's EFFECT_0 mask); poisons carry it too but are DispelType poison.
- Ours (i1903ab): copy = 28 % of the dealt hit (after armor and absorbs), no Versatility, no label modifiers (22482 ignores
  caster modifiers: dmgcalc `pctDone 1.0000 spellmodMul 1.0000 mods[]`), and any damaging hit procs it (Venomfang, the rune,
  Perfected Guillotine, Blade Rush, 331850 and Touch of the Grave are in our source list).

Main Gauche 86392 (reference hits followed by Main Gauche on the same target within 60 ms):
melee swings 11 % of all swings (main hand only, ~22 % of main-hand swings), Sinister Strike 27 %, Killing Spree 57841 19 %,
Unseen Blade 19 %, Blade Rush 23 %, Dispatch 19 %, Sinister Strike extra 197834 21 %, Coup de Grace 20 %; Pistol Shot 0/78,
Killing Spree off-hand 57842 0/64, Between the Eyes 1/48, Scoundrel Strike 0/52, poisons ~1 %. SimulationCraft
`procs_main_gauche`: main-hand melee, Ambush, Dispatch, Blade Rush, Killing Spree main hand, Sinister Strike (+extra),
Unseen Blade, Coup de Grace. Ours: every melee swing (both hands) and every melee/ranged ability (ProcTypeMask 340), so
Pistol Shot, Venomfang, Perfected Guillotine, the rune and 331850 proc it.

Killing Spree: the reference strikes 57841 and 57842 in pairs (57842 ~170 ms after 57841, each at its own target, 64 each,
61.5k/61.3k median); ours only 57841. SimulationCraft `killing_spree_t::tick`: one main-hand and one off-hand strike per
tick, each target the primary with chance (1 + 1/enemies)/3, else a random enemy; Fazed and Main Gauche from the main hand only.

## Changes (`src/server/scripts/Spells/spell_rogue.cpp`)

- `spell_rog_blade_flurry` (13877): CheckProc accepts only melee swings and rogue spells with SpellFamilyFlags[1] 0x400000 that
  are not poisons, 22482, 331850, 429951 or Blade Rush 271881. The copy = EFFECT_1 % x the hit before the primary's armor
  (dealt + absorb + resist + block, scaled by `CalcArmorReducedDamage`'s ratio) x Grand Melee EFFECT_1 x (1 + Versatility) x
  every SPELL_AURA_ADD_PCT_MODIFIER_BY_SPELL_LABEL on label 2941 (Flawless Form EFFECT_2 with Nimble Flurry = 25, not stacked:
  its EffectAttributes 64 suppresses stacking; Adrenaline Rush EFFECT_4). Debug line `Blade Flurry 13877:` (spells.rogue).
- `spell_rog_mastery_main_gauche` (76806): CheckProc accepts main-hand melee swings and Sinister Strike 193315/197834, Ambush
  8676, Dispatch 2098, Coup de Grace 462140/462239/462240, Unseen Blade 441144, Blade Rush 271881, Killing Spree 57841.
- `spell_rog_killing_spree_aura::Strike`: a main-hand 57841 and an off-hand 57842 strike per tick, each picking the rogue's
  victim with chance (1 + 1/enemies)/3 (always when it is the only enemy), else a random enemy in 10 yd; Fazed on the
  main-hand target only. `2026_12_19_13_world_rogue_trickster_scripts.sql` (unlanded, edited in place) binds 57842 to
  `spell_rog_killing_spree_strike` (the combo point damage multiplier).

## Offline math (party e, i1903ab dmgcalc; reference median before armor)

| ability | ref | before | after (predicted) | note |
|---|---|---|---|---|
| Blade Flurry copy, ratio to its source (before armor), no Flawless Form | 0.360 | 0.29-0.30 (non-crit mode) | 0.33 (x1.125 Versatility) | the rest is the shared Versatility gap (27.7 % vs 11.2-13.7 %) |
| Blade Flurry copy ratio, Flawless Form | 0.477 | 0.29-0.30 | 0.41 (x1.25 Nimble Flurry) | ditto |
| Blade Flurry copy median (all) | 15,373 | 6,198 | 6,972 / 8,715 with Flawless Form | our sources are mostly melee swings and Main Gauche (7,649 of 8,391 kept copies follow a Main Gauche line); 65 copies of Venomfang/rune/Guillotine/Blade Rush/331850 dropped |
| Main Gauche procs (party e) | 159 in 236 s | 719 | <= 575 minus the off-hand swings' share | Pistol Shot 35, Venomfang 57, Perfected Guillotine 11, rune 9, Touch of the Grave 9, 331850 9, Blade Rush ok; off-hand swings are not in the dmgcalc lines (white swings), estimated half of the 457 swing procs |
| Killing Spree 57842 | 64 hits, 4.9 % | 0 | one per tick, same size as 57841 | doubles Killing Spree damage per cast |

Versatility factored out: the reference casts at 27.7 %, ours 11.2-13.7 % (i1903ab README); every "after" ratio above is
within that factor (1.12-1.15) of the reference.

## Still open

- Uniform per hit 0.52-0.74 on every Outlaw ability (Sinister Strike, Pistol Shot, Dispatch, Between the Eyes, Main Gauche,
  Killing Spree): after the Versatility factor the gap is ~0.6-0.8. Not explained here. Sinister Strike: ours AP x 1.223 x
  pctDone 1.22-1.30 x spellmod 1.94-2.48 (Outlaw 137036 +51 %, Adrenaline Rush +20 %, Between the Eyes +14 %, Triple Threat
  +20 %); the reference needs a non-Versatility multiplier of ~2.8 against our 2.48 maximum. Perfected Guillotine 1306624 (no
  Outlaw modifier) is 0.74 too, so the Outlaw aura alone does not explain it; candidates are the reference build's tuning
  (no hotfix rows in our hotfixes DB for 13877/22482/193315/185763) or a shared player multiplier the reference has. A
  SimulationCraft spell-data dump (not in `cache/i1903q-simc`) would settle the coefficients.
- Our trash armor: our non-crit copy ratio to the source's before-armor hit is 0.29-0.30 = 28 % with no armor reduction
  and ~5 % taken modifiers - proposed: the dealt hits on those (mostly trash) targets were not armor-reduced; unverified (read the
  targets' armor and `CalcArmorReducedDamage` on one Thornclaw Gatherer). The reference copies are 0.735 after armor.
- Main Gauche proc chance: the reference fits ~20-25 % per eligible hit; the client data is 30 %. Left at 30 %.
- Casts per minute (Pistol Shot 12.1 vs 19.8, Sinister Strike 12.1 vs 17.0, Between the Eyes 8.1 vs 12.2): not worked here.
  Reference buffs on its hits: Opportunity 49 %, Adrenaline Rush 49 %, Loaded Dice 43 %, Slice and Dice 100 %.
- Cloud Cover / Smokescreen (Fazed uptime 34 %), Smoke 441247 (aura 645 not implemented), So Tricky: as in i1903x.
- Not measured in a fight: the `Blade Flurry 13877:` debug line, Flawless Form EFFECT_2 = 25 under Nimble Flurry (aura 219 by
  label 3303) and the 57842 strikes are for the next combined staged run.
