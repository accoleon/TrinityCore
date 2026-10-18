# Item 662 - Light's Deliverance free Hammer of Light (run 5, bot-driven, no GM staging)

## Recipe (no client, no .aura/.cast/DB edits to the character)
Fixture `templar662` (root `bot_rotations_dsl/_fixtures/`, compiled to the slice characters DB), hostile Harvest Golem
(creature guid 99275100, entry 36, HealthModifier 3000) at (3836,-4041,27) map 1116 + `.bots summon Andra 36 100 0.1`
when it had died. Console: `bots login Andra`, `bots spec Andra protection|retribution` (out of combat only: teleport away
first), `bots strategy Andra templar662`, `bots goal Andra leveling`, `bots teleport Andra 3840 -4041 27 1116`.
Reads: `bots aura Andra <id>` (new, RBAC 1023, auth migration 2026_10_17_02).
Loggers `spells.paladin` / `bots` are DEBUG in the slice conf (bot cast lines are in Bots.log).

## Code (commits dedeaecf9a.., this branch)
- BotRotationMgr.cpp: `G_Ready` evaluates `Unit::GetCastSpellInfo(base)`; RunDslLadder casts the resolved id (+trigger flags) and
  logs DEBUG `{bot} cast {base} -> {resolved}` on `bots`. `knows()` stays on the base spell (the override is not learned).
  Note: `Player::GetCastSpellInfo` hides the 1-arg overload, call through `static_cast<Unit const*>`.
- BotCommands.cpp/BotRbac.h: `.bots aura <bot> <spellId>`.
- spell_paladin.cpp: `Hammer of Light 427453 cast: caster X holypower a->b free433732 bool`; traded line gains `path tick|aftercast`.

## Evidence (verbatim)
Prot: `Andra cast 375576 -> 427453`; `Light's Deliverance 425518 tick: Andra stacks 60/60 opener 375576 unavailable true`;
`Light's Deliverance 425518: Andra traded 60 stacks for a free Hammer of Light path tick`;
`Hammer of Light 427453 cast: caster Andra holypower 5->5 free433732 true` (HP 5 stays 5: a paid cast would be 5->2);
`bots aura Andra 433674` -> `present stacks 34` (rebuilding), `bots aura Andra 433732` -> absent after the free cast.
Ret: `Andra cast 255937 -> 427453`; `Andra traded 50 stacks ... path tick` (Ret's max stack is 50, Prot's 60);
`Hammer of Light 427453 cast: caster Andra holypower 5->5 free433732 true`. Only the `tick` path showed in these runs; `aftercast`
did not (the bot's own free cast is consumed before stacks refill to max).
Counterfactual (Ret; deleted spell_script_names 425518/427453 + spell_proc 433732, restarted): `bots aura Andra 433674` ->
`present stacks 50` and stays after ~150 s; 0 `traded`, 0 `427453 cast`, 0 `425518 tick` lines; one `255937 -> 427453` resolved cast
still happened (the engine override) and the cast then costs Holy Power. Rows restored exactly (spell_proc row dumped first), restart,
`traded ... path tick` returned = scripts loaded. (A `characters.power2` read was only a snapshot of 5; not used as proof.)
Regression smoke: the only resolved casts besides Hammer of Light are `35395 -> 404542` (Crusader Strike -> Templar's Strike, a real
override). Trailbot (leveling, not in combat) logged no casts in the window, so the "other bot still casts" smoke is WEAK; Andra's
own Judgment/Avenger's Shield/Blade of Justice casts continued (rotation cast verified lines).

## Stack source - RESOLVED (run 8): spell 1261525 "Light's Judicator"
No code probe needed: `AuraEffect::HandleProcTriggerSpellAuraProc` already logs `Triggering spell X from aura Y proc` on
`spells.aura.effect` (set `Logger.spells.aura.effect=1,Server` in the slice conf). Prot, Andra on templar662, ~1 min of combat:
`DEBUGAuraEffect::HandleProcTriggerSpellAuraProc: Triggering spell 433674 from aura 1261525 proc` x433,
`... from aura 425518` x0, `... from aura 1236391` x0 (Andra does not wear the 2pc: `bots aura Andra 1236391` -> absent).
1261525 = "Empyrean Hammer deals $s1% increased critical strike damage and its critical strikes have $h% chance to grant an
additional stack of Light's Deliverance" (`bots aura Andra 1261525` -> present). So the extra stacks (the +2..+6/s jumps) are the
legitimate Empyrean Hammer crit talent, a retail source. 425518 eff0 never fires (run-5 OnProc zero lines explained).
Decision: NO spell_proc change; 2026_10_17_08_world_pal_lights_deliverance.sql unchanged. Diagnostic OnProc hook removed.

## Housekeeping
Run-1/3/5 GM-staged files (stage.sh, stage-prot.test, run*.txt, lib.sh, probe.sh, p.sh) removed.
