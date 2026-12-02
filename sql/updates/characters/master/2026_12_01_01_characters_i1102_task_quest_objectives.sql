-- Item 1102: the objective progress of an area task quest (bonus objective) a player left before completing it; the
-- next entry into the area re-adds the quest with this progress (scripts/World/areatrigger_scripts.cpp,
-- at_task_quest_area). One row per tracked objective; the rows of a quest are deleted when it is re-added.
CREATE TABLE IF NOT EXISTS `character_task_quest_objectives` (
  `guid` bigint unsigned NOT NULL DEFAULT '0' COMMENT 'Global Unique Identifier',
  `quest` int unsigned NOT NULL DEFAULT '0' COMMENT 'Quest Identifier',
  `objective` int unsigned NOT NULL DEFAULT '0' COMMENT 'quest_objectives.ID',
  `data` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`guid`,`quest`,`objective`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
