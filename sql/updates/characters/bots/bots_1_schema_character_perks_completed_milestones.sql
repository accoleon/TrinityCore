CREATE TABLE IF NOT EXISTS `character_perks_completed_milestones` (
  `guid` bigint unsigned NOT NULL COMMENT 'Character GUID',
  `activity_id` int NOT NULL COMMENT 'PerksActivity ID (from rotation-specific XInterval)',
  `completed_time` int unsigned NOT NULL COMMENT 'Unix timestamp when completed',
  PRIMARY KEY (`guid`,`activity_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci COMMENT='Perks Program completed threshold milestone activities per player';
