# i1903r: Feral Druid talents, damage per hit and casts on The Hoardmonger (item 1903)

Base: slice/i1903l dd5200a0557. Staging: `../i1903l/den-key2.stage` (the reference party with the reference's exact gear,
`keystone 586 2`), one fresh copy per `--suffix`, copies of one build staged together. Reference: "Druid-Feral 1" of
Warcraft Logs Rq8vjW6TXLaMwYPA#1, The Hoardmonger window 271.4-507.5 s of the key (236 s, first to last event on the boss),
every target in the window (`feral_compare.py`, reading `wcl-ref events 12825 --difficulty m+ ... --type damage,cast`).

## 1. Talent audit (the bot's 82 ranks, read from `character_trait_entry` of Tuflashora and mapped through TraitNodeEntry ->
TraitDefinition -> SpellID)

Talents that change damage, combo points or energy. "native" = an aura type the core applies from the client data
(ADD_PCT_MODIFIER 108 / ADD_FLAT_MODIFIER 107 / 218 with the spell's class mask); "dummy" = SPELL_AURA_DUMMY 4 that does
nothing without a script. No Feral script fails Validate() at boot (only `spell_dru_inner_peace`, `spell_dru_eclipse_aura`,
`spell_dru_dream_of_cenarius_guardian` do, none Feral).

| talent | spell | kind | before this run | now |
|---|---|---|---|---|
| Frantic Frenzy | 1243807 -> 1244079, 1278969 | effect 0 DUMMY (5 strikes) | **no script: 0 damage, 0 combo points** (3 casts, 0 rows) | `spell_dru_frantic_frenzy`: 5 strikes 200 ms apart, each 1244079 (hit + bleed, 8 yd) + 1278969 (1 combo point) |
| Unseen Predator r1 | 1263657 | dummy (15%/combo point, 30 yd) | no script | `spell_dru_ferocious_bite_talents` on Ferocious Bite + Ravage: roll, Unseen Slash 1263890 + bleed 1271863 or Unseen Swipe 1263908 (>3 enemies), scaled by combo points/5 x extra-Energy share (SimulationCraft `unseen_attack_t`) |
| Unseen Predator r3 | 1263660 eff 3 -> Stalking Predator 1263962 | proc on Tiger's Fury | the proc never applied 1263962 (0 auras) | `spell_dru_tigers_fury_stalking_predator` applies it at full stacks; `spell_dru_stalking_predator_consume` (Shred, Rake, Swipe, Brutal Slash) spends a stack for a full Unseen Attack |
| Unseen Predator r2 | 1263658 -> 1263939 | dummy | no script | **not done**: 1263658 and 1263939 carry 0 in every effect (the value is not in the client data) |
| Unseen Predator r3 eff 0-2 | 1263660 | native 108/218 (Rip, Unseen +30%) | native | native |
| Tiger's Tenacity | 391872 -> 391873 -> 391874 | proc auras | procced on any helpful ability (Cat Form, Stampeding Roar, Tiger Dash) and its 3 charges went to any melee ability | `spell_dru_tigers_tenacity` (Tiger's Fury only), `spell_dru_tigers_tenacity_finisher` (cast finishers only) |
| Rip and Tear | 391347 -> Tear 391356 | dummy | no script, 0 Tear | `spell_dru_rip_and_tear` + `spell_dru_tear`: 20% of the new Rip's ticks (with done bonuses) over Tear's 4 ticks, a running Tear's rest carried |
| Taste for Blood | 384665 | eff 0 native (+16% bite), eff 1 dummy (+8% in Tiger's Fury) | eff 1 missing | `spell_dru_ferocious_bite_talents` |
| Blood Spattered | 1244532 | dummy (+8% per enemy with the druid's Rip, cap 6, primary target) | no script | `spell_dru_ferocious_bite_talents` |
| Sabertooth, Rampant Ferocity, Soul of the Forest (energy), Primal Fury, Killing Strikes, Claw Rampage, Ravage, Dreadful Wound, Aggravate Wounds, Twin Claw, Predator, Savage Fury, Frantic Momentum, Sudden Ambush, Apex Predator's Craving, Berserk combo points / Overflowing Power, Tiger's Fury snapshot | | scripted earlier | working (aura sources in telemetry) | unchanged |
| Lacerating Claws, Dreadful Bleeding, Grievous Wounds, Bestial Strength, Instincts of the Claw, Circle of the Wild, Strike for the Heart, Killer Instinct, Exacerbating Wounds eff 1-2, Circle of Life and Death, Soul of the Forest eff 1-2, Empowered Shapeshifting | | native | native | unchanged |

A target-less periodic effect (1244079 effect 2, 1271863 effect 1: the tooltip's copy of the bleed) is applied by the core to
the cast target (`Spell::SelectEffectTypeImplicitTargets`, EFFECT_IMPLICIT_TARGET_EXPLICIT); `spell_dru_tooltip_bleed_copy`
keeps its ticks from dealing damage.

## 2. Damage per hit (Hoardmonger window; ours = telemetry, `compare-hoardmonger-34.txt`)

Before (pulls 1-2, dd5200a) -> after (pulls 3-4, 06d7686): Shred 0.80 -> 0.80, Rake hit 0.57 -> 0.48, Rake tick 0.79 -> 0.78,
Rip tick 0.93 -> 0.91, **Ferocious Bite 0.52 -> 0.75** (Taste for Blood + Blood Spattered), Dreadful Wound 0.98 -> 0.88,
Unseen Slash 0 -> 0.92 (hit) / 0.78 (bleed), Frantic Frenzy 0 -> 0.72, Twin Claw 0.77 -> 1.04. The per-cast ratios of the
earlier `percast_compare.py` (Rip 0.15, Ferocious Bite 0.22) divide all Rip ticks by Rip casts: the reference applies most of
its Rips with Primal Wrath on pulled trash, so per hit is the measure. The common physical gap left (Shred, Rake ticks ~0.8,
the same on every spec of the party) is the shared player damage formula, out of scope here (i1903q).

## 3. Runs (telemetry run_id 1; all kills, one target, 5 players)

| pull | build | copy | kill |
|---|---|---|---|
| 1, 2 | dd5200a (before) | a, b | 48.6 s, 49.6 s |
| 3, 4 | 06d7686 (Unseen Predator, Frantic Frenzy, Tenacity, bite talents; Tear 0, bleed multiplier unapplied) | c, d | 41.9 s, 50.7 s |
| - | 065863e | j, k | not reached: the staged check was dropped by the scope change while j/k were on trash |

Copies e-i were cut by the rebuilds of the Tear and Unseen Slash bleed fixes (debug lines: Rip's aura amount is 0, the core
adds the attack power share at the tick). On j/k's trash (065863e) the debug lines show the mechanics firing: `Tiger's
Tenacity` 31, `Rip and Tear` 51 (e.g. `Rip on Thornclaw Gatherer (18355 per tick x 13 ticks): Tear 11931 per tick over 4
ticks`), `Unseen Predator` 54, `Frantic Frenzy` 6.

## 4. Offline completion (after the scope change: no further staged check in this slice)

Added after the measured pulls (build 065863e -> the branch tip), each with a clean build and a boot with no Feral
Validate()/effect-mismatch line (the boot's druid errors are the old `spell_dru_inner_peace`, `spell_dru_eclipse_aura`,
`spell_dru_dream_of_cenarius_guardian`):

| talent | script |
|---|---|
| Lycara's Teachings 378988 (crit %) + Lycara's Inspiration 1232897 (Stamina %) in Cat Form | `spell_dru_cat_form` casts 378990 (BP0 = Teachings amount, BP1 = Inspiration's value or 0) and removes it with the form; before, 378990 never appeared on the bot (only Bear Form's 378991 was scripted) |
| Apex Predator's Craving 391882 "deals the maximum damage" | `spell_dru_ferocious_bite`: the free bite takes the full extra-Energy multiplier (before: the Energy left after the free cast) |
| Exacerbating Wounds 1271839 (cat: +8% bleed damage taken while the enemy has the druid's Dreadful Wound) | `spell_dru_tigers_fury_bleed_snapshot` tick (Rip, Rake, Thrash, Dreadful Wound) |
| Double-Clawed Rake 391700 | `spell_dru_double_clawed_rake`: Rake's bleed 155722 on effect 0 (1) more enemy within 8 yd, one without it first |
| Gift of the Wild 1262034 | `spell_dru_mark_of_the_wild_gift`: Mark of the Wild's Versatility +100% on the druid itself |
| Well-Honed Instincts 377847 / 396425 | `spell_dru_well_honed_instincts`: the health-percent trigger casts Frenzied Regeneration, 120 s internal cooldown |

`talent-audit-druid-feral.txt` is `tools/talent-audit/talent-audit --stage ../i1903l/den-key2.stage --bot Feral --tc <slice tree>`
on the tip: its "dummy-unhandled" lines now include talents the scripts above handle through another spell (Tiger's Tenacity's
e0 dummy value, Frantic Frenzy's e1 visual aura, Exacerbating Wounds' e0 dummy, Apex's 391882 aura 63).

Still open (not implemented):
- Unseen Predator rank 2 1263658 -> Unseen Predator's Craving 1263939: every effect value is 0 in the client data.
- Predatory Swiftness 16974 (finishers: 20% per combo point for an instant Regrowth / Entangling Roots): the bot does not cast
  Regrowth in Cat Form; 69369's effects (aura 471 / effect 203 on target 118) do not read as the instant-cast buff.
- Heart of the Wild 1261867, Ashamane's Guidance 391548, Wildshape Mastery 441678, Fount of Strength 441675 e2 (Frenzied
  Regeneration max health), Feline Adept 300349, Mastery: Razor Claws 77493 e2 (dummy 200), Pouncing Strikes 390772
  (its stealth Rake stun and damage are in `spell_dru_rake` for any stealth already; Shred's stealth bonus is not checked).
- Spell-label modifiers the audit lists as matching no spell (labels 3345, 5809, 5977, 3245 on Lacerating Claws, Unseen
  Predator, Circle of Life and Death, Razor Claws): whether Tear, Unseen Slash's bleed and Frantic Frenzy's bleed carry those
  labels is not checked.
- Rip refresh at 7.2 s left (`103_feral.dsl`) is above the 30% pandemic window of a 19.2 s Rip (5 combo points, Circle of Life
  and Death); a lower threshold would trade Rips for bites (Rip 3.9/min ours vs 2.0 + Primal Wrath 2.3 in the reference).

## Next

- The combined five-spec staged run measures this tip; read `compare-hoardmonger-34.txt` (pulls 3-4, before the Tear and
  Unseen Slash bleed fixes) for the baseline of each ability, re-run `feral_compare.py` with the new pulls.
- Damage per hit left after this run: Shred 0.80, Rake tick 0.78, Rip tick 0.91 of the reference - the same physical gap
  as every spec (shared formula, i1903q); Ferocious Bite 0.75 (the reference's Blood Spattered counts several Rips on pulled
  trash).
- Finishers per minute: Ferocious Bite + Ravage 12.3 vs 18.0 at pulls 3-4; Frantic Frenzy (5 combo points) and Tiger's
  Tenacity (3 per Tiger's Fury: `Tiger's Tenacity: ... restores a combo point` lines) add combo points from this build on.
