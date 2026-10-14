# Item 492 - Preservation healer (slice preserv492)

## Code (BotRotationMgr.cpp)
- IsHealingSpell now = IsDirectHealingSpell || one level of TRIGGER_SPELL/TRIGGER_MISSILE || ScriptDrivenHeals table
  (361469->361509 spell_evoker.cpp:505-520; 355913->355916 :287-296; 360995->361195 :714-737).
- LadderHasHealRung moved after the gate enum (forward-declared in the first anon namespace) and also counts a heal
  at `lowest_friend`: ParseTarget (~:1500) stores that pointer gate on Action::TargetExpr and leaves Action::Target = None,
  so the old TargetKind test never saw it (first attempt with a TargetKind::PointerGate test still WARNed).
- Migration 2026_10_13_04_characters_native_preservation_heal_rungs.sql = the 1468 native row of the compiled DSL (15 rules).

## Part 1/2 evidence
- Old native ladder + widened guard (temporary per-rule log): "TMP492 heal rung counted: spell 355913" and "... 360995" (log line removed again).
- New ladder + final guard: Bots.log has `Bot rotation manager loaded ... 1686 step(s)` and 0 lines matching 'has no heal rung'.
  The migration row: updates.name ...native_preservation_heal_rungs.sql state RELEASED.
- 0 segfaults, RestartCount 0.

## Part 3 (all-bot Stockade run, dungeon 12, Zenet = evoker lvl 30 Preservation healer, Botwarrior tank, Furybot/Levelbot/Everard dps)
Temporary instrumentation in Unit::HealBySpell / SendSpellNonMeleeDamageLog (removed, not committed); raw lines in heal-dmg-events.txt.
- Heal landing (effective amount), run 2: 364343 Echo 9x on OTHER members (335 each); 361509 Living Flame heal and 361195 Verdant Embrace heal
  landed only on SELF (2 each); 355916 Emerald Blossom heal: amount 0 on self and on hostile Stockade Riflemen (it hit non-party units);
  366155 Reversion: cast verified landed ('aura applied') 35x in run 1 on other members, but no HealBySpell event (periodic tick path not captured by
  the hook) - the 'cast verified' lines: 364343 on others 35, 366155 on others 22 in run 1. 367226 Spiritbloom / 355936 Dream Breath / 357170
  Time Dilation: casts 'landed' (aura applied) but no heal event for them.
- Party deaths: run ended on the wipe policy (3 wipes). Deaths over the two runs: Botwarrior 3, Furybot 3, Levelbot 3, Everard 2, Zenet 1 (run 2).
  So the ladder does NOT keep this party alive: the healer is the weak point (REFUSED SPELL_FAILED_NO_POWER for 366155/364343/361469/355913/360995 -
  the healer runs out of mana/essence; SPELL_FAILED_OUT_OF_RANGE for 367226/357170).
- Damage gating: 13 TMP492DMG events, all spell 357209 (Fire Breath damage) with party min HP 65-91 %, i.e. NOT >= 92 at the moment of damage.
  Likely DoT/empower ticks of a Fire Breath started while the party was topped up, but not proven; the cast-side gate is `count(party_members, hp_pct <= 92) == 0`.
- Empower finding: `rg -i empower BotRotationMgr.cpp` = 0 hits. The engine casts empowered spells as a plain cast; Spiritbloom/Dream Breath show 'aura applied'
  but no heal ever resolved. The engine cannot release an empowered spell (no hold/release handling).

## Solo concern: NOT measured
Zenet stayed in Stockade (map 34) after the run, goal leveling, xp unchanged 2011 -> 2011 over 9 min, so no kills/min or Living Flame self-heal
vs damage numbers. Needs: teleport the bot out (`.bots teleport Zenet <game_tele>`), then 10 min of questing.

## Recipe
Slice conf: Bot.AutoLogin.Min/Max=0, Bot.Dungeon.QueueWithoutPlayer=1, DungeonId=12, Bot.Debug.CombatMetrics=1; `.bots login` the five bots,
`.bots chromietime <bot> cata` each, `.bots rotation Zenet preservation`; the finder queues the party within a minute.
Evoker Zenet (guid 152) was set to level 30 via characters.level while offline.

## Review fix: runtime callers back on the direct-heal test
The widened predicate is now `IsHealRungSpell` (load-time guard only, BotRotationMgr.cpp:~478/2946). The runtime callers
(InFlightHealCast :528, G_HealNotNeeded :2251, party-heal loop :4159) use `IsDirectHealingSpell` again, so
heal_not_needed(361469) is unchanged for Devastation/Augmentation.
- Rebuilt and booted: `grep -c "has no heal rung" Bots.log` = 0.
- Devastation Living Flame cast on an enemy: NOT shown. Kath (evoker) kept being re-specced to preservation by the LFG role
  ("took specialization 'preservation' for its LFG role") even after `.bots spec Kath devastation`, and its Living Flame
  rung was REFUSED SPELL_FAILED_NO_POWER (mana). Needs a Devastation-spec evoker that stays Devastation (not in a party/LFG) to prove it.
