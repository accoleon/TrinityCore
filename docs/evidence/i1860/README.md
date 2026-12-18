# Item 1860: a bot's rotation stops after Spectral Illusion 1250385

Slice i1860. Fix commit 3cd64e7828 (binary `TrinityCore rev. 3cd64e782828`).

## Cause
Spectral Illusion 1250385 carries `SPELL_ATTR0_CANCELS_AUTO_ATTACK_COMBAT` (SpellMisc Attributes[0] 0x140010; Fade 586
is 0x50000 and has no such bit). `Spell::finish` ends such a spell with `unitCaster->AttackStop()`, which sets the
caster's `m_attacking` (its `GetVictim()`) to null. A player keeps its target selected (`Player::SetTarget` is a no-op)
and casts on. The bot's rotation (`BotRotationMgr::UpdateBot`, the `inCombat && !victim` block) re-acquires only among
attackers (`FindNearbyAttacker`); a Raider's Training Dummy never attacks, so the bot has no victim, every rule misses
(`idle why=no_rule_matched_no_victim`) and the dummy drops combat 5 s later (`fight_end result=evade`).

It is not a guardian or burst effect: one 1250385 cast is enough (the pre-fix slice run stalled on the first proc, from
Desperate Prayer 19236). One illusion per Fade did not stall in item 1811 because the Dungeoneer's Training Dummy melees
back, so `FindNearbyAttacker` found it again.

Instrumented call (temporary stacktrace in `Unit::AttackStop` for a player, pre-fix boot, symbolized with addr2line):
```
Unit::AttackStop()
Spell::finish(SpellCastResult)
Spell::handle_immediate()
Spell::_cast(bool)
Spell::cast(bool)
Spell::prepare(SpellCastTargets const&, AuraEffect const*)
AuraEffect::HandleProcTriggerSpellAuraProc(AuraApplication*, ProcEventInfo&)
AuraEffect::HandleProc / Aura::TriggerProcOnEvent / Unit::TriggerAurasProcOnEvent / Unit::ProcSkillsAndAuras
Spell::TargetInfo::DoDamageAndTriggers(Spell*)
Spell::handle_immediate / Spell::_cast / Spell::prepare
BotRotationMgr::RunDslRotation / BotRotationMgr::UpdateBot / BotAI::UpdateAI
```

## Fix
`Spell::finish` notes the cancelled victim and swing state for a bot caster (`BotAI::NoteAttackCancelled`); the rotation's
no-victim path re-attacks it first (`BotAI::TakeAttackCancelledVictim`: once, bot still in combat with it, alive, attackable,
cancel under 10 s old) and writes `Combat.rotation.cast what=retake_victim by_spell=<id>`. General for every spell with the
attribute, any target that does not attack back.

## Results (`dummy.stage`, the 1250378 `spell_proc` row deleted in the slice world DB + `reload spell_proc`, 182 s each)
| window | t0..t1 ms | Illusa damage | DPS | active | rotation casts | idle no_victim | fight_end |
|---|---|---|---|---|---|---|---|
| i1811 before (reference) | 1797571550825..1797571733273 | 107,200 | 588 | 11 s | 3 | - | evade |
| slice pre-fix binary | 1797573166378..1797573348378 | 0 | 0 | - | 5 (self buffs) | 4 | evade at 5.0 s |
| fix + trace binary | 1797573350410..1797573532410 | 14,493,203 | 79,633 | 181.5 s | 324 (143 retake) | 0 | none |
| fix, final binary | 1797573683813..1797573865813 | 14,469,658 | 79,504 | 181.7 s | 327 (146 retake) | 0 | none |

245 `Triggering spell 1250385 from aura 1250378` lines in the final-binary boot before the row came back.

## Regression, 1811 row restored (`fade.stage`, Dungeoneer's Training Dummy spawn 10001437)
Window 1797574104735..1797574136469: 2 Fade 586 casts, 2 new `Triggering spell 1250385` lines (248 -> 250), 2
`retake_victim by_spell=1250385` 200 ms after each Fade, 33 rotation casts, 172 hits, 2,175,808 damage, fight_end
`won` (dummy killed) after 31.7 s. `acceptance.check`: 2 passed, 0 failed.

Queries: `../i1811/dps.sql`, `window.sql` (`:t0`/`:t1` substituted) over the archived events database (`RAW-WINDOWS.md`).

## Round 2: the attack stays dropped after an escape spell
`BotAI::TakeAttackCancelledVictim` returns nullptr (and clears the record) when the bot has a stealth or invisibility
aura or `UNIT_FLAG2_FEIGN_DEATH`, the victim has a break-on-damage crowd control aura, the bot `IsLeaving`/`IsRetreating`
(the state `leaving`/`retreating` read), or the cancelling spell's own effects include `SPELL_AURA_MOD_STEALTH`,
`MOD_INVISIBILITY` or `FEIGN_DEATH` (Vanish's stealth lands after the cancel). A first version that also returned on
`bot->HasAura(cancelling spell)` blocked Spectral Illusion itself (1250385 puts a dummy aura on the caster) and stalled the
burst (2 casts in 60 s); that clause is removed.

| step | window t0..t1 ms | result |
|---|---|---|
| 1 burst (`dummy.stage`, row 1250378 deleted) | 1797575328000..1797575513893 | Illusa 15,105,372 damage, 81,258 DPS (79.5k earlier), 122 cast + 149 `retake_victim`, 92 idle `no_rule_matched`, 0 `no_victim` idles |
| 2 Vanish (`cc.stage`, Outlaw p50 Rogga at the Raider's Training Dummy, `.bots cast Rogga 1856 creature:31146`) | 1797575521880..1797575533274 | Vanish result 0, aura 1784 on the bot, 0 `retake_victim` |
| 2 pre-guard comparison (first guard binary 13ec2eeb50, stealth/invisibility check only) | 1797575012690..1797575035551 | Vanish 1856 cast at 1797575017894, `retake_victim by_spell=11327` at 1797575018623: the stealth aura was not yet on the bot when the cancel was read, which the cancelling-spell check closes |
| 3 Fade (`fade.stage`, row restored) | 1797575807632..1797575847708 | 2 Fade 586 casts, 2 `retake_victim`, 23 casts, fight_end `won`; `acceptance.check` 2 passed 0 failed |

Gouge/Blind on a creature was not shown: a staged victim (`.bots target victim spawn`) or an open-world mob (Blackrock
Invader, Narg, Morgaine) dies within 10 ms to 1.6 s of the level 90 Outlaw's first swing, before a `.bots cast` lands
(results 118 out of range / 126 spell in progress), and the dummy's Blind (result 0, window 1797575100198..1797575117812
on the first guard binary) shows no `retake_victim` but the dummy takes no crowd control, so the victim-aura clause is
read from the code only. The unguarded bd46ba9292 binary was not run for the Vanish case.
