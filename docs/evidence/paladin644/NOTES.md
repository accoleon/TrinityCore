# Item 644 - Sacrosanct Crusade 431730 and the Hammer of Light cleave 429826

Slice `slice-paladin644`, fix boot binary `a7d101776603`. Loggers: `spells.paladin=2`, `spells.cast=3`,
`spells.aura.effect.nospell=3` (all Server). Staging: `.bots create/mode staged/login`, `.character level 90`,
`.bots teleport <B> 3840 -4041 27 1116`, `.bots spec`, three `.bots summon <B> 36 1 0.1`.

## Mechanism

- `spell_pal_sacrosanct_crusade` (AuraScript on 431730): `DoCheckProc` keeps Divine Toll 375576 for Protection and
  Wake of Ashes 255937 for Retribution; `OnProc` prevents the six DUMMY effects (no nospell WARN) and adds
  eff0 (Prot) / eff3 (Ret) % of max health to 461867. Chosen over hooks in the trigger scripts because 431730 needs a
  script anyway to silence its procs, and the proc hook is the one place that knows the trigger.
- Barrier stacking: `AddSacrosanctCrusadeBarrier` casts 461867 with remaining + add (duration reset) and sets the
  effect amount to that sum (absorb bonuses would otherwise scale the remaining part again); `total` is read back.
- `spell_pal_hammer_of_light` (427453) AfterHit on the enemy target (eff1 TRIGGER_SPELL 1217116 also hits the
  paladin; that hit is skipped) schedules 429826 at the primary +600 ms on the caster's event processor.
- `spell_pal_hammer_of_light_cleave` (429826): area filter drops the primary and dead units, caps at 427453 eff1 (7)
  nearest to the primary; counts hits through a shared counter passed as the cast's custom argument.
- Heal: after the cleave, 461885 with HEAL_PCT = eff1 + eff2 x min(extra,5) (Prot) / eff4 + eff5 x min(extra,5) (Ret),
  cast triggered with proc events allowed; `spell_pal_sacrosanct_crusade_overheal` (461926) records heal/overheal
  and adds overheal to 461867.
- `SpellMgr::LoadSpellInfoCorrections`: 429826 gets `SPELL_ATTR2_ALLOW_DEAD_TARGET` - when the hammer killed the
  primary, the cleave failed with result 13 (BAD_TARGETS from `CheckExplicitTarget` -> `IsValidAttackTarget`,
  `Object.cpp:2383`). `SPELL_ATTR4_ONLY_FLYING_AREAS` did not refuse it at the staging spot (map 1116): every cast
  there returned 0, so the attribute is kept.
- spell_proc: 431730 family 10 mask0 0x08000000, cast phase, Cooldown 1; 461926 heal at hit, triggered can proc,
  Cooldown 1 (0 falls back to the DB2 5000/1000 ms).

## Protection (fix boot, `observe check --since-boot paladin644.check`: 11 passed, 0 failed)

| observable | count / lines |
|---|---|
| barrier lines / `Divine Toll 375576 cast` lines | 6 / 6, all `pct 15`; add 20837 = floor(138915 x 0.15), 20631 = floor(137540 x 0.15) |
| heal lines / `427453 cast` / `427453 hit` / cleave lines | 4 / 4 / 4 / 4 |
| cleave `result 0` | 4 of 4; hits 4,5,4,5 (2 golems + Dungeoneer's/Raider's Training Dummies 87318/87320 at the spot) |
| heal pct | extra 4 -> 23, extra 5 -> 25 (15 + 2 x min(extra,5)); base 31634/34385 = floor(137540 x pct/100); heal == base (461885 ignores caster modifiers) |
| primary never in hits | offline pass over the per-hit lines: 4 cleaves, 0 with the primary among its hit lines or hits != hit lines, max 5 |
| additive barrier | heal `overheal 34385 barrier 34385` then `barrier ... add 20631 total 54984` (34353 left + 20631); earlier boot `overheal 20837 barrier 41674` after a 20837 barrier |
| overheal at full health | every heal on this boot: overheal == heal, barrier rises by it |
| nospell WARN for 431730/461926 | 0 |
| barrier lines with another trigger id | 0 (6 lines with `spell [0-9]+`, 6 with `spell (375576|255937)`) |

`spells.cast` logs only client casts (`Spell.cpp:4834` `m_fromClient`), so bot triggers are counted from the new
DEBUG lines `Divine Toll <id> cast` / `Wake of Ashes 255937 cast` and the existing `Hammer of Light 427453 cast`.

Other Templar talents: Shake the Heavens 431533 procs only with `spell 427453` (none off 429826: the cleave is cast
with `TRIGGERED_FULL_MASK`, which disallows proc events). No Undisputed Ruling line on this boot.

## Not done

- Retribution: the bot never casts Wake of Ashes. Its rotation resolves Avenging Wrath 31884 to Radiant Glory 462048
  (`BotRotationMgr.cpp:6255-6265`, `GetCastSpellInfo` override) and casts it every tick (155 times on the fix boot,
  278 on an earlier one; `Sacroret cast 31884 -> 462048` in Bots.log), so no Wake of Ashes / Hammer of Light.
- Counterfactual: `.unlearn` has no console form (`Command 'unlearn 431730' does not exist`) and the slice has no
  client to select the bot; a trait reset would also remove Divine Toll / Hammer of Light.
- A primary despawned before +600 ms (the `.bots summon` watcher despawns a killed golem within 250 ms) gets no cleave:
  the line reads `result 13 (primary gone, not cast)`; seen on an earlier boot, 0 on the fix boot.
