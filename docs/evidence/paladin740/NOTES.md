# Item 740 - Protection paladin spell power from attack power matches retail

Character: **Andra** (guid 4, Human Paladin L90, `characters.primarySpecialization = 66`), from the slice's copy of the live
characters DB. GM setup while offline: equipped slots and backpack (bag 0 slots 0-18 and 35-62, 24 rows) deleted from
`character_inventory`. Loadout: the "Prot630" string from `docs/evidence/paladin630/NOTES.md` was not stored on this copy;
imported through `PlayerSpellsFrame.TalentsFrame:ImportLoadout(S,"Prot630")`, read back as the active string
(`raw/loadout.txt`, identical to 630's) and as `character_trait_config` 1794349535 "Prot630" after `saveall`.
Dummy: `.npc add 87318` typed in client chat (`setup.test`; the chat lines need `type --raw`). Judgment was put on action
slot 9 (`C_Spell.PickupSpell` + `PlaceAction`) so the cast sampler can press it. Casts: `tools/client-testing/cast-sampler.py`
(each GO verdict in `wth-and-casts.txt`). Mace: `.additem 275536 1 1651` + `/equip item:275536`; removed with `.additem 275536 -1`.
`combatstop Andra` (console) ended the dummy's combat before the out-of-combat client reads (in combat they read `<secret>`).
No GM `.aura`/`.cast`/`.learn` on Andra.

## Fix (worktree commit a234758c7b)
* `UnitDefines.h:36` `UNARMED_WEAPON_ATTACK_POWER = int32(0.5f * 6.0f)` (= 3, an empty hand is a 0.5 DPS weapon).
* `Player::InitStatsForLevel` (Player.cpp:2454) sets main and off hand weapon attack power to 3, ranged to 0.
* `Player::_ApplyWeaponDamage` (Player.cpp:8417/8420): unequip/disarm writes 3 for main/off hand (ranged keeps 0), and a
  weapon attack power change now calls `UpdateSpellDamageAndHealingBonus()` when aura 366 is held (before, only a stat or
  mastery change on the same item refreshed the spell power fields).
* `Unit::SpellBaseDamageBonusDone` (Unit.cpp:7194) / `SpellBaseHealingBonusDone` (Unit.cpp:7685): total attack power is
  `std::round`ed before the override percent.

Code reads (no run): white melee is unchanged - `Player::CalculateMinMaxDamage` (StatSystem.cpp:461) reads
`GetTotalAttackPowerValue(attType, false)`, which excludes weapon attack power. Disarm - `HandleAuraModDisarm`
(SpellAuraEffects.cpp:2522) calls `_ApplyWeaponDamage(slot, item, !apply)`: applying the disarm writes 3 (unarmed); removing it
clears `UNIT_FLAG_DISARMED` first, so `CanUseAttackType` passes and the weapon value is written back. Equipping while disarmed
returns early, so the hand stays 3.

## Results (client `.wth eval M2()`; server `Bot.Debug.SpellHits` `sp`)
| state | client sp / heal | client ap (base) | server 19750 heal sp | server 275779 dmg sp | retail | TC before (item 630) |
|---|---|---|---|---|---|---|
| 1 naked | 732 / 732 (req 3, 11) | 721 | 732 (amount 3776) | 732 (amount 4317) | 732 | 728 client and server |
| 2 Preyhunter's Scepter | 951 / 951 (req 32) | 726 | 951 (amount 4884) | 951 (amount 5889) | 951 | client 951, server 952 |
| 3 mace removed | 732 / 732 (req 33) | 721 | 732 (amount 3648) | 732 (amount 4455) | 732 | 728 |
| re-equipped | 951 / 951 (req 38) | 726 | - | - | 951 | - |

Counterfactual (bots tip before the change, item 630's raw values, same character and loadout):
`docs/evidence/paladin630/raw/naked_stats.txt` and `cf1_stats.txt` `"sp":728,"heal":728`; `docs/evidence/paladin630/spellhit-run2.txt`
`spell 275779 ... sp 728 type dmg` naked and 111 lines with `sp 952` (mace), e.g. `spell 19750 -> Andra ... sp 952 type heal`.

## Acceptance
`tools/observe/observe slice-i740 check --since-boot stacks/active/slice-i740/tree/docs/evidence/paladin740/paladin740.check`
-> `check: 8 passed, 0 failed`. Curated lines: `spellhit.txt` (Bots.log), `wth-and-casts.txt` (Server.log), `raw/*_m2.txt`.
Raw logs: `RAW-WINDOWS.md`.
