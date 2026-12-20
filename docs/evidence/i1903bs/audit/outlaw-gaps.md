# +24 Den of Nalorakk: Outlaw rogue against the reference, ranked fix list (item 1903)

Read-only audit. Reference: Warcraft Logs `Rq8vjW6TXLaMwYPA#1`, the Outlaw player (actor 5), stage
`docs/reference/wcl/12825-dungeon-mythic-plus-den-of-nalorakk.stage` (bot Saedragliax; our parties are staged from the
same file). Ours: `$RUNTIME_ROOT/evidence/i1903bm/bots-events-final.sqlite.zst` runs 3-4 (builds `6a3af9e8b5c6+`,
`0d42278f5161+`; `spell_rogue.cpp` is unchanged between those builds and the `bots` tip). Code lines are the `bots`
branch at `2a75699e3f2`. SimulationCraft: `$RUNTIME_ROOT/cache/i1903q-simc/sc_rogue.cpp`.

## 1. Blade Flurry 22482 copies hit every enemy around: 22482 is a 25-target chain spell (defect, cause found)

**Mechanic.** Blade Flurry 13877: an Outlaw ability or a melee swing that damages one target also strikes up to
EFFECT_2 (4) + Dancing Steel 272026 EFFECT_2 (3) = 7 other enemies for 28% (SimulationCraft `blade_flurry_attack_t`:
`aoe = 4 + 3`, `secondary_targets_only`, radius 5).

**Cause.** `HandleOutlawProc` (`src/server/scripts/Spells/spell_rogue.cpp:330-388`) picks the targets correctly (melee
range, primary removed, `RandomResize` to 7) and casts 22482 once per picked target (`:387`). But DB2 SpellEffect 12763
of 22482 is `Effect=2 ImplicitTarget1=6 (TARGET_UNIT_TARGET_ENEMY) EffectChainTargets=25 EffectChainAmplitude=1.0`, so
`Spell::SelectImplicitChainTargets` (`src/server/game/Spells/Spell.cpp:1847-1880`) chains every one of the 7 casts to up
to 24 more enemies at full damage, the primary included. One source hit = 7 casts x every enemy nearby.

**Evidence (raw, run 3, guid 161 Saedragliaxl, t 1797785429177):** a melee swing of 19,552 on `...00A6` is followed by
8 runs of 22482 at 11,084 each; each run is all 14 enemies of the pack (the primary `A6` included), each run starts with
a different non-primary enemy (D8, DF, E0, D6, E6, E1, A9, then 98) followed by the rest in grid order - the explicit
target of one cast, then its chain. Same pattern after each Killing Spree strike at t 1797785428620 (57841 30,653 on A9
-> ~85 copies of 17,378 in 10 ms). Copies also proc Instant Poison 315585 (which SimulationCraft allows:
`blade_flurry_attack_t::procs_poison() = true`), so Instant Poison's count is inflated with it.

**Fix (C++, `spell_rogue.cpp` + one `spell_script_names` row).** A `SpellScript` on 22482 that empties the chain list:
`OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(..., EFFECT_0, TARGET_UNIT_TARGET_ENEMY)` with
`targets.clear()` (the chain list passed to `CallScriptObjectAreaTargetSelectHandlers` at `Spell.cpp:1867` excludes
the explicit target, so the cast keeps exactly its one target). This also covers the older-id path `HandleProc`
(`:311-321`). Not `SPELLVALUE_MAX_TARGETS`: the chain selection does not read `MaxAffectedTargets`.

**Check.** Slice with 10+ enemies stacked, `spells.rogue` at debug: per `Blade Flurry 13877: ... -> X to N targets`
line, exactly N 22482 damage rows (N <= 7), never on the source hit's target; 22482 hits per second at 11+ targets near
the reference's ~41 (all its Outlaw-ability and swing sources x 7).

**Expected after the fix.** Our Blade Flurry is honest and low: in the 7+-target seconds it falls from 2.84M/s to
roughly 1/14 of that (~0.2M/s) against the reference's 724k/s; the true gap is the source damage rate (items 2-6) and the
pack size (summary: 2.0 vs 9.4 distinct targets per active second). Read "Outlaw without Blade Flurry" (0.53) until a
re-run.

