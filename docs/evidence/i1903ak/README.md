# i1903ak: offline fixes after i1903ai - curse dispel, Blade Flurry copy, Outlaw / Restoration / Brewmaster reads, rolling periodic debug line (item 1903)

Base: slice/i1903ai 61de7a4c22d (linear on bots 4640dc8aab9), then slice/slice-i1903ah's two commits cherry-picked (Mystic Touch
113746, 308 crit auras on melee/ranged abilities, Counterstrike / Spinning Crane Kick); its migration renumbered
`2026_12_19_17_world_monk_mystic_touch_counterstrike.sql` -> `2026_12_19_19_...` (`wow-sql-migration next`; `check`: ok).
No staged fight. Inputs: the i1903ai raw windows (`$RUNTIME_ROOT/evidence/i1903ai/`, see `RAW-WINDOWS.md`) and the reference
`i1903q-ref-hoard.json` / `i1903q-ref-casts.json`. Boot: `boot.check` / `boot-check.txt` 52/52 PASS (i1903ai's and i1903ah's checks
plus the new rows).

## 1. Curse dispel never fires (the +24 wipe on route pull 5)

Cause: Purify Spirit 77130 EFFECT_1 (dispel Curse) has 0 base points; Improved Purify Spirit 383016 (taken by the stage's
Restoration build, talent-audit: `383016 ... dummy-unhandled`) is a SPELL_AURA_DUMMY that nothing read. `SpellRemovesType`
(BotRotationMgr.cpp:1958) and `TypeMaskOf` (BotRotationMgrDispelOrders.cpp:77) read the effect's value after spell mods: 0, so the
`dispel_magic_curse` walk skipped Curse and the dispel planner saw Purify Spirit as Magic only - no curse dispeller, no order, no
refusal line. The core `Spell::EffectDispel` removed 0 curses for the same reason. The same holds for every "Improved" cure: Nature's
Cure 88423 (Curse, Poison) / 392378, Cleanse 4987 (Poison, Disease) / 393024, Purify 527 (Disease) / 390632, Detox 115450 (Poison,
Disease) / 388874 - all dummy auras over 0-point dispel effects.

