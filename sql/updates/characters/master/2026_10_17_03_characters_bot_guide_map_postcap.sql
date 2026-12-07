-- Player bots (item 486): the max-level kinds. `bot_guide_map.kind` grows the
-- max-level kinds (zone > daily/reputation/side/profession/petsmount/achievement/title);
-- `BotGuideMgr::SelectRoute` tries `zone` first and, for a max-level bot with no zone
-- guide left, one kind at a time in that order. Only `daily` and `side` have rows today.
--
-- IDEMPOTENT ON PURPOSE: `import-routes.sh` re-inserts the map rows, so this file is
-- re-run after it. The `daily` rows are deleted and re-derived from `bot_guide_step`
-- (one per `Daily Guides\...` guide; faction from the steps exactly as the bands file
-- does; band 1..120 because a max-level kind is only consulted at the cap; priority =
-- min_level*1000 + steps, Midnight +1000000 so it outranks older expansions).

SET @bot_guide_map_kind_alter := IF(
  (SELECT COLUMN_TYPE FROM information_schema.columns
    WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_guide_map' AND COLUMN_NAME = 'kind') LIKE '%daily%',
  'DO 0',
  'ALTER TABLE `bot_guide_map` MODIFY COLUMN `kind` ENUM(''zone'',''side'',''daily'',''reputation'',''profession'',''petsmount'',''achievement'',''title'') NOT NULL DEFAULT ''zone''');
PREPARE bot_guide_map_kind_stmt FROM @bot_guide_map_kind_alter;
EXECUTE bot_guide_map_kind_stmt;
DEALLOCATE PREPARE bot_guide_map_kind_stmt;

DELETE FROM `bot_guide_map` WHERE `guide` LIKE 'Daily Guides\\\\%';

INSERT INTO `bot_guide_map`
    (`race`, `class`, `faction`, `min_level`, `max_level`, `source`, `guide`, `kind`, `priority`, `enabled`)
SELECT 0, 0,
       CASE
           WHEN COUNT(DISTINCT CASE WHEN s.faction <> 'Both' THEN s.faction END) <> 1 THEN 0
           WHEN MIN(CASE WHEN s.faction <> 'Both' THEN s.faction END) = 'Alliance' THEN 1
           ELSE 2
       END,
       1, 120, s.source, s.guide, 'daily',
       COALESCE(MIN(s.level_min), 1) * 1000 + LEAST(COUNT(*), 999)
           + IF(s.guide LIKE 'Daily Guides\\\\Midnight%', 1000000, 0),
       1
  FROM `bot_guide_step` s
 WHERE s.guide LIKE 'Daily Guides\\\\%'
 GROUP BY s.source, s.guide;
