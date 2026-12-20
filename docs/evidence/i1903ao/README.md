# i1903ao: offline review fixes on i1903ak (item 1903)

Base slice/i1903ak 515ab2113bc rebased linear on bots 9cbf695b3c6 (i1903ag landed). No staged fight. Boot: `boot.check` /
`boot-check.txt` 58/58 PASS. Offline Catch2: `offline-tests.txt` (`[botdispel]`, `[bottankfacing]`, `[BotRotationDsl]` all pass).

## 1. Improved cure talents out of core spell code

`SpellEffectInfo::CalcValue` no longer carries the cure/talent table. Each cure has a class spell script whose
`OnEffectHitTarget` (EFFECT_ALL, SPELL_EFFECT_DISPEL) sets a 0-point dispel effect to 100 while the caster has the talent:
`spell_sha_purify_spirit` 77130/383016, `spell_dru_natures_cure` 88423/392378, `spell_pal_cleanse` 4987/393024,
`spell_pri_purify` 527/390632, `spell_monk_detox` 115450/388874 (`2026_12_19_20_world_improved_cure_scripts.sql`). The client data
has no link from the dummy talent to the cure (talent effects: aura 4, no misc value, no class mask; labels 16/24/292/22 only), so the
bot layer holds the pair table: `BotDispelPlan::ImprovedCures` / `CureEffectValue` (BotDispelPlanner.h), read through
`BotRotationDsl::DispelEffectValue` by `SpellRemovesType`, `TypeMaskOf` and the do-not-dispel guard. Test: `Dispel reads: an improved
cure's 0-point dispel effect counts only with its talent`. Boot rows 51-53, 54-56.

## 2. Restoration Chain Heal in a party

New row ahead of the projected Healing Wave (264_restoration.dsl): in a party with two or more members at 90 % or less, Chain Heal on
the member projected below 60 %. The stored reference fight (The Hoardmonger, `i1903q-ref-casts.json`, Restoration source 3) casts
Chain Heal 37, Healing Wave 17, Riptide 27; i1903ai pull 5 had projected Healing Wave 15 of 38 heals and Chain Heal 3. The
reference's trash pull 5 is not in the stored files (the casts file covers the boss window 278.7-515.1 s only). Boot row 57.

## 3. Brewmaster Celestial Infusion (Master of Harmony)

SimulationCraft midnight `master_of_harmony` list: `celestial_brew,if=buff.aspect_of_harmony_spender.up&!buff.empty_barrel.up`;
`...accumulator.value>0.95*health.max&cooldown.celestial_brew.charges_fractional>1.9`; `...time_to_die<15&accumulator>0.2*health.max`;
unconditional filler after Keg Smash / Breath of Fire / Rushing Jade Wind. Rows now (268_brewmaster.dsl): continue a running draw
(450711 up, Empty Barrel 1265133 down); draw at pool >= 95 % of maximum health; filler (below Expel Harm) at pool >= 30 %; the
on-cooldown row is gone. New DSL read `self_aura_amount_hp_pct(spell, effect)` (BotRotationMgr.cpp `G_SelfAuraAmountHpPct`) reads
450508 EFFECT_4 (`GetVitality`, spell_monk.cpp). Not mirrored: the two-charge test (no maximum-charges read; Celestial Brew's
category 2293 has 1 charge, a talent adds the second) and time_to_die (no such read). The filler threshold 30 % is the
SimulationCraft The War Within list's value (`accumulator>0.3*health.max`), proposed. Boot row 58.

## 4. Tank facing / Counterstrike

`tank-geometry.txt` (`geo.py` over i1903ai's posture geometry lines): of the geometry snapshots with an attacker in reach behind the
tank, 15 of 30 have the tank facing a target out of melee reach (Starvation Effigy 100 yd off while three mobs hit its back), 13 a
target in reach with the pack spread round it. `BotAI::FaceForAction` always set the bearing of the action's target, and
`TankStepBack` never runs while `BotDungeonMgr::TankHoldsSpot` holds the tank (it returns first, BotAIMeleeGate.cpp). Fix: a party
tank facing an action at a hostile target turns inside the target's swing arc (+/-60 less 0.1 rad) to the bearing that puts the
most attackers in melee reach in its front half (`BotAI::TankPackFacing`, pure `BotTankFacing::PackFacing`, 4 offline tests). It
does not move the tank. Not verified in a fight (no staged fight in this run); the geometry line's `in front`/`behind` counts are the
read for the next combined run. Not done: the tank walking to an out-of-reach target with the pack trailing behind it (a targeting
question), and the step back while a spot is held.

## 5. Deep Wounds rolling periodic: proposed cause refuted

`deep-wounds-ticks.txt`: the boss ticks pair 7321/3345, 5425/2479, 9873/4511, 8853/4045 a tick apart, each 2.19x - the "drops without
application" are a critical tick followed by a normal one (encounter_spell: 14 crits of 26 ticks). No caller recalculates a
creature-owned rolling periodic without a refresh: `RecalculateAmount` runs from the caster's own passive/permanent auras
(SpellAuraEffects.cpp HandleModSpell), owned mastery auras (StatSystem.cpp UpdateMastery), mounts and aura load; a refresh goes
`Aura::ModStackAmount` -> `SetStackAmount` (CalculateAmount, `self 1`, old duration) -> `RefreshTimers`. The carry is
remaining + new application spread over the new ticks (SimulationCraft's residual rule); no change. The debug line's comment now
states what `self 1` is.

## 6. Outlaw multiplier: Pistol Shot term by term (`pistol-shot.txt`, `pistol.py`)

Reference hits divided by AP x 0.834 x (1 + Versatility), split first shot / Fan the Hammer extra shot (within 400 ms) and by Adrenaline
Rush 13750 and Between the Eyes 315341; ours `spellmodMul` (extra shots x0.8, Fan the Hammer EFFECT_2's 20 % reduction in our
pctDone). Without Adrenaline Rush: ours/ref 0.845 (first and extra alike; 0.89 with Mystic Touch, which i1903ah added). With
Adrenaline Rush: 0.716-0.745. The Adrenaline Rush share on Pistol Shot is x1.36-1.42 in the reference (n 4-14) against our x1.20
(Menacing Rush 1256630 EFFECT_1 +20 on Adrenaline Rush EFFECT_3, the only modifier of that effect in our data) - the same
direction as Sinister Strike (1.28 vs 1.20). Open: what raises Adrenaline Rush's damage effect in the reference (a talent or set
bonus that modifies 13750 EFFECT_3 or EFFECT_4 label 2941), and Fazed 441224 uptime on the boss (the reference file carries the
source's buffs only, not the target's debuffs).
