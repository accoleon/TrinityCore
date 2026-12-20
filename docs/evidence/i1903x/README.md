# i1903x: Outlaw Rogue talents, offline (item 1903)

Base: `slice/i1903t` rebased on bots 5c73111ea44. Scope: the review fixes on i1903t and every remaining talent and
passive of the reference Outlaw build (`../i1903l/den-key2.stage`, Saedragliax), checked by a clean build and a boot
with no rogue Validate()/effect-mismatch error (`boot.check`). No staged run: one combined five-spec run measures it.

## Review fixes

- Disorienting Strikes: the free Unseen Blade strikes are held on the Unseen Blade talent aura 441146
  (`spell_rog_unseen_blade`, an AuraScript member); the static map and its mutex are gone. The client data has no
  Disorienting Strikes buff aura to stack.
- Migration `2026_12_19_09_world_rogue_trickster_scripts.sql` renamed to `2026_12_19_10_...` (newer than the landed
  Starvation Effigy file); `wow-sql-migration check` verdict ok.

## Boot errors (rogue scripts)

Before (the rebased i1903t tree):

```
51690  spell_rog_killing_spree      EFFECT_1 SPELL_EFFECT_3 / Target 16 (OnEffectHitTarget, OnObjectAreaTargetSelect)
185314 spell_rog_deepening_shadows  EFFECT_0 SPELL_AURA_4 (DoCheckEffectProc, OnEffectProc)
193315 spell_rog_sinister_strike    EFFECT_2 SPELL_EFFECT_3 (OnEffectHitTarget)
193358 spell_rog_grand_melee        EFFECT_0 SPELL_AURA_4 (OnEffectProc)
385627 spell_rog_kingsbane          EFFECT_4 SPELL_AURA_42 (DoCheckEffectProc)
```

After: none (`boot.check` row 3: 0 lines matching `spell_rog_.*(did not match dbc|did not pass Validate)`).

## Talents (reference build) after this slice

| talent | state |
|---|---|
| Killing Spree 51690 | rewritten for the 12.x finisher: aura lasts 500 ms per combo point (SpellDuration 1319 DurationPerResource; core `CalcSpellDuration` now honours it when the base duration is 0), a 57841 strike at a random enemy within 10 yd on application and every 500 ms tick (combo points + 1 strikes), 1235074 combo point per tick, EFFECT_3 % per combo point above 5/6/7 (Deeper/Devious Stratagem); Flawless Form stack; Disorienting Strikes free strikes; Cut to the Chase. The reference logs Killing Spree damage under 51690, the slice logs 57841 |
| Devious Distractions 441263 | Killing Spree strikes apply Fazed |
| Blade Rush 271877 | charge 271878 when out of melee, 271881 strike (primary target EFFECT_1 = 230 %, others +271877 EFFECT_0 % with Blade Flurry, square-root reduction beyond EFFECT_2 targets), 271896 energy |
| Blade Flurry 13877 | the cast strikes with 331850 (up to 5 enemies, 8 with Dancing Steel); cleave copies take Grand Melee's EFFECT_1 % more |
| Deft Maneuvers 381878 | 426586 grants EFFECT_1 combo points per enemy struck by 331850; energy cost + EFFECT_2 per target up to EFFECT_3. Rotation: Blade Flurry is cast on cooldown below max-1 combo points when the talent is known |
| Grand Melee 193358 | the dead Slice and Dice script and its binding removed; EFFECT_0/2/3 are core modifiers, EFFECT_1 read by Blade Flurry |
| Improved Adrenaline Rush 395422 | Adrenaline Rush fills the combo points |
| Supercharger 470347 / Forced Induction 470668 | Adrenaline Rush supercharges EFFECT_0 combo points (AuraScript member on the talent aura); Dispatch, Between the Eyes, Coup de Grace and Killing Spree consume one for EFFECT_1 (+1 Forced Induction) extra combo points of damage and Cut to the Chase |
| Preparation 1277933 | resets Adrenaline Rush, Between the Eyes, Blade Flurry, Blade Rush, Killing Spree |
| Thistle Tea 469779 | the core triggers 381623 below 30 energy; the triggered drink now needs and spends a Thistle Tea charge (it was free and unlimited) |
| Danger Sense 1267220 | EFFECT_1 % of hits are reduced by EFFECT_2 % (absorb script) |
| Nimble Flurry 441367, Hoodwink 1276626, Surprising Strikes 441273, Dragon-Bone Dice 1259481 | generic: their label modifiers target Flawless Form 441326 (label 3303), Fazed 441224 (label 3301) and the Roll the Bones sets (label 5707), which the rogue casts |
| Deeper/Devious Stratagem, Alacrity, Combat Stamina, Deadly Precision, Quick Draw, Fan the Hammer | core modifiers / existing Pistol Shot script; remaining dummy effects carry no behaviour |

Also removed: Deepening Shadows 185314 (data is now a haste-scaled Shadow Dance duration), Kingsbane 385627 (EFFECT_4 is
no longer a proc trigger), the Sinister Strike T5 set-bonus script (EFFECT_2 gone) - each only produced a boot error.

## Still open

- Cloud Cover 441429: Adrenaline Rush's smoke cloud 441587 (area trigger 32665) and Smokescreen 441640 (attacks apply
  Fazed, reference uptime 34 %) are not created.
- Smoke 441247 / Fazed EFFECT_5: aura 645 is NYI in the core (5 % less damage taken from Fazed targets).
- Adrenaline Rush EFFECT_6 periodic dummy: no tooltip behaviour identified.
- So Tricky 441403 (Tricks of the Trade duration): utility, not done.
- Killing Spree damage identity: the reference logs it under 51690; the combined run compares 57841 against it.
- Blade Rush's damage lands with the charge, not on arrival.

## Next

The combined five-spec staged run through the first boss: read `Killing Spree 51690:`, `Deft Maneuvers 381878:`,
`Supercharger 470347:` debug lines (`Logger.spells.rogue=2`), Blade Flurry casts per minute (reference 4.37/min whole
run), Killing Spree and Blade Rush damage share (reference 8.8 % / 8.6 % of the top five), Escalating Blade and Flawless
Form uptime.
