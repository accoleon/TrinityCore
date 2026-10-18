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

## Stack source - NOT resolved
Added a `OnProc`/`AfterProc` stack-gain line on the 425518 script (`Light's Deliverance 433674 stack gain ... from spell N`):
it fired ZERO times while 433674 climbed (1 -> 60 within a minute). So 433674's stacks do not come through 425518's
PROC_TRIGGER_SPELL handler in `Aura::TriggerProcOnEvent`. Other spell effects with EffectTriggerSpell=433674: SpellEffect
1232903 (parent 1236391 "Paladin Templar 11.2 Class Set 2pc" aura 42 eff1), 1271322 (parent 1261525), 1146237 (425518 eff1 periodic
226). Next: find who applies 433674 (log in an AuraScript on 433674 / Aura::ModStackAmount, or `spell_linked_spell`/set-bonus
scripts), then decide whether a spell_proc filter is needed. No spell_proc filter was added; 2026_10_17_08_world_pal_lights_deliverance.sql unchanged.
Whether Empyrean Hammer is the only source is therefore unverified (stack jumps of +2..+6 per second suggest several hits).

## Housekeeping
Run-1/3 GM-staged files (stage.sh, stage-prot.test, run*.txt, lib.sh, probe.sh, p.sh) removed.
