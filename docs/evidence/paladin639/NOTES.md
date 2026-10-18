# Item 639 - Word of Glory 315921

## Run 3 (2026-10-18, slice-wog639): self-cast costs no mana
Fix: `spell_pal_word_of_glory::RemoveSelfCastManaCost` (spell_paladin.cpp) on **OnCast** (after `SelectSpellTargets`,
before `TakePower` and `SendSpellGo`): when the resolved unit target of EFFECT_0 is the caster
(`Spell::IsUnitTargetOf`, new, reads `m_UniqueTargetInfo`) and 315921 EFFECT_1 is present, `Spell::ReducePowerCost(POWER_MANA,
amount)` (new, Spell.h next to `GetPowerCost`) cuts the mana entry by amount% (100 = free). The AfterCast refund is gone.
Holy Power (4098) is untouched; `CalculateHealing` is unchanged. Slice rebased onto bots ee87e501e6 (item 688's
`local_sql_fixes` 2026_10_18_02 needs the tree migration 2026_10_18_01; the old base crash-looped the updater).

Mana read: secure-carrier verbs `.wth do <char> powerarm|powertrace` (+ `spec <index>`, `placeaction <spell> <slot>`),
allow-listed in `HandleWthDoCommand` (BotCommands.cpp). UnitPower is a secret value even in the carrier and a secret
cannot be passed to `SendAddonMessage`, so `plain()` rebuilds it bit by bit with comparisons (secure code may compare
a secret). Diff for tools/**: `addon-powertrace.diff` (WthSecure.lua only; the WowTestHarness copy is unchanged).
Staging: client keys only (`-` Blessed Hammer slot 11, `=` WoG slot 12, placed by `placeaction`), `.npc add 31144`,
`.gm off`, spec via `C_SpecializationInfo.SetSpecialization` from the carrier. The `*.test` files are the scripts.

| state | target | spec history | old build trace min/max | new build trace min/max | HP spent (new) | heal (new) |
|---|---|---|---|---|---|---|
| 1 | dummy (enemy) | fresh login, Prot | 200000 / 250000 | 250000 / 250000 | 3 -> 0 | 29388 (self) |
| 2 | self | Prot | 200000 / 250000 | 250000 / 250000 | 3 -> 0 | 29655 |
| 3 | none | Prot | 200000 / 250000 | 250000 / 250000 | 3 -> 0 | 29447 |
| 4 | dummy, WoG 0.3 s after the 3rd Blessed Hammer | Prot | 200000 / 250000 | 250000 / 250000 | 3 -> 0 | 29631 |
| 5 | dummy | Prot -> Ret -> Prot via the client (mana regen to full first) | not taken | 250000 / 250000 | 3 -> 0 | 30317 |
| 6 | Botwarrior (friendly) | Prot | not reached (old "other" row targeted nothing -> self) | not reached | - | - |

All heals at full health: expected base x (1 + 3 x 0) = base; observed 29388-30317 (+-1.6% around 29.8k, run 2's 29847
naked base). The missing-health bonus was not re-measured: `CalculateHealing` is byte-identical to run 2 (2.53x at 50%,
3.65x at 10%). State 6 not reached: `.wth do Andra target Botwarrior` answers `exists:true`, `UnitCanAssist` true, but
pressing `=` never cast WoG (Holy Power stayed 5, no spellhit) - the questing bot walks out of range between
`.appear` and the key, and at its questing spot (Sunsail Anchorage) Andra (`.gm off`) was killed by mobs
(`UnitIsDeadOrGhost` true, trace mana 0); a typed `.revive` from the dead state did not bring her back within the
budget (`state-friend-npc.test`: spawn Stormwind City Guard 68 and cast on it - not completed). Next run: stage
state 6 at the dummy with `.cheat god` first and a spawned friendly NPC (`.npc add 68`), not the walking bot. Run 2 already showed the other-target cast costing 250000 -> 200000, and the new gate only fires
when the caster is the resolved target, so a cast on another unit keeps the full cost (code path unchanged).

Old-build trace (state 1, every sample in the same client frame t=865 ms): `m 200000, 200000, 250000, 250000, 200000,
200000, cast 200000, 250000 ...` (old-traces.txt). **Root cause of the delay (hypothesis, backed by this trace):** the
server sends PowerUpdate(200000) from `TakePower`, then SpellGo with `CAST_FLAG_POWER_LEFT_SELF` RemainingPower=200000,
then the AfterCast refund PowerUpdate(250000). The client applies SpellGo's RemainingPower on its own path and in its
own order, so the bar can land on 200000 *after* the refund update and stays there until the next power update
(regen tick / the next PowerUpdate, 1-2 s) - timing-dependent, hence inconsistent (spec swap / orbit / relog only
change the timing). With the cost removed before TakePower there is no take, RemainingPower is full, nothing to refund.

## Run 2

Code: `spell_pal_word_of_glory` (spell_paladin.cpp) + migration `2026_10_17_06_world_pal_word_of_glory.sql` (run 1; re-homed from 02 at promote - 03..05 were applied on live first).
Run 2 added console staging verbs in `BotCommands.cpp` (`HandleBotsCastCommand`, `HandleBotsSetCommand`):
- `.bots cast <bot> <spell> [self|<name>] [<hpPct>]` non-triggered cast. With the trailing hpPct it stages in the same
  handler (a questing bot moves hp/mana/HP between console lines otherwise): caster hp%, full mana, 3 Holy Power, strips
  Avenging Wrath 384376/31884 (adds healing), interrupts casts, resets cooldowns/GCD, and `UpdatePosition`s a non-self target
  next to the caster (NearTeleportTo is async -> result 71 LOS). Prints before/after hp, mana, Holy Power and the aura list.
- `.bots set <bot> hp <pct> | power <type> <v> | unaura <id>`; result 91 = NOT_READY (GCD / Holy Power spent by the rotation).
## Results (console.txt, spellhit.txt)
| case | before -> after | heal | ratio |
|---|---|---|---|
| 1 self 100% | mana 250000 -> 250000, HP 3 -> 0 | 29847 | 1.00 |
| 2a self 50% | mana 250000 -> 250000, HP 3 -> 0 | 75517 | 2.53 (exp 2.5) |
| 2b self 10% | mana 250000 -> 250000, HP 3 -> 0 | 108850 | 3.65 (exp 3.7) |
| 3 other bot (Trailbot) | mana 250000 -> 200000, HP 3 -> 0 | 29425 | ~base, no bonus |
| 4 unaura 315921, self 50% | mana 250000 -> 200000, HP 3 -> 0 | 33422 | ~base (1.12, see below) |
Unexplained: the naked base varies 28.9k-33.4k between casts with identical staging (run 1's 83036 heal also). Avenging Wrath
was one source (stripped now); the remaining ~12% is some other transient aura on Andra (not the script: case 4 has no bonus).
Not tuned. Left: identify that aura if exact base matters. Andra's `wogtest` strategy row deleted, strategy back to auto.