## 2. Between the Eyes damage bonus: 2 s instead of 2 s + 2 s per combo point, and no overlapping instances (defect)

**Mechanic.** 315341 EFFECT_1/EFFECT_2: `ADD_PCT_MODIFIER` +4% (Fast Action 1259480 +1 and Expert Duelist 1259498 +2 on
PointsIndex1/2 -> 7%) on SpellFamilyFlags[1] 0x400000 (every Outlaw ability: Sinister Strike, Pistol Shot, Dispatch,
Between the Eyes, Killing Spree, Blade Rush ...). "Multiple instances of this bonus can overlap"; duration 4 s at 1
point .. 16 s at 7 points: SpellDuration 910 = `Duration 2000, MaxDuration 16000, DurationPerResource 2000`.
SpellAuraOptions CumulativeAura 20.

**Reference.** Buff 315341: 15.4 applications per minute, 90.2% uptime (whole run); 10.5 Between the Eyes casts per
minute at ~7 combo points -> ~2.5-2.8 instances at a time, ~+18-20% on Outlaw abilities.

**Ours.** The core never reads `SpellDurationEntry::DurationPerResource` (only loaded:
`src/server/game/DataStores/DB2Structure.h:4202`; `Spell.cpp:3350-3390` sets aura duration from `CalcDuration`), so the
buff lasts 2 s; uptime in our boss encounters (`encounter_aura`, runs 3-4) 26 of 66 s. A recast by the same caster adds a
stack and refreshes all stacks (TrinityCore stacking), not independent instances.

**Per hit.** The common factor: Sinister Strike 0.63, Dispatch 0.66, Between the Eyes 0.63, Pistol Shot 0.74, Main
Gauche 0.76 of the reference per hit, while melee swings (not in the mask) are 1.15 and Unseen Blade 0.95. Dispatch/
Sinister Strike per-hit ratio is 4.58 (reference) vs 4.80 (ours) and Between the Eyes/Sinister Strike 5.98 vs 5.98: the
finishers themselves scale right (combo points, Crescendo of Violence, Deep Cuts, 2-piece), the loss is a modifier
common to all Outlaw abilities - this buff, then crit (item 6).

**Fix.** (a) Core, `Spell.cpp` aura duration: when `DurationEntry->DurationPerResource` is set and the spell spent combo
points (`GetPowerTypeCostAmount(POWER_COMBO_POINTS)`), duration = `Duration + DurationPerResource * spent`, capped at
`MaxDuration`, before `ModSpellDuration`. Before landing, list every spell with `DurationPerResource != 0` (Slice and Dice,
Kidney Shot, Rip, Rupture ...) and check the scripts that already set a combo-point duration (`TriggerCutToTheChase`,
Feral) so none is applied twice. A narrower alternative is a `spell_rog_finisher_combo_point_damage` hook setting the
caster's 315341 aura duration (`:1629-1770`). (b) Overlap: an `AuraScript` on 315341 holding one expiry per instance
(the Gravedigger 1265861 double stack adds two with the same expiry), stack amount = live instances, removing a stack as
each expires; the aura's own duration = the latest expiry.

**Check.** dmgcalc on Sinister Strike/Dispatch with 1-3 Between the Eyes casts 6 s apart: the modifier is 7% x live
instances; 315341 uptime over a +24 run >= 85%; per-hit ratio of Sinister Strike/Dispatch/Between the Eyes rises to
~0.75-0.8.

## 3. Blade Rush held during Adrenaline Rush (rotation)

**Reference.** Blade Rush 271877 4.7 per minute in route pulls 1-10, every 7-12 s (cast times 30.3, 37.7, 45.1, 52.8,
64.5, 79.5, 89.0, 101.2, 111.3, 127.1 s), including inside Adrenaline Rush (Adrenaline Rush at 32.9 and 47.2 s).
SimulationCraft's list casts it on energy (`energy.base_time_to_max>4`).

