# item 511 - package reward pick + ilvl report (slice-gear511)

## Done (committed, builds clean, binary banner aab9ac60fce7+)
- BotGearMgr.h/.cpp: `BotRewardPick` gained ItemId/ItemType/PackageId/Count. `PickBestQuestReward` builds a candidate list =
  RewardChoiceItem rows + (if QuestPackageID) `GetQuestPackageItems` rows passing `Player::CanSelectQuestPackageItem`, else
  `GetQuestPackageItemsFallback`; same ladder (upgrade > future upgrade > sell value > first).
- BotQuestMgr.cpp SendQuestReward: sends pick.ItemId; package pick logs
  `Bot 'X' picks reward package <pkg> for quest <id>: item <n> (<reason>)`; choice pick log unchanged.
  `FindRewardStorageFailure` also checks a package pick (package row's quantity) so the sell-and-retry path covers it.
- BotCommands.cpp: `.bots gear <name>` prints `equipped: <n> slot(s), avg ilvl x.x, lowest <slot> <ilvl> (<item>), bot level L`
  (avg = core `Player::GetAverageItemLevel`); `.bots gear all` = one line per bot sorted by level + band footer.

## Evidence (live in slice)
gear-one.txt / gear-all.txt in this dir. `.bots gear all` output:
  Trailbot L40 Warrior/Protection: avg ilvl 22.7, lowest head 34
  Furybot L43 Warrior/Fury: avg ilvl 24.4, lowest head 36
  Levelbot L52 Warrior/Fury: avg ilvl 29.3, lowest head 44
  band L40-49: mean avg ilvl 23.5 (2 bot(s)) / band L50-59: 29.3 (1)

## NOT proven: the staged turn-in (blocker)
Target: Trailbot (guid 6) quest 1258 (pkg 946, shields 57843/57844) ender creature 4794; Furybot quest 1456 (pkg 962) ender 5638.
Turn-in is a guide step (`DoTurnIn`), there is no GM turn-in command and `.quest` is Console::No. Tried:
1. logout, insert `character_queststatus` (status 1) row, set `character_bot_route` (guide_key Dustwallow Marsh, step 38/37/36),
   login, `.bots teleport <bot> creature 4794`. (An insert while the bot is still saving is overwritten: sleep 10 s after logout.)
   Result: `resumed guide route ... at step 36/340` then `skipped 1 already-satisfied step(s), now at 37/340`, `now at 39/340`:
   the TurnIn step is skipped (`IsStepSatisfied`, BotQuestMgr.cpp:4851: TurnIn satisfied when quest status NONE),
   i.e. the bot's quest log does not hold 1258 at that moment although the DB row is status 1. Earlier logins also showed
   `abandoned quest 1258 ... no step of the current route names it` (the AbandonUnwantedQuests sweep); I set
   `Bot.Questing.AbandonUnwantedQuests = 0` in the slice bots.conf (slice-only, not committed) and it still skipped.
2. Unresolved why status is NONE after login: suspect `step` in character_bot_route is a flat-step index not step_order
   (bot_guide_step id 27025 = rows-before 97; 340 steps vs 629 rows), or the quest load drops rows whose acceptTime/explored
   fail validation, or the bot logs in at its saved position and the sweep runs before the route resumes.
Not done: second (upgrade) quest, bags-full counterfactual, choice-quest pick line, before/after avg ilvl.

## Next
Read `Player::_LoadQuestStatus` + the login-time quest sweep and `ResumeRoute` to learn why 1258 is NONE, OR add nothing to
tooling and instead stage with a bot whose own route reaches a package turn-in naturally (levelbot-type, `bots goal` leveling).

---
# Run 2 (follow-up): `.bots sim turnin` staging

## Delivered
- `.bots sim turnin <bot> <questId>` (BotCommands.cpp HandleBotsSimTurnInCommand, in botsSimCommandTable) -> `BotQuestMgr::SimTurnIn`
  (BotQuestMgr.cpp, before ResolveStepQuest): AddQuestAndCheckCompletion if NONE, CompleteQuest, nearest ender (creature/GO) within
  60 yd (pulls the bot to it with Relocate - a walking bot leaves 5 yd before the command lands; lands a taxi flight with
  FinishTaxiFlight), then the real `SendQuestReward` (incl. sell-and-retry). No ender -> names the ender entries + nearest distance.
- Bugs staging exposed (fixed): (1) `DescribeRewardRejection` rejected every package pick as "not one of the quest's reward choices"
  (diagnostic only; the handler itself accepts it) - now replays the handler's package gates. (2) A quest reward never triggered the
  equip pass (only loot ticks did): `SendQuestReward` now calls `TryEquipUpgrades` after a rewarded quest.
- Gotchas: cross-map `.bots teleport` is async ("bot is not in the world" -> retry turnin after ~5 s); bots on a taxi flight refuse
  interaction (hence the FinishTaxiFlight).

## Proven (Bots.log, current + rotated: pick-lines-all.txt)
- Furybot quest 1456 -> `picks reward package 962 for quest 1456: item 55948 (upgrade)`, `rewarded (choice item 55948)`, item in bags (DB row 855505).
- Furybot quest 1467 -> `picks reward package 965 ... item 6793 (sells for 11 copper)`, rewarded.
- Levelbot quest 1258 -> `picks reward package 946 ... item 57843 (sells for 21 copper)`, rewarded, item in inventory (bag 0 slot 36);
  Levelbot quest 1467 -> item 6793 rewarded, in bag 43788 slot 0.
- Acceptance grep on the current Bots.log -> 2 (grep-count.txt), 4+ across rotated logs.
- `.bots gear all` after: Furybot 24.4 -> 26.4 (L43 -> L44, natural), Levelbot 29.3 -> 32.0, band footers in gear-all-after.txt
  (those moves are mostly natural levelling; the reward items themselves were not equipped, see below).
- `wow-sql-migration check`: verdict ok (no SQL).

## NOT proven
- Reward upgrade EQUIPPED: Furybot's 55948 (Finder's Battleaxe, TH_AXE) is evaluated "slot 16 (equipped 0.00), UPGRADE" but never
  equips (offhand slot, a two-hander: presumably CanEquipItem refuses without Titan's Grip). Likely an item-512-style gap in
  `TryEquipUpgrades` (evaluator says upgrade, core refuses, silently logged at DEBUG only). Needs an upgrade for a slot the bot can fill.
- Trailbot 1258: Trailbot was permanently on a taxi flight when tried (before the FinishTaxiFlight fix); not retried.
- bags-full counterfactual (`sold N surplus item(s)`): Levelbot's backpack had 16/16 but it owns an extra bag, so the reward fit. Needs
  the bot's extra bags filled (DB insert into item_instance/character_inventory after a logout, 10 s sleep) - not done.
- choice quest (`picks reward i of n`): not reached.
- Faction note: many package quests refuse by reaction (ender hostile to the bot's faction); pick ones with the ender `reaction >= 4`.

---
# Run 4: equip proof, 2H/Titan's Grip fix, bags-full, choice quest

## Root cause of "55948 UPGRADE but never equipped" (BotGearMgr.cpp)
Furybot (Fury, Titan's Grip) wields a 2H main hand (82716); the empty off hand (slot 16) is a legal slot for 2H/1H weapons under TG.
`TryEquipUpgrades::blockedBy2H` (item 512) blocked slot 16 whenever the main hand was INVTYPE_2HWEAPON, regardless of Titan's Grip,
while `GetTargetSlot` (evaluator, `.bots gear`) still said UPGRADE. All 10 weapons in the bags read "slot 16, UPGRADE" yet none equipped; no refusal line (silent `continue`).
Fixes: (1) `blockedBy2H` adds `&& !bot->CanTitanGrip()`; (2) `GetTargetSlot` now validates each candidate with `CanEquipItem(slot,dest,item,true)` for non-equipped items,
so the evaluator can never call UPGRADE a slot the core refuses; (3) the CanEquipItem refusal is TC_LOG_INFO with the slot.
Result: `Bot 'Furybot' equipped TH_MACE (item 36510) in slot 16: score 74.01 > 0.00` (DB: character_inventory bag 0 slot 16 -> 36510).
(36510 outscored 55948, 74.01 vs 68.45, so 55948 stays in bags and is no longer an UPGRADE.) `cannot equip` lines: 0.
## (a) quest-reward upgrade equipped
Trailbot quest 1258 (ender 4794): `picks reward package 946 ... item 57843`, `rewarded (choice item 57843)`, then
`Bot 'Trailbot' equipped SHIELD (item 57843) in slot 16: score 44.10 > 44.01`; DB bag 0 slot 16 = 57843. `.bots gear all`: Trailbot avg ilvl 22.7 -> 24.0
(before/after: /tmp-free summary in run4-lines.txt; band L40-49 mean 24.5 -> 25.2).
## (b) bags-full
Trailbot: logout, sleep 12, DB-insert 150 Linen Cloth (2589) over backpack + 4x Sunfire Silk Backpack (38 slots each), login.
Gotchas: the bot's 60 s SellSurplus sweep (BotAI.cpp:397) vendors the filler at login -> set slice-only `Bot.AutoSell.Interval = 0` in configs/bots.d/bots.conf
(NOT committed, outside the tree; Enabled stays 1 so the reward path still sells); item_instance needs `enchantments`/`bonusListIDs` = ''; recompute free slots (a reward lands in 0/37 meanwhile).
Lines: `Bot 'Trailbot' sold 149 surplus item(s) to make room for quest 1467's reward and asks again` then
`turn-in of quest 1467: rewarded (choice item 6793)`; DB bag 0 slot 37 = 6793.
## (c) choice quest
Most RewardChoiceItemID quests in the 1xxx range are *deprecated* (`disables` sourceType 1 -> Player::CanRewardQuest=false; 1457/1046/1044/1081/1144 all hit that).
I extended the `DescribeRewardRejection` message with the individual SatisfyQuest* gates (BotQuestMgr.cpp) to rule out the rest.
Working: quest 27445, ender 10299 (Acride, BRS map 229, reaction 4): `picks reward 2 of 4 for quest 27445: item 65934`, then
`turn-in of quest 27445: rewarded (choice item 65934)`; item in bag 43783 slot 4.
Query for a non-deprecated choice quest: quest_template RewardChoiceItemID2>0, QuestPackageID=0, ID not in disables(sourceType=1), ender faction 35.
## Left
Nothing blocking; integrate. `sql check` unaffected (no SQL).
