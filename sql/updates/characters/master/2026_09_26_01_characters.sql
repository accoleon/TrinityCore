--
-- Player bots (local/out-of-tree): the triage ledger carries its problem *kind*,
-- and the reward path's new reason key is documented here.
--
-- `bot_problematic_quests` (2026_09_25_03_characters.sql) is the quest-defect
-- ledger today, but roadmap item 49 records a dungeon's stuck-bot defect through
-- the same table, so a row has to say which kind of defect it is. The column is
-- additive and defaults to 'quest', which is the only kind anything writes as of
-- this update (`BotMgr::RecordQuestProblem`'s `problemType` argument):
--
--   quest     a quest the server cannot run for a bot (every existing row)
--   dungeon   (item 49, no writer yet) a dungeon / instance defect
--   rotation  (planned) a rotation defect
--
-- The ALTER is guarded so the file is safe to *re-apply*: the auto-updater
-- re-applies any update whose content hash changed, and a bare ADD COLUMN then
-- fails with "Duplicate column name" and takes the whole worldserver down with it.
--
-- Deliberately *not* changed here: the primary key stays (quest_id, reason, race,
-- class), so two kinds that share a numeric id cannot coexist in one row. Extending
-- the key (and renaming the table, which is no longer quest-only) is the next
-- mechanical step, and it has to move the in-memory key (`BotMgr::MakeProblemKey`)
-- with it. Until then the readers keep their current SELECTs - `CHAR_SEL_BOT_PROBLEMS`
-- mirrors the primary key, and `.bots problems` output is unchanged - so the column
-- is a writer-side field whose SQL readers can select on their own terms, e.g.
--
--   SELECT quest_id, reason, problem_type, occurrences, last_seen
--     FROM bot_problematic_quests WHERE fixed = 0 ORDER BY problem_type, occurrences DESC;
--
-- ===========================================================================
-- The reward path's reason key (2026-09-26)
-- ===========================================================================
--
--   reward_rejected   A quest the bot has COMPLETE whose reward the core refused to
--                     hand over: `SendQuestReward` drives the same
--                     `CMSG_QUEST_GIVER_CHOOSE_REWARD` path a client does
--                     (`HandleQuestgiverChooseRewardOpcode`) and the handler's
--                     refusals are silent `return`s, so before this key a refused
--                     reward left no trace anywhere - quest 35 "Further Concerns"
--                     sat COMPLETE and un-rewarded on five characters whose only
--                     diagnostic was a `CanRewardQuest=true` line.
--
--                     The `detail` names the gate that stopped it
--                     (`BotQuestMgr.cpp`'s `DescribeRewardRejection` walks the
--                     handler's gates in its order and calls the core's own
--                     predicates): a reward source guid the core cannot resolve any
--                     more, a source that does not have the quest involved (no
--                     `creature_questender` / `gameobject_questender` row for it -
--                     the detail also says when that source is the quest's *starter*,
--                     i.e. the controller picked the wrong NPC), a source the bot may
--                     not interact with (the detail lists `CanInteractWithQuestGiver`'s
--                     own conditions, distance/alive/combat/npcflag/reaction), the
--                     quest's status, or `CanRewardQuest`.
--
--                     If a row ever names an *auto-pushed* quest, mark it fixed
--                     instead of triaging the quest - the core pushes those at login
--                     and no guide runs them:
--                       UPDATE bot_problematic_quests SET fixed = 1 WHERE quest_id = 55660;
--                     The writer refuses them since this update (`Quest::IsAutoPush()`
--                     guard in `BotMgr::RecordQuestProblem`), so this is only for rows
--                     written before it (none as of 2026-09-26: quest 55660 "Time
--                     Trials" has 0 ledger rows and 0 guide steps).
--
SET @haveProblemType := (SELECT COUNT(*) FROM `information_schema`.`COLUMNS`
  WHERE `TABLE_SCHEMA` = DATABASE() AND `TABLE_NAME` = 'bot_problematic_quests' AND `COLUMN_NAME` = 'problem_type');
SET @stmt := IF(@haveProblemType = 0,
  'ALTER TABLE `bot_problematic_quests` ADD COLUMN `problem_type` VARCHAR(16) NOT NULL DEFAULT ''quest'' AFTER `reason`',
  'SELECT 1');
PREPARE problemTypeAlter FROM @stmt;
EXECUTE problemTypeAlter;
DEALLOCATE PREPARE problemTypeAlter;
