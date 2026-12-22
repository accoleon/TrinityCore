# i1903fa: the open findings of the i1903ew review (item 1903)

Offline run on `slice/i1903fa`: `slice/i1903ew` (dd3051e1077) and 70b270e0053 (`slice/i1903ea`, sixth merge round) merged.
The one conflict was the generated rotation SQL, regenerated with `compile_dsl.py --migration`. No party was staged.

## Finding 3 of i1903ew: off hand on normal and heroic (3e2771fc307)

- Verified: `creature_template.flags_extra` 0x800 has no difficulty; 241812 and 245143 have `DamageModifier` rows for
  difficulties 0, 8 and 23 only, so 1 (normal), 2 (heroic) and 205 (follower) read row 0, which held 1. The off hand is half
  (`Unit.cpp`, `UNIT_MOD_DAMAGE_OFFHAND` 0.5), a creature takes no dual-wield miss penalty (`MeleeSpellMissChance`), and a
  swing scales with `BaseAttackTime` (`CalculateMinMaxDamage`, `GetAPMultiplier`), so the interval does not change the damage
  a second.
- No reference: `spawn-recon logs 'Den of Nalorakk' --map 2825 --difficulty dungeon-heroic|dungeon-normal --scan-pages 10`
  reads "0 reports, 0 fights" for both (500 recent reports of the zone hold Mythic+ fights only). `wcl-ref` holds Mythic+
  references only for this dungeon.
- Changed: `DamageModifier` 0.6667 (1 / 1.5) on the difficulty 0 row, in `2026_12_21_15` (241812) and `2026_12_21_10`
  (245143). The melee damage a second is what it was with one weapon at 1. It is not a retail size.
- Read on the slice's database after the boot:

| entry | difficulty 0 | 8 | 23 | BaseAttackTime | flags_extra |
|---|---|---|---|---|---|
| 241812 | 0.6667 | 5.6 | 5.6 | 2000 | 2048 |
| 245143 | 0.6667 | 2.4 | 2.4 | 2000 | 2048 |

- `2026_12_19_08` sets row 0 back to 1 if it alone is re-applied, as it also sets the 8 and 23 rows back to its own values.

## Finding 4: the healers' hold clock (af19fb2f351)

- Verified: `HealerHoldSinceMs` was cleared by a ready, a spent bound, a resume, or an ask that saw a member in combat. The
  puller does not ask while it fights a pack, so an ask after the fight kept the old start.
- Changed: `HealersHold` records when it was asked (`HealerHoldAskedMs`); a hold not asked for longer than
  `HOLD_ASK_GAP_MS` (5 s, after which `Plan` closes its order) starts again (`BotDungeonPrepRules::HoldLapsed`, covered by
  `tests/game/BotDungeonPrepRules.cpp`). `HealerHoldSpentPull` is untouched. No new pure rule, so no new test.

## Finding 5: the pre-pull phase of a second attempt (6d0adaf302d)

- Verified, and wider than described. `PrePull.Done` was never cleared. Also, a wipe leaves the pulled pack committed
  (`run.Pack`), and `PullerFightPack` re-opens on it with `OpenOn`, which never asks `CommitHolds` or `WalkInHolds`:
  clearing `Done` alone gives that attempt no countdown.
- Changed: `NoteResume` (the recovery lane's resume, after a wipe or a death), when the boss of `PrePull.Done` is alive,
  hostile and out of combat: clears `PrePull`, and lets go of a pack committed to that boss (`run.Pack`, `run.PackAlive`,
  `run.Pull`), so the next tick picks it again as at the first attempt. The resume is not reached while a member fights.
- Not covered: a boss that resets with nobody dead has no resume, and the lane hears nothing of it.
- No pure rule, so no offline test: the change is state handling on live objects.

## Finding 6: the Raging Squall row (1ee8635684a)

- Verified: `2026_11_28_02` drops and rebuilds `bot_hazard_creature_reach`; row 244696 came from `2026_12_21_03`.
- Changed: the row moved into `2026_11_28_02`, the table's one writer. `2026_12_21_03` keeps the arena row.
- Both files applied to a scratch database (`i1903fa_scratch`, dropped after) in the slice's MySQL:

| order | reach entries | arena entries |
|---|---|---|
| 11_28_02, 12_21_03 | 244696, 247301 | 244100 |
| 12_21_03, 11_28_02 | 244696, 247301 | 244100 |
| 11_28_02, 12_21_03, 11_28_02 | 244696, 247301 | 244100 |
| 11_28_02 alone | 244696, 247301 | none |
| 12_21_03 alone | table not created | 244100 |

## Checks (1ee8635684a)

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903fa` | builds, boots, `running revision ok: i1903fa runs 1ee8635684af` |
| `tests/run-offline-tests.sh /build/offline-fa` (new directory) | 719547 assertions in 424 cases pass |
| `wow-sql-migration check --tree ... --stack i1903fa` | verdict ok, 0 pending |
| `DBErrors.log` against the last boot of i1903ew | no new line: the `[1213]` shutdown deadlock and one `spell_proc` line are gone, one proc count reads 46 for 47 |
| `did not pass Validate()` | 53 lines, the same as i1903ew |
| `rotation-dsl-tree`, `dslcheck-pool`, `dslcheck-siblings`, `dslview-kits` | pass |
| `compile_dsl.py --verify-migrations` / `--check-spells` | 54 rows / 13 no-owner findings |

## Only a running party can show

- Normal and heroic melee of The Hoardmonger and the Totemcallers: two swings per 2 s, each at 0.67 and 0.33 of one
  weapon's swing at modifier 1.
- A healer hold after an attack cut one off: a second `healer_hold` `result=held` row and a full 45 s.
- After a boss wipe: `recover` `regrouped`, then `prepull` `result=started` on the same boss, and the party's openers.
