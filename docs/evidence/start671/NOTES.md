# Earthen (2739) and Haranir (2694) starter quests with functional world data

Migration: `sql/updates/world/master/2026_10_27_01_world_earthen_haranir_start_data.sql` (id from
`wow-sql-migration next --db world --stream tree`; `check` verdict ok; `updates` row RELEASED after the boot).
Creature guids 99275074..99275089 (the slice DB's max creature guid was 99275073; 99275084 is unused).
No C++ change. Functional data, not retail: no retail coordinates exist, the Zygor guide points are the positions.

## What the migration does
- `creature` rows on map 2739 (z read on the slice: the bot's start position and `.bots position` navmesh/vmap reads at each
  guide point): Dawn 221839 (1441.62,-261.721,11.0), Diagnostics Scanner 222024 (1433.13,-240.304,5.5), Cognitive Scanner
  223110 (1365.51,-210.745,5.5), Dawn 221887 (1432.06,-24.452,11.4), Foreman Uzjax 221891 (1434.13,-24.452,11.4), Primary
  Interface 224809 (1447.64,-13.036,11.4), Secondary Interface 224797 (1418.02,-13.213,11.4), Tertiary Interface 224810
  (1432.83,22.718,11.8), Dawn 221888 (1401.56,107.236,25.0); the questgivers carry per-spawn `creature.npcflag` 3. Twins of the
  five credit creatures at z 0.0 (Findings 2).
- `creature_queststarter`: 221839->79200, 221891->79201, 221891->83328. `creature_questender`: 221887->79200, 221888->79201,
  221888->83328, 245102->90958.
- `creature_template.AIName='SmartAI'` on 222024, 223110, 224809, 224797, 224810, 246284 (no other spawn or script uses them).
- SAI `SMART_EVENT_OOC_LOS` (hostility any, 16 yd, 1 s cooldown) -> `SMART_ACTION_CALL_KILLEDMONSTER` on the invoker:
  222024 -> 223036; 223110 -> 223037, then (linked) 225995, then 223038; 224809 -> 222568; 224797 -> 222569; 224810 -> 222570.
- Haranir: `creature` 99275083 = template 246284 "Outsider's Gear" at (1249,858,1328.1) in phase 26622 with an OOC_LOS
  `SMART_ACTION_ADD_ITEM` 246129 on the invoker; conditions (source type 22): quest 90958 taken, objective 462363
  (sludgers) progress 13, objective 462388 (the item) progress 0.

## Findings
1. Bot paths (BotQuestMgr.cpp): a `talk` step with an npc id credits only a TALKTO objective or a MONSTER objective whose
   ObjectID is that npc (DoBoundTalk 6471-6506); the gossip path (`CreditGossipSelectObjective` 9821) runs only for a talk step
   without an npc id (4902-4916, 6508-6516); a `click` step needs a GameObject spawn (DoClick 11180; without one it falls to
   DoHint). None reaches a creature whose credit entry differs (222568 vs 224809), so the credit has to come from the world:
   a SmartAI event on the creature the bot walks to.
2. The start671 timer probe (not recorded) logged nothing, while SMART_EVENT_OOC_LOS logged `SMART_ACTION_PLAY_EMOTE ...
   target: <bot>` on both maps. SMART_EVENT_UPDATE (event_type 60) timers do tick on these creatures while a player is within
   grid activation range (Map.cpp:713; evidence set item872): the silent probe was a data error - SMART_EVENT_UPDATE_IC (event_type 0) runs only while the
   creature is engaged (SmartScript.cpp:3785, :3201), and a 0/0 repeat is forced NOT_REPEATABLE (SmartScriptMgr.cpp:389) and
   fires once, at spawn. The LOS event is what the data uses because it names the invoker to credit. A bot that walks to a
   guide point with no collision floor under it (the step's UiMap floor probe resolves z 0, BotGuideMgr.cpp:1485) stands at
   z 0.0, up to 11 yd under a creature at the real floor: the range is 3D and the line of sight crosses the floor, hence 16 yd and the z 0 twins.
3. Quest 79200 sequences its objectives by the `Order` column (223036, 223037, 225995, 223038), not StorageIndex: the Cognitive
   Scanner credits 225995 before 223038. Steps 4/5 (objective, no target) are skipped by DoHint because the quest is COMPLETE
   by then (`objective step's quest is not active`), no wait.
4. 83328 is accepted by class 3 only (`bot_condition` 1143644517 `class 3`), 79201 by every other class (142647803, negated);
   the guide's three interface `talk` rows name 83328 only. A non-hunter never holds 83328: its 79201 is credited by the same
   Interface scripts (they credit the invoker whatever quest it holds) while the bot walks the three points; the rows complete
   through their `objective_remaining` conditions.
5. Progress bar 462362 (Haranir): `IsQuestObjectiveProgressBarComplete` = sum(progress * ProgressBarWeight) >= 100. 13 of 245117
   (weight 8) = 104: the 10 spawned Pesky Sludgers alone complete it. The bot credits a sludger by interaction (faction 190 is
   not attackable: `bound step 6 (talk) interacted with 'Pesky Sludger'`, 13 lines), so no respawn is needed and no 246277 or
   248669 spawn. The `objective_remaining 90958 1` completion condition of guide step 3 reads quest objective 1 = the bar
   (Order 0, no storage) = Unknown, so that step cannot end on its own; it ends when the quest turns COMPLETE. The gear pile
   is therefore beside step 3's point (1249,862), not at step 4's (1258,804): a pile there leaves the bot waiting the 180 s
   budget at step 3 first.
6. Orweyna / 90959+ is untouched: the Haranir route stops at `giver 245879 not in range` after the 90958 turn-in.

## Acceptance
Runs on slice start671 (AutoLogin Min/Max 0, startchecks staggered 30 s); the quoted lines are in the hand-back.
Raw window: `RAW-WINDOWS.md`.

## Item 894: matrix with the quest column
Slice slice-i894, `bots` sha 2d1e2dfe8b, default 10 s poll. `cases.tsv` gained an 8th `quest` column (83328, 79201, 90958);
a case passes when that quest is rewarded. Run: `startcheck matrix slice-i894 docs/evidence/start671/cases.tsv`
(tool from root branch tooling/i894, c4c851f).

```
label                    result  secs  bot
earthen-hunter-79200-83328 PASS     103  Scifdwzwidq
earthen-warrior-79200-79201 PASS      92  Scifbviomyu
haranir-90958            PASS       1  Scigbkgtdlz
0 of 3 failed
```
`character_queststatus_rewarded` rows read back for 83328 (Scifdwzwidq), 79201 (Scifbviomyu), 90958 (Scigbkgtdlz).
The Haranir bot was rewarded by the start fast-forward (`rewarded 5/5 quest(s)`, Bots.log), hence 1 s.
