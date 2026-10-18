# item 697 - Divine Toll 375576 / Divine Resonance pulse 386731 spec spell dispatch

Code: `spell_pal_divine_toll` (spell_paladin.cpp, before AddSC) bound to both ids by `2026_10_18_01_world_pal_divine_toll.sql`.
Hit units are collected in OnEffectHitTarget (all 3 dummy effects), the cast happens in AfterCast: Toll = up to eff0 (5) enemies
(Holy: enemies then injured allies) each cast with TRIGGERED_FULL_MASK; Prot also ModifyPower(HOLY_POWER, eff4=1) per target;
pulse = one cast (Prot/Ret: caster victim if selected else nearest enemy; Holy: hostile explicit target, else enemy, else lowest-HP injured ally).
Per-cast log: logger `bots` -> Bots.log: `divine-toll-cast caster= src= spell= target=` and `divine-toll-power ... holypower=a->b`.

## Findings
- The brief's effect-index mapping is wrong at runtime: in 375576 the enemy hits arrive on eff1, allies on eff0/eff2 (target types 16/31 vs
  DB2 listing); in the pulse likewise. So the script classifies the hit unit by relation (IsFriendlyTo / IsValidAttackTarget), not by effect index.
- This tree has no TRIGGERED_IGNORE_LOS; TRIGGERED_FULL_MASK is used (LOS not separable).
- `.bots summon <bot> <entry> [hpPct] [dmgMult]` summons ONE creature per call (3rd arg is the despawn hp %, not a count): to get a
  multi-target Toll, loop `bots summon Andra 36 1 0.05` x2 every 5 s while the Toll is ready (60 s cd).

## Evidence (native Prot Andra, golem fight, Bot.Debug.SpellHits=1 in slice bots.conf)
Window: Toll on 4 golems, +4 Holy Power, then 3 pulses:
  src=375576 spell=31935 target=...0234/0233/0230/022D ; `divine-toll-power targets=4 holypower=0->4`
  src=386731 spell=31935 target=...0235, ...0235, ...0236 (3 pulses ~5 s apart)
`spellhit: Andra guid 4 spell 31935 -> Harvest Golem` lines follow each dispatch. Whole boot: 10 src=375576, 8 src=386731 lines.
Counterfactual (spell_script_names rows deleted, worldserver restarted, same staging ~70 s): src=386731 0, src=375576 0, divine-toll 0.
spellhit 31935 count was 27, NOT 0: the Prot rotation casts the real Avenger's Shield itself, so that part of acceptance 3 cannot be 0; the
dispatch lines (0) are the discriminating observable. Rows were restored by INSERT afterwards.

## Left / not proven
- Real Avenger's Shield cooldown not consumed: not read back (code path is a triggered cast; verify in the client with Toll then AS).
- Ret (Judgment 20271) and Holy (Holy Shock) branches code-reviewed only (user decision). Holy's 375609 60% effectiveness and Ret's
  eff5 +50% Judgment damage are out of scope.
- Toll cast is not logged by the bot rotation ("verified" lines absent for dummy spells), so the counterfactual Toll window is inferred.
