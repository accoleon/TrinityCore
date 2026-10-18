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