**Ours.** `contrib/bots/rotations/native/260_outlaw.dsl:42` `... and not has_aura(13750) -> cast 271877` - never
inside Adrenaline Rush (42% of the reference's run). Restless Blades works: our shortest Blade Rush intervals are 11-15 s
with 5-7 finishers between (rotation `cast_verified` pairs, runs 3-4: min 11.0 s, median 28.5 s with 8 finishers
between) - so the cooldown is ready and the gate holds it.

**Fix (DSL).** Drop `not has_aura(13750)` (or gate on energy: not near the energy cap); recompile with
`compile_dsl.py --migration`.

**Check.** Blade Rush cpm >= 4 in +24 route pulls 1-10; median interval between casts ~ the cooldown left after Restless
Blades (~12 s).

Note: hits per cast 2.1 vs 11.1 (7+-target seconds: 6.0 vs 12.1) is pack size and spread (the party summary), not the
spell: damage per hit 78k vs 89k, and 271881's area is around the target (`spell_rog_blade_rush_damage`, radius 8).

## 4. Blade Flurry's initial strike is 331850; with Deft Maneuvers retail uses 429951 (wrong id)

**Reference.** 13877 casts 7.9/min, each with 426586 (Deft Maneuvers combo points); 429951 3.57 hits per cast,
63.2k per hit, 57% crit, 59k/cs. SimulationCraft `sc_rogue.cpp:10663`: `deft_maneuvers ? find_spell(429951) :
find_spell(331850)`. DB2: 429951 carries label 3052 (Deadly Precision 381542 EFFECT_1: crit chance) besides 2941;
331850 does not.

**Ours.** `spell_rog_blade_flurry_cast` (`spell_rogue.cpp:2453-2470`, cast at `:2464`) always casts 331850: 1.79 hits
per cast at 41.3k. The 426586 cast is our script's energize inside `spell_rog_blade_flurry_strike` (`:2473-2515`).

**Fix (C++ + SQL).** Cast 429951 when the caster has Deft Maneuvers 381878; bind `spell_rog_blade_flurry_strike` to
429951 as well (it already counts targets and grants combo points); 22482's `CheckProc` already ignores 429951 (`:289`).

**Check.** With Deft Maneuvers the damage rows are 429951, combo points per target struck, crit rate (dmgcalc) up by
Deadly Precision's EFFECT_1; hits per cast is pack size (3.6 reference).

## 5. Killing Spree 42k vs 81k per hit: a residual ~0.8 beyond the common factor (to measure)

**Reference.** 57841 83.4k (50% crit), 57842 78.1k (38%), 8 + 8 hits per cast, 1.6 casts per minute. Ours 41.8k/41.7k,
8.2 + 8.2 per cast, 1.4/min. Killing Spree / Sinister Strike per hit: 3.15 reference, 2.52 ours (AP coefficients 2.25 vs
1.223 -> 1.84): ours lacks ~20% on Killing Spree alone.

**Candidates.** (a) The supercharged multiplier: SimulationCraft `killing_spree_tick_t::combo_point_da_multiplier`
`1 + 15% x (trigger_cp - max_cp)` with `trigger_cp` including Supercharger 470347 (m2 2) + Forced Induction 470668 (+1);
ours `spell_rog_killing_spree::HandleAfterHit` (`:2325-2360`) uses the threshold 5 (+1 Deeper, +1 Devious) and
`ConsumeSupercharge` - right in form; confirm the bonus is non-zero at cast (Supercharger stacks are granted by Adrenaline
Rush 2 s earlier in the reference: Adrenaline Rush 32.9 -> Killing Spree 33.3, 47.2 -> 47.5, 80.6 -> 81.5).
(b) Menacing Rush 1256630 (+20% via Adrenaline Rush EFFECT_3/EFFECT_4) on 57841/57842: the reference casts Killing
Spree inside Adrenaline Rush every time; ours casts it at the combo-point gate (`260_outlaw.dsl:48`) whenever ready.

**Fix.** Measure first: slice with `Logger.spells.dmgcalc=2` and `spells.rogue` debug - the `Killing Spree 51690: ...
damage x` line and the per-strike modifiers. Rotation: hold Killing Spree for Adrenaline Rush when Adrenaline Rush is
within a few seconds (SimulationCraft order).

**Check.** Killing Spree / Sinister Strike per-hit ratio ~3.1.

## 6. Crit and Roll the Bones results (to measure; our telemetry has no spell crit flag)

**Reference.** Crit on abilities 53-60% (Pistol Shot 86%); melee 54% (ours 49%). Roll the Bones results over 34 rolls:
One of a Kind 1, Double Trouble 11, Triple Threat 13, Jackpot 9 (uptimes 1.4/12.2/42.8/33.0%); Jackpot EFFECT_4 +10%
crit. Roll the Bones 1.1 per minute, Keep It Rolling 1.1 per minute (21 casts).

**Ours.** Roll the Bones 2.3 per minute (twice the reference), Keep It Rolling 0.5. Boss-encounter sample: Double Trouble
48%, Triple Threat 47%, Jackpot 0. Odds `spell_rog_roll_the_bones_sets` (`spell_rogue.cpp:1783-1840`): 56/28/12/4,
Sleight of Hand +20% of results 2-4, Loaded Dice +1 level -> without Loaded Dice 47/34/14/5, with it 0/47/34/19; the
reference's 3/32/38/26 needs Loaded Dice on almost every roll and Keep It Rolling keeping the good results (rotation:
`260_outlaw.dsl:39-41` rerolls whenever no set is up; the reference rolls about once per Adrenaline Rush).

