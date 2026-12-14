Item 1716 Devourer, second round against Zalam (raid finder Nek'zali 3470, reference Qd8PDF6ZC7MtLWXG#22, 192.0 s,
Zalam 288.7 k/s). Slice i1716dr2 on the bots tip f4e0effc4c. Staging: ../devourer-dr/zalam.stage, one concurrent copy
per `--suffix`; Bot.Stage.SkipFinderItemLevel = 1. Scripts: ../devourer-dr/scripts/compare.py and timeline.py
(bots-events.sqlite, encounter id, bot name).

Builds and copies:
- before: fd4804de8a (bots tip + Hungering Slash diagnostic lines), xa = encounter 1 (182.5 s), xb = encounter 2 (194.2 s).
- after1: 28f433c58f (fix + diagnostics), ya = encounter 3 (197.1 s), yc = 4 (191.2 s), yb = 5 (188.9 s).
- final: ccd8a68906 (fix, diagnostics dropped), za/zb/zc (after2-*.txt).

Lead 1, Hungering Slash (Reaper's Toll 1245470 / Hungering Slash 1239123 -> damage 1239127):
- DB2: 1245470 is a 1 s dummy aura on the caster (SpellEffect 1246525, DurationIndex 36); spell_dh_hungering_slash casts
  1239127 at the caster's position. 1239127: ImplicitTarget1 16 (TARGET_UNIT_DEST_AREA_ENEMY), EffectRadiusIndex1 14 = 8 yd,
  no cone, no facing, no cooldown/GCD category. The area check (WorldObjectSpellAreaTargetCheck) takes 8 yd + the target's
  combat reach, center to center.
- Diagnostic (before window, raw Server.log archived): of 27 Reaper's Toll casts, 14 were within 5 yd of the victim
  (bot->GetDistance) and all 14 hit; 13 were beyond 5 yd (10-39 yd) and 4 hit. Hungering Slash out of the form: 6 of 6
  within 5 yd hit, 3 of 6 beyond. Every miss is range, none is targeting.
- Why beyond 5 yd: the DSL's generic Voidblade row (step 6) has no distance gate, so when the gated Reaper's Toll row
  holds, step 6 presses the same button (Voidblade resolves to Reaper's Toll / Hungering Slash). And the Devourer's
  `posture ranged` walks the bot back out during the global cooldown that follows the charge granting the slash
  (Pierce the Veil, Predator's Wake), so the gated row rarely sees 5 yd.
- Fix: strategy row directive `melee_while_aura <spell>` (new column bot_rotation_strategies.melee_while_aura,
  BotRotationMgr::StrategyRangedPosture answers melee while the bot carries the aura); the Devourer sets 1217607 (Void
  Metamorphosis). Every Voidblade-button row presses it for Hungering Slash 1239525 / Reaper's Toll 1245523 only
  within 5 yd. after1 diagnostic: Reaper's Toll 3/3 and Hungering Slash 9/9 within 5 yd, 0 beyond (first minutes).
- Zalam lands Vengeful Retreat's strike 198813 21 times (in melee at every leap); ours 3 before, 9-14 after.

Lead 2, The Hunt at the form's entry:
- Zalam's timeline (../devourer-dr/zalam-timeline.txt): Predator's Wake after the window's last Collapsing Star at 49.5
  (form ends 59.2) and 184.6; the only reset left unused is 127.1, 2.7 s before the form ends at 129.8. The Hunt is not
  ready at entry 2 (87.0, 37.5 s after the 49.5 Predator's Wake) and is ready at entry 3 (160.8, 50.4 s after 110.4).
  Zalam does not hold Predator's Wake for the entry; there is no rule to copy.
- Ours: The Hunt 0 casts in 5 of 6 before/after1 copies, including the first entry: the bot enters the form on the
  trash before the boss, Predator's Wake (shared category 2427, 90 s) is then on cooldown at the pull. Out-of-form gaps
  are 32-36 s (Zalam's 28 and 31 s), shorter than The Hunt's cooldown, so holding the last Predator's Wake would trade
  an in-form Predator's Wake (form bonus, Reaper's Toll grant, Voidsurge) for an out-of-form The Hunt. No gate added.

Lead 3, per-hit damage:
- Crit (encounter_spell crits/hits, ya/yb/yc pooled): Void Ray 28-29%, Consume 33%, Devour 28%, Hungering Slash 36%,
  Voidsurge 34%, Cull 29%; Collapsing Star 17/17. zalam-damage-events.json carries no hit type, so Zalam's crit share
  is not in the stored reference; the round 1 figure (Consume/Devour 20% vs 42.5%) is not reproduced here (ours ~30%).
- Twisted Horror's Tendril 1310404 (Devastating Power 1310414, 15 s, stacks to 20): SpellProcsPerMinute 137 is
  BaseProcRate 20 with Flags 1; its one SpellProcsPerMinuteMod (394) is Type 4 (spec) with Param 0 / Coeff 0, a no-op.
  SpellInfo::CalcProcPPM reads only the mod rows, never SpellProcsPerMinute.Flags, so if Flags 1 is haste scaling
  (unverified here) the rate misses (1 + haste). 20 per minute x 15 s holds about 5 stacks; Zalam's ~9 would need more
  than haste. Open.
- Devourer's Bite 1241532 (12% per application, 4 max, 10 s): spell_proc 1240201 masks (family 0x40000000 / 0x40000 in
  mask 2) match Voidblade 1245414, Pierce the Veil 1245483, The Hunt 1246167/1246169, Predator's Wake 1259431; its
  EffectSpellClassMask (mask 2 bit 31) covers Voidblade 1245414 and The Hunt 1246169 among others (not enumerated). Stacks follow those hits, which
  rise with the charge casts above.
