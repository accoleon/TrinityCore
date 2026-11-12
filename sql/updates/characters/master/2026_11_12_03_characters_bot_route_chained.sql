-- Roadmap item 912: the route cursor records how the bot entered its guide.
--
-- `chained` = 1 when the cursor's guide was entered through the previous guide's Zygor `next` chain or a step's
-- `|next` jump (BotQuestMgr's route-end transition, route history exit 'next_chain'); 0 when the guide was
-- selected (SelectRoute), staged or resumed from an older row. ResumeRouteCursor keeps a chained cursor on a
-- side guide (Chromie Time -> 'Intro & The Waking Shores (Story Only)', bot_guide_map kind side) across a
-- relog; selection still never picks a side guide on its own.
SET @haveChained := (SELECT COUNT(*) FROM `information_schema`.`COLUMNS`
  WHERE `TABLE_SCHEMA` = DATABASE() AND `TABLE_NAME` = 'character_bot_route' AND `COLUMN_NAME` = 'chained');
SET @stmt := IF(@haveChained = 0,
  'ALTER TABLE `character_bot_route` ADD COLUMN `chained` tinyint unsigned NOT NULL DEFAULT 0 AFTER `step_order`',
  'SELECT 1');
PREPARE botRouteChainedAlter FROM @stmt;
EXECUTE botRouteChainedAlter;
DEALLOCATE PREPARE botRouteChainedAlter;