**Fix.** Telemetry: carry the crit flag on spell damage rows (tooling, `wow_tooling`) - without it items 5-6 cannot be
measured offline. Rotation: roll only with Loaded Dice or when no set is up and Adrenaline Rush is > ~20 s away; Keep It
Rolling at Triple Threat/Jackpot (exists). Re-measure results per roll from the `RogueOutlaw: Roll the Bones` info line.

**Check.** Results per roll and Jackpot uptime against the counts above.

## 7. Finisher choice: Dispatch 11.9 vs 8.9, Between the Eyes 7.0 vs 10.5 per minute (rotation / resets)

Our Between the Eyes intervals have a median of 6.1 s (cast as soon as it is ready), so the per-minute gap is cooldown
availability: Ace Up Your Sleeve 381828 (3% per combo point -> ~21% reset) and Gravedigger 1265863 (Palmed Bullets ->
free Between the Eyes, reset; reference Gravedigger 1265935 1.42 per minute, Palmed Bullets 85% uptime) are implemented
(`spell_rogue.cpp:1629-1770`). Measure the resets from the `Ace Up Your Sleeve 381828` and `Gravedigger 1265863` debug
lines on a slice before changing anything; with item 2 fixed, Between the Eyes before Dispatch already matches
SimulationCraft.

## 8. Missing casts and consumables

- **Liquid Luster 1295132 (combat potion, item 271886):** the reference drinks 6 per run; ours is staged 6 (`.bots give
  Saedragliax 271886 6`) and never drinks (consumable events runs 3-4: only augment rune, flask, well fed used). Bot
  consumable layer.
- **Tricks of the Trade 1224098 on the tank** (59628 94% uptime on the reference), **Slice and Dice precast** (315496,
  99% uptime), Sprint 3.7/min, Grappling Hook 1.6/min (movement), Feint 1.1/min, Shiv 0.5/min: none cast by ours.
  Tricks and Slice and Dice are rotation rows; the rest movement/defensive.

## Talents (reference build, `tools/talent-audit/talent-audit --stage ... --bot Rogue`; hero tree Trickster)

Implemented by a script or the core and touched by the gaps above: Blade Flurry, Dancing Steel, Deft Maneuvers (wrong
strike id, item 4), Grand Melee 1259469 (EFFECT_1 into the copy), Restless Blades (works: ~1 s per combo point
measured), Killing Spree + Supercharger/Forced Induction (item 5), Blade Rush, Opportunity/Fan the Hammer/Quick Draw
(script ids `:1845-1990`), Ace Up Your Sleeve, Gravedigger 1265862/1265863/1265861, Keep It Rolling, Loaded Dice, Sleight
of Hand, Preparation, Supercharger, Danger Sense, Thistle Tea, Unseen Blade/Disorienting Strikes/Flawless Form/Coup de
Grace/Devious Distractions (Trickster), 2-piece (core: 1296588 `ADD_PCT_MODIFIER` on Dispatch) and 4-piece
(`spell_rog_outlaw_tier_set_4pc` `:1999-2012`, Fang Strike 1301405: ours 5 applications in two boss encounters, reference
2.4/min). Core spell modifiers (Fast Action, Expert Duelist, Crescendo of Violence, Deep Cuts, Menacing Rush, Precision
Shot, Combat Potency, Quick Fingers, Triple Threat/Jackpot's Restless Blades +30% via the passive-aura recalculation
`SpellAuraEffects.cpp:1270-1320`). Dummy-unhandled per the audit, not shown to cost damage here: Alacrity 193539 EFFECT_1,
Combat Stamina 381877 EFFECT_1, Nimble Flurry 441367 EFFECT_1/2 (Flawless Form's Blade Flurry bonus is read in
`HandleOutlawProc` by label 2941), Cloud Cover, So Tricky, Hoodwink, Smoke, Surprising Strikes (label modifiers on
Trickster spells; defensive/utility). Greenskin's Wickers and Ruthless Precision are not in the reference build (Roll the
Bones in this patch lands on the four set auras).

