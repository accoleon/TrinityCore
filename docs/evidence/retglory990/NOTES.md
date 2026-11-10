# Item 990 - Retribution Radiant Glory (slice-retglory990)

Fix boot: `TrinityCore rev. eb772b0fdd82` (`./stack.sh rev slice-retglory990`: `rev ok`).
Slice `configs/worldserver.conf`: `Logger.bots=2,Console Bots`, `Logger.spells.paladin=2,Server`,
`Logger.spells.aura.effect.nospell=3,Server`.

## Staging (the brief's, run in vplan order with `observe slice-retglory990`)
| step | command | reply |
|---|---|---|
| 1 | `.bots create Retglory 1 2 0` | `Created bot 'Retglory' (guid Player-1-0000002D) on game account 2#27.` |
| 2 | `.bots mode Retglory staged` | `Bot 'Retglory' mode: staged.` |
| 3 | `.bots login Retglory` | `Bot 'Retglory' is logging in (roster: enabled).` |
| 4 | `wait --online Retglory --timeout 180` | `held: ... = 1 after 0s` |
| 5 | `.character level Retglory 90` | `You changed level of Retglory to 90.` |
| 6 | `.bots teleport Retglory 3840 -4041 27 1116` | `Bot 'Retglory' teleported from (-8914.6, -133.9) map 0 to (3840.0, -4041.0, 27.0) map 1116 (the given coordinates).` |
| 7 | `.bots spec Retglory 70` | `Bot 'Retglory' specialization: retribution.` |
| 8-10 | `.bots summon Retglory 36 1 0.1` x3 | `Summoned 36 (Harvest Golem) on 'Retglory', despawns at <= 1% hp.` x3 |
| 11 | `wait --grep "Wake of Ashes 255937 cast: caster Retglory" --from boot --timeout 240` | `matched ... x1 after 3s` |
| 12 | `wait --grep "Radiant Glory 458359: ... 454351 duration 8000" --from boot --timeout 60` | **`timeout after 60s ... matched 0/1`** - the line reads `duration 12000` (below) |
| 13 | `wait --grep "Hammer of Light 427453 cast: caster Retglory" --from boot --timeout 120` | `matched ... x1 after 0s` |
| 14 | `logs --log Bots.log --since-boot --match count --grep "Retglory cast 31884 -> 462048"` | `0` |
| 15 | `.bots delete Retglory` | `Bot 'Retglory' left the roster and is logging out; its character is erased once the session is gone (a "Bot '<name>' ... deleted" line in Bots.log confirms it).` |
| 16 | `wait --log Bots.log --grep "Bot 'Retglory'.*deleted" --from boot --timeout 60` | `INFO Bot 'Retglory' (Player-1-0000002D) deleted (.bots delete): ...` |

Talent check before the fight (`saveall`, then `characters.character_trait_entry` for Retglory, node entries
102519/102525/125129): rows `102519 1` (Avenging Wrath) and `102525 1` (Radiant Glory), no 125129 (Crusade).

## Result (`check-output.txt`, `observe slice-retglory990 check --since-boot retglory990.check`): 9 pass, 1 fail
- 0 `Retglory cast 31884 -> 462048` and 0 `Retglory cast 31884` lines (Bots.log). Baseline on slice-paladin644: 334.
- 7 `Wake of Ashes 255937 cast`, 7 `Radiant Glory 458359 ... Avenging Wrath 454351 duration 12000`, 4 `Hammer of Light
  427453 cast` (Server.log), 29 Bots.log `Retglory cast 255937 -> 427453`.
- 0 `Spell 458359 [EffectIndex: 0|1] does not have triggered spell`.
- Ordering: every Radiant Glory line is directly followed by its Wake of Ashes cast line (7/7 pairs), the same
  `Spell::_cast` (OnCast applies the aura before the damage, AfterCast logs the cast). The rotation never touched 31884.

## Why duration 12000, not 8000 (the one FAIL)
The bot's build has Divine Wrath (node entry 115439, TraitDefinition 120451, spell 406872): SpellEffect 1069959 is
`ADD_FLAT_MODIFIER` (107) `SPELLMOD_DURATION` (MiscValue1 1), +4000 ms, `EffectSpellClassMask2=8448` (256|8192), and
454351 carries `SpellClassSet=10 SpellClassMask2=256`. SpellDuration 31 = 8000 ms; 8000 + 4000 = 12000. The core
applies the DB2 spell modifier; the script does not touch the duration. SimulationCraft (midnight
`sc_paladin_retribution.cpp`) defines `talents.divine_wrath` and applies it nowhere, so it gives no answer.
The brief's oracle (8000) ignores Divine Wrath; the vplan step 12 grep needs `duration 12000` for this build (or
`duration (8000|12000)`), or a decision that Radiant Glory's Avenging Wrath is not extended by Divine Wrath.

## Form chosen
A hook in the existing `spell_pal_wake_of_ashes` (OnCast), not an AuraScript on 458359: 458359's two effects are
`SPELL_AURA_OVERRIDE_ACTIONBAR_SPELLS` (332), which is not in SpellMgr's `isTriggerAura` list, so the talent gets no
generated proc entry and never procs (nothing to silence: 0 nospell lines). 255937 already has its
`spell_script_names` row, so no SQL is needed.

## Hammer of Wrath during the 454351 window
Not observable from these logs: Bots.log logs only override casts (`{} cast {} -> {}`), and no `spells.paladin` line
covers Hammer of Wrath 24275 (0 lines naming 24275 in either log). The rule's `has_aura(31884|384376|231895)` gate does
not list 454351, so the window does not open it.