Fix (generic, one place): `SpellEffectInfo::CalcValue` (SpellInfo.cpp) gives a SPELL_EFFECT_DISPEL with no points 100 (the cure's
other effects' value) while the caster has the cure's talent. Both the core dispel and the bot readers (`SpellRemovesType`,
`TypeMaskOf`, the do-not-dispel guard) go through CalcValue, so the planner now counts Curse for Purify Spirit. Non-healer specs
with a cure now carry the controller's dispel order row (`include _kits/dispel_assigned.dsl <spell>`): Balance/Feral/Guardian
Remove Corruption 2782, the mages Remove Curse 475, Elemental/Enhancement Cleanse Spirit 51886, Shadow Purify Disease 213634,
Protection/Retribution Cleanse Toxins 213644, Brewmaster/Windwalker Detox 218164, Devastation/Augmentation Expunge 365585. The
planner keeps the party's healer first (tier 0) and orders another dispeller only when the healer cannot take the application
(BotDispelPlanner.cpp:410-418); in Den of Nalorakk the Feral's Remove Corruption is the second curse dispeller. Rotation migration
regenerated (`compile_dsl.py --migration`, hash 08E4214A...); boot check rows 51-52.

Starvation Effigy 245567 kill priority: the guide vocabulary has no trash kill priority. `priority` exists only inside an
`encounter` block (a DungeonEncounter id, `bot_encounter_unit`), and the marks that turn it into a kill order run only while that
encounter's boss is engaged (`BotAI::UpdateEncounterMarks` needs `ActivePolicy`); `IsPriorityAddInCombat` alone (map + entry) only
lifts the pack rules, it does not switch targets. No roadmap item names a trash priority (`roadmap search "kill priority|priority
add|trash priority|kill-first"`: 0). No guide line is written: it would not compile. Needs a trash-priority verb and its target
switch (framework work), proposed as its own item.

## 2. Blade Flurry copy (`bf_offline.py` -> `bf-offline.txt`)

Cause: the `x36%` is right - Grand Melee talent 1259469 EFFECT_0 is ADD_FLAT_MODIFIER PointsIndex1 +8 on Blade Flurry (28 -> 36), and
the reference copy without Flawless Form or Adrenaline Rush is exactly 0.360 of its source (p10 0.360, n 34) with the reference's
Versatility at 27.7 %: the source hit already carries Versatility, so the copy adds none. The copy also multiplied Deft Maneuvers
381878 EFFECT_0 (+100 on label 2941), which belongs to Blade Flurry's own strike 331850 (labels 16/292/20/2941; 22482 has no 2941).
Fix: `spell_rog_blade_flurry::HandleOutlawProc` drops the Versatility term and skips Deft Maneuvers' label modifier.

| buff group (i1903ai label) | n | old median | new median | reference |
|---|---|---|---|---|
| none (x2.00) | 142 | 0.875 | 0.360 | 0.360 |
| Adrenaline Rush only (x2.40) | 15 | 1.055 | 0.432 | - |
| Flawless Form (x2.50) | 446 | 1.094 | 0.450 | 0.477 |
| Flawless Form + Adrenaline Rush (x3.00) | 214 | 1.386 | 0.540 | 0.522 |

## 3. Outlaw per hit 0.46-0.75 (not fixed)

Sinister Strike, i1903ai dmgcalc: AP 3807 x 1.223 = 4656, pctDone 1.2991 (Versatility), spellmodMul 2.4788 (Adrenaline Rush p20,
Jackpot 1214937 p20, Between the Eyes p14, Outlaw 137036 p51). Reference (refmul.py, same buff set): AP 4080 x 1.223 x 3.17 without
Versatility. Two terms: AP 0.933 (Void-Touched 1264426 and Arcanoweave Insight 1229746 are up on ours too - telemetry
encounter_aura; the gap is the gear/primary stat, not a missing aura) and the multiplier 2.479 vs 3.17 (0.78). Mystic Touch (in this
branch) explains x1.05 of it; x1.22 is left. The Roll the Bones results all carry +15 % (EFFECT_2) on Sinister Strike in the data,
ours reads p20; Flawless Form 441326 is finishers only; Tricks of the Trade 59628 adds damage only with the PvP talent Thick as
Thieves 221622. Not found in this round: the next read is a target-side term (Fazed 441224 EFFECT_0 uptime on the boss, other
taken modifiers in the reference's unmitigatedAmount) and Pistol Shot's term rebuild.

## 4. Restoration Chain Heal (`resto-heal-casts.txt`; not changed)

The party rule (`group_members < 10 and count(party_members, hp_pct <= 90) >= 2 and target_hp_pct <= 90`, 264_restoration.dsl
line 105) is evaluated correctly: `party_members` counts every living member on the map (BotRotationMgrTargets.cpp:529, no range),
and it sits before the party Healing Wave row. Heal casts of the run by rule band: Healing Wave at the projected-59 row 22 (that row,
line 89, is above Chain Heal), Healing Wave at 90 24, Healing Wave at 80 3, Riptide 44, Chain Heal 3. Pull 1 (Thornclaw Gatherers
only, the Strikers skipped) hurts the tank alone, so the two-member count fails and Healing Wave at 90 fires - the reference's first
pull has Keen-Eyed Strikers' bleeds on the whole party, so its Chain Heal 12 is not comparable. Pull 5 (Feast of Misery on all
five, 23:05:54.9-23:07:50): of 38 heals, 15 are the projected-59 Healing Wave (mostly on the tank), 14 Riptide, 8 at band
90 (Chain Heal 3 of them, Healing Wave 5), 1 other; the projected row outranks Chain Heal by row order. Proposed (not
done, needs a staged +24 pull to judge): in a party, Chain Heal on the projected member when two or more members are at 90 % or
less, ahead of the single-target projected row.

## 5. Brewmaster (`brewmaster-melee-taken.txt`; not changed)

- Counterstrike on 44-64 % of Tiger Palms: of the 315 melee hits that landed on the tanks (310 trash, 5 boss), 170 carried a recorded dodge chance >= 100 %
  (Elusive Brawler stacks) and still landed - attacks that could not be dodged at all: `Unit::RollMeleeOutcomeAgainst`
  (Unit.cpp:2611-2621) refuses a player's dodge from behind and while it casts a non-melee spell. The Brewmaster casts no channel
  (Spinning Crane Kick 322729 once), so the hits come from behind: the pack stands around the tank. The rate of dodges therefore
  sets the Counterstrike share (307 dodges of 666 swings). Next read: the attackers' angle to the tank (a facing line in the tank's
  combat position) - a positioning defect, not the proc row.
- Aspect of Harmony 0.04 / Coalescence 0.41 on the boss: the one Celestial Brew of the 33.4 s kill drew 1,317 vitality
  (`Aspect of Harmony 450711: Viadoka draws on 1317 vitality`): the pool was empty at the pull - the previous draw's Purified Spirit
  expelled it and Keg Smash with Coalescence draws 100 % of each Keg Smash hit from it (spell_monk.cpp:1784-1792). The reference
  fight is 236 s with several draws on a full pool. Proposed: Celestial Brew waits for a pool worth drawing (a DSL read of 450508
  EFFECT_4); not done.
- Touch of Death: the reference casts it at 515,056 ms of a window ending 515,079 (the killing blow, the "less health than you"
  branch, 1,465,134 = the monk's maximum health, 1,247,326 amount); ours is also the killing blow at 0.7 %. Same timing; the 0.11
  per-hit ratio is the boss's remaining health, not a defect.

## 6. Arms Deep Wounds: debug line

`AuraEffect::CalculateAmount` (SpellAuraEffects.cpp, rolling periodic carry) logs `RollingPeriodic <spell> eff <i> caster <c>
owner <o> self <0|1> remaining_ms .. aura_ms .. remaining_dmg .. new_ticks .. extra_ticks .. base .. amount .. estimate .. carry ..`
on `spells.dmgcalc` for every calculation that found a running copy. `self 1` marks a recalculation of the running effect itself:
the loop counts the effect being recalculated, so a `RecalculateAmount` without a new application (a stat or modifier change)
spreads the remaining ticks over a full new duration while the aura's own duration is unchanged - the proposed cause of the drops
without an application (9,924 -> 4,579). The next run reads 262115's lines with `self 1`.

## Still open

Trash kill priority (no guide verb); Outlaw x1.22 multiplier; the tank's dodgeable share (attackers behind); Chain Heal row order in
a party under heavy damage; Celestial Brew timing on an empty pool; Deep Wounds recalculation (read the new line first).