## Items

| item / effect | reference | ours | state |
|---|---|---|---|
| Zul'jin's Guillotine Technique 270173 -> Perfected Guillotine 1306624 | 162k/hit, 21.3k/cs | 157k, 22.3k | correct |
| Zatha'tek, Breath of Corruption 271093 -> Breath of Corruption 1305395 | 33.3k, 3.2k/cs | 38.9k, 3.4k/cs | correct |
| Twisted Horror's Tendril 281215 -> Devastating Power 1310414 (crit stacks), Void Eruption 1310209 | 94% uptime; 9.6k/hit | present; 10.6k/hit, 0.28 /cs | per hit correct; rate = enemies nearby (all-nearby damage) |
| Venomfang 1306635 / Venomfang Burst 1306639 (Venomcursed set: Venomcursed Haste/Ascendance) | 2.5k, 6.0k | 3.6k, 5.7k; burst 0.22 /cs | per hit correct; burst count = enemies nearby |
| Weapon enchant 8689: Rune of Unleashed Fire 1286970, Rune of Lingering 1287663, Rune of the Versatile Warrior 1287770 | 5.9k, 371 | 8.0k, 398 | correct (ours higher per hit) |
| Arcanoweave Insight 1229746 (embellishment) | 73% | present | correct |
| Enchants 7961/8031/7987/8159/7993/7967, gems 240890/240906/240914/240983 | - | staged from the same file | stats; not separately measured |
| Tier: Chosen Bloodslayer's head/chest/hands/legs (4 pieces) | 2-piece, 4-piece Fang Strike | implemented | correct |
| Liquid Luster 271886 (potion) | 6 drinks | 0 | **missing** (item 8) |

## Ranked fix list

| # | mechanic | lost (ref - ours per in-combat s) | layer | check |
|---|---|---|---|---|
| 1 | Blade Flurry 22482 chains to every enemy (ChainTargets 25) | inflates ours: 2.84M/s vs 724k/s at 7+ targets | C++ SpellScript on 22482 | <= 7 copies per source, never the primary |
| 2 | Between the Eyes bonus: duration per combo point ignored, instances do not overlap | ~15-18% of every Outlaw ability (per hit 0.63-0.66) | core duration (DurationPerResource) + 315341 AuraScript | uptime >= 85%, per-hit ratio ~0.8 |
| 3 | Blade Rush gated out of Adrenaline Rush | 72k (94k at 7+) | DSL `260_outlaw.dsl:42` | >= 4 cpm |
| 4 | Blade Flurry strike 331850 instead of 429951 with Deft Maneuvers | 59k ref vs 6k ours (mostly pack size) | C++ `:2464` + script row | 429951 rows, crit up |
| 5 | Killing Spree per hit ~0.8 below the common factor | 18.5k | measure (dmgcalc), then C++/DSL | Killing Spree/Sinister Strike ~3.1 |
| 6 | Roll the Bones rerolls, no Jackpot; crit unmeasured | crit share of all | DSL + telemetry crit flag | results per roll |
| 7 | Between the Eyes 7.0 vs 10.5 per minute | 16k | measure resets first | resets per minute |
| 8 | Combat potion, Tricks of the Trade, Slice and Dice precast | potion: versatility x 6 | bot consumables, DSL | casts present |
