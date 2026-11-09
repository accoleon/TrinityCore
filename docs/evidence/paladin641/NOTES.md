# item 641 - Shake the Heavens 431533 (Templar)

## Fix
- `sql/updates/world/master/2026_11_08_03_world_pal_shake_the_heavens.sql`: `spell_proc` 431533 limited to Hammer of
  Light (SpellFamilyName 10, SpellFamilyMask0 0x20000000, SpellTypeMask 0x7, SpellPhaseMask 0x1); `spell_script_names`
  431533 `spell_pal_shake_the_heavens`, 431536 `spell_pal_shake_the_heavens_periodic`. Applied by the updater
  (`updates` row `2026_11_08_03_world_pal_shake_the_heavens.sql RELEASED`).
- `spell_paladin.cpp`: 431533 OnEffectProc -> 431536 on the paladin; 431536 OnEffectPeriodic -> 431398 on the current
  target (alive + IsValidAttackTarget), else the closest live enemy in combat with the paladin within 30 yd in LOS, else
  nothing. DEBUG lines on `spells.paladin`: `431533 proc`, `431536 tick ... pick target|closest|none`, `431398 cast ... result N`.

## Slice run (console only, vplan 641 rehearsed)
- Bot Shaketest (guid 45), level 90, spec 66: `character_trait_entry` has 117823 (Shake the Heavens) and 117813
  (Light's Guidance). `.bots aura Shaketest 431533` -> `present stacks 1 remaining -1ms`.
- `.bots summon Shaketest 36 100 0.1` (vplan step 8) despawns the golem at once: the hpPct argument is the bot's
  health floor (`summon despawned: hp 73%, reason hp`). Use `36 10 0.1`.
- Staged mode does not hold the bot at the teleport: between fights it flies back to its guide (map 0).
- Native Prot rotation and the `templar662` fixture both cast Divine Toll (375576) but never Hammer of Light:
  `BotRotationMgr.cpp:6333` gates on `SpellHistory::IsReady(375576)` (60 s cooldown) before the override is resolved
  at `:6405`, and the ready aura 1246643 lasts 20 s (DurationIndex 18). Read while it was up:
  `aura 1246643 Hammer of Light: present stacks 1 remaining 5542ms` with
  `rotation spell 375576 not cast: gate 'ready' refused it (... the spell's own cooldown is running)`.
  The one resolution seen (`Shaketest cast 375576 -> 427453`, right after login) failed with SPELL_FAILED_NO_POWER (0 Holy Power).
  Ret is no way around it: Wake of Ashes ChargeCategory 2285 has MaxCharges 1, recovery 30 s > 20 s.

## Check (`shake641.check`, --since-boot): 6 PASS, 4 FAIL
PASS: proc/script rows, migration applied, 0 `Spell 431533/431536 [EffectIndex: 0] does not have triggered spell`
(the nospell logger is live: 11011 such lines for other spells), 0 procs off a non-Hammer-of-Light spell while the
bot cast Judgment 275779, Shield of the Righteous 53600, Avenger's Shield 31935, Divine Toll (17 verified casts, 3 Divine Toll).
FAIL: no Hammer of Light cast, so no 427453 proc, no 431536 tick, no 431398 cast.

## Rotation fix (`BotRotationMgr.cpp` RunDslRotation, commits bc80e4ded5 + 6386a59827)
- The override (`Unit::GetCastSpellInfo`) is resolved right after `HasSpell`, before the target derivation and the
  gates; `castInfo` is the resolved SpellInfo (== `spellInfo` with no override).
- Read on `castInfo`/`castId`: the default target of a target-less `cast N` (`IsPositive`), the retreat gate
  (`IsChanneled`/`CalcCastTime`), the `ready` gate (`IsReady`), the `gcd` gate (`HasGlobalCooldown`), the refusal keys
  and the NO_POWER bucket, the empower rank (`IsEmpowerSpell`, current spell id), `QueueCastVerification`, the
  NO_POWER cost dump. Refusal lines name `375576 (-> 427453)` when the ids differ.
- Kept on the rotation's `spellId`/`spellInfo`: `HasSpell`, `NoteConjureCast`, the heal/peel/debug cast lines, the
  summon-pet probe, the Victory Rush / Recuperate special cases (all key on the rule's spell).
- Why the target: after the gate fix the cast failed `SPELL_FAILED_BAD_TARGETS` - Prot's rule is `cast 375576` with no
  target and Divine Toll's DUMMY effects rate it positive, so the default target was the bot; Hammer of Light effect 0
  is TARGET_UNIT_TARGET_ENEMY (6).

## Slice run on 6386a59827 (vplan rev 2 rehearsed)
- Steps 1-11 reply as the plan expects. Correction: step 6 `.bots spec` answers `Bot 'Shaketest' is in combat; retry
  out of combat.` when the bot has already pulled a mob at its login spot (seen once of two): run step 7 (teleport)
  before step 6.
- A 10-hp-floor golem (`36 10 0.1`) dies in ~21 s with Hammer of Light refused NO_POWER throughout; the one cast then
  came after the bot hearthed to Elwynn (map 0) and its hit killed the worg, so ticks 1-3 had no enemy (`pick none`).
  Three golems at `36 1 0.1` give a Hammer of Light inside the fight.
- Final boot (check below): `Hammer of Light 427453 cast: caster Shaketest holypower 0->0 free433732 true`, one
  `431533 proc ... spell 427453`, 4 ticks each followed by `431398 cast ... result 0`.
- Over the three Shaketest fights: 3 Hammer of Light casts, 3 procs (proc == cast), 0 procs off 275779/53600/31935/
  375576, 0 `Spell 431533|431536 [EffectIndex: 0] does not have triggered spell`. Ticks: 4 per proc (12); 431398 casts:
  1 + 4 + 4 (the 3 missing are the map-0 ticks with no live enemy).
- Target fallback: a bot's `current` is `GetSelectedUnit()`, which the rotation never sets to a hostile, so every bot
  tick takes `pick closest`. One case had the Hammer of Light target die before the first tick (golem ...0475,
  `427453 landed on 'Harvest Golem' (hp 16504 -> 4686)`, then `summon despawned ... reason killed`); its 4 ticks picked the
  closest in-combat enemy (Raider's Training Dummy 87320). The `pick target` branch (a player's selection) was not exercised.

## Regression (Arms Warrior, spec 71, 4-8 golems, ~2 min each)
Arms has two overrides: Slam 1464 -> 1269383 and Whirlwind 1680 -> Cleave 845.
- New build, Regtest / Regtwo: casts 6673 845 772 260708 228920 167105 107574 7384 436358 (+163201 in Regtwo);
  `cast 1464 -> 1269383` 57 / 39, `cast 1680 -> 845` 59 / 39; refusals 845/772/12294/1464(-> 1269383) NO_POWER,
  163201 TARGET_AURASTATE, 57755/12294/772 OUT_OF_RANGE.
- Old build (93fe8d061b rotation file), Regbase / Regold: casts 6673 845 772 260708 228920 167105 107574 (+1231411);
  refusals 845/772 NO_POWER only; no rule below 107574 reached (0 `cast 1464|1680 ->` lines, 0 gate lines).
- The non-override spells both builds reached are the same set. The old runs never reached rules 70-82 (Rend 772 was
  rage-starved 4 and 1 buckets vs 10-11 on the new runs; Regbase's second wave fought level-90 golems in map 0), so the
  A/B does not show whether the deeper rules (7384, 436358, 12294, 163201, 57755) differ. In code, a rule with no override
  has `castInfo == spellInfo` and `castId == spellId`, so its target, gates, keys and lines are unchanged.

## Check (`shake641.check`, --since-boot, final boot): 10 PASS, 0 FAIL
