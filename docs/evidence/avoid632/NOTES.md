# Item 632 - retail (SimulationCraft) avoidance model for player Dodge / Parry / Block

## What changed (src/server/game/Entities/Unit/StatSystem.cpp, Player.cpp/.h)
* Removed the old `m_diminishing_k` / `parry_cap` / `dodge_cap` tables and `CalculateDiminishingReturns`, and the dead
  (commented-out) `Player::GetDodgeFromAgility` body in Player.cpp. New anonymous-namespace helpers in StatSystem.cpp:
  `AvoidPerStrAgiByLevel[120]` (SimC `_gt_avoid_per_str_agi_by_level`, verbatim, C(90+) = 191.29742347),
  `AvoidanceVerticalStretch` (DH 0.02 else 0.01), `AvoidanceHorizontalShift` (Druid 1/0.97 else 1/0.94),
  `BlockVerticalStretch` 0.0067, `AvoidanceDiminishingReturns(x,s,h) = x/(x*s+h)`.
* `UpdateDodgePercentage`: 3 + (Rogue/Hunter/Shaman/Monk/Druid/DH) createAgi*C^-1 + MOD_DODGE_PERCENT, DR part = bonus agi/C + CR_DODGE.
  `GetDodgeFromAgility` is now implemented in StatSystem.cpp (same signature).
* `UpdateParryPercentage` (CanParry only): 3 + (Pal/War/DK) createStr/C + MOD_PARRY_PERCENT, DR part = bonus str/C + CR_PARRY.
* `UpdateBlockPercentage` (CanBlock only): 3 + non-mastery MOD_BLOCK_PERCENT effects; DR part = mastery-driven MOD_BLOCK_PERCENT
  effects (SPELL_ATTR8_MASTERY_AFFECTS_POINTS + BonusCoefficient != 0, the `UpdateMastery` test) + CR_BLOCK.
* `Player::UpdateStats`: **STAT_STRENGTH now calls `UpdateParryPercentage()`** - without it the Prot spec's Strength
  change (620 -> 644) never refreshed parry (first boot read 6.2410 instead of 6.3588). Agility already refreshed dodge.
* CONFIG_STATS_LIMITS_* clamps unchanged. New debug log `entities.player.avoidance` (`LogAvoidance`, Player.h) at the end
  of each Update*Percentage; enabled only in the slice conf (`Logger.entities.player.avoidance=1,Server`).

## Staging (the brief's method)
Fresh character **Avoidpal** (guid 179, account 1) created in the client UI (Human, Paladin, Northshire);
`.character level Avoidpal 90` from the console while it sat at the character list; in world
`C_SpecializationInfo.SetSpecialization(2)` (Protection), then `PlayerSpellsUtil.OpenToClassTalentsTab()` (frame must be
SHOWN - with it hidden ImportLoadout fails `treeInfo nil`) + `PlayerSpellsFrame.TalentsFrame:ImportLoadout(WS,"Prot632")`;
export string afterwards == the 630 string. Starter gear removed with `.additem <id> -1` typed in the client chat (8 items,
`eq=""` read back). Mace: `.additem 275536 1 1651` in chat + `C_Container.UseContainerItem`; counterfactual `.additem 275536 -1`.
Bots: 8 fresh `.bots create AvX <race> <class>` + `.character level AvX 90` + `.bots login` (the pool's own bots were
`.bots logout`-parked so the 8-bot cap took them; a worldserver restart re-picks pool bots - log them out/in again).
`docs/evidence/avoid632/wth.sh <char> '<lua>'` is the eval round trip.

## Result (`.wth eval` on Avoidpal, Server.log `WTH reply`)
| state | Dodge | Parry | Block | Mastery | expected |
|---|---|---|---|---|---|
| naked | 3 | 6.3588 | 20.4874 | 12 | 3.00 / 6.36 / 20.49 PASS |
| + Preyhunter's Scepter | 3 | 7.1816 | 21.0504 | 12.6957 | 7.18 PASS / 21.07: **-0.02** |
| mace removed | 3 | 6.3588190078735 | 20.487403869629 | 12 | identical to naked PASS |

The block -0.02 is entirely the mastery input: TC gives the mace 32 mastery rating (12.6957%) vs retail 33 (12.72%) - the
item-630 rounding gap (crit 46 vs 47 likewise). The formula itself: 10 + DR(12.72, .0067) = 21.068 (retail), 10 + DR(12.6957)
= 21.050 (logged `nondr 10.0000 dr_in 12.6957 result 21.0504`). Fixing it is item-stat work (bonus 1651 rating), not avoidance.

## Bots
`python3 docs/evidence/avoid632/formula.py <lines>` over every `avoidance:` line of the boot: `formula: 450 lines, 0 off`,
9 classes seen (Warrior, Paladin, DK, DH, Monk, Druid, Rogue, Mage + a pool Hunter). `excerpt.txt` = the last line per
(character, stat) + the Avoidpal WTH replies (`formula: 75 lines, 0 off`).
Note vs the brief: **Rogue CanParry() is true** (Rogues parry on retail too) -> Rogue parry = 3 (+ DR rating); Rogue/Mage
block and Mage parry are 0. DK/DH/Monk/Druid block = 0 (no block skill). Warrior has CanBlock() without a shield -> block 3;
TC's CanBlock gate is unchanged (out of scope).

## Acceptance
`tools/observe/observe slice-avoid632 check docs/evidence/avoid632/avoid632.check` -> `check: 22 passed, 0 failed`.

## Left
* Mace mastery/crit rating 32/46 vs retail 33/47 (item 630 finding) - the only reason block reads 21.05 not 21.07.
* Live verification: vplan 632 (human reads the sheet on live after promote).
