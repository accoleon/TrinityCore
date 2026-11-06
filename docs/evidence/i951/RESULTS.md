# item 951 slice results (bot Wgwtwo, Worgen warrior created with `.bots create Wgwtwo 22 1 0`, native baseline ladder)
Counts from Bots.log of the slice boot (`observe slice-i951 logs --log Bots.log --since-boot`):
- `Wgwtwo.*spell 23922 landed`: 4; `spell 23922 ... verification FAILED`: 0
- `spell 1464 landed`: 21; REFUSED (34)/EQUIPPED: 0
- `spell 34428 landed`: 1; 34428 REFUSED/FAILED: 0
- `Bot 'Wgwtwo' Victory Rush heal: caster hp 351 -> 391 of 409 (+40, 10% of max = 40)`
- Other class, instant: Kevyn (hunter) 185358 verified 24, FAILED 0; Wgmage 319836 verified 8, FAILED 0.
- Not fixed here: spell 100 Charge (3 FAILED) and Steady Shot 56641 (10 FAILED, travel-time missile) still read FAILED.
Wgwarr (guid 38) clone rows: character_inventory slot 15 = item 25 (durability 35), slot 16 = item 2362 (durability 40); slot 14 item 55004 durability 0.
Migration: 2026_11_05_08_characters_bot_rotation_warrior_victory_rush_gate.sql (recompiled bot_rotation_strategies; only the native/100001 row differs from the root compile).
DSL diff (bot_rotations_dsl/native/100001_warrior_baseline.dsl line 17): add `and has_aura(32216)` after `and in_combat` on the Victory Rush rule.
