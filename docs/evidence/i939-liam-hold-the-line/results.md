# Item 939 - Prince Liam Greymane 36140 holds the line (slice-i939)

Fix: migration 2026_11_05_01_world (StaticFlags1 |= 8 UNKILLABLE, ScriptName) + npc_prince_liam_greymane_duskhaven
(gilneas_chapter_1.cpp): creature damage to him is dropped; every 2-5 s while not engaged he
EngageWithTarget()s the nearest live 34511 within 16 yd of his home.

## Staging (stage.sh)
Item 705 pattern. Cursor 133 -> step_order 52: `SELECT MIN(id) FROM bot_guide_step WHERE guide LIKE '%Worgen Starter'`
= 10643; id 10643+133 = 10776 = step_order 52 `turnin 14336`. Bots: Wghunt (hunter, first fixed build with
AttackStart) and Wgdruid (druid, final build), both level 9, roster mode staged.

## Observables
- Turn-ins to 36140 (bot event log, turnins.txt): both bots `turned_in 14336 ... entry 36140` then
  `turned_in 14347 ... entry 36140`. Bots.log carries no INFO line for a turn-in (the event log does).
- `acceptance.check` (observe check --since-boot): 5 passed - ScriptName:unkillable, respawn row 255635 = 0,
  turnin_ender_dead for 14336/14347 = 0.
- liam-health.test (run-test exit 0): 10 `.wth do Mabel targethealth` samples, each
  `"full":1,"hp":24033,"maxHp":24033,"name":"Prince Liam Greymane"`, 10 of them with
  `"targetOfTarget":"Forsaken Invader","targetOfTargetOnIt":1`.
  UnitHealth is a secret value to addon code in 12.x (`.wth eval` -> `"<secret>"`, compare -> error), so the read is
  the secure carrier's new fixed verb `targethealth` (slice copy WthSecure.lua.slice-copy, diff
  WthSecure.item939.diff for tools/client-testing/secure/WthSecure.lua; server allow-list in BotCommands.cpp).

## Bot deaths, steps 133-141 (baseline: 20 deaths on a slice, 94 on live)
- Wgdruid: 0 `DIED: killer 'Forsaken Invader'`. 10 real invader kills for 14347 during step 136 (keg), ~13-20 s
  each with Wrath (5176, ~250 dmg on a 2404-hp invader), mana rests of ~48 s; lowest decision bot_hp 40.7%.
  Step 133 -> 141 took 12.5 min.
- Wghunt: 0 deaths, but it killed no invader: its 14347 kill objective went 0 -> 10 in 2.3 s through
  BotQuestMgr.cpp:12760-12823 (`!bot->IsValidAttackTarget(target)` -> `KilledMonsterCredit` "interacting"),
  10 credits from one invader (Creature-...-34511-0000000D2B). The observer client read an invader as
  UnitReaction 4 (neutral). Its one death (`DIED: killer 'Forsaken Footsoldier' (entry 36810 ...)`) is at the
  ships (-2047, 2605), after step 141.
