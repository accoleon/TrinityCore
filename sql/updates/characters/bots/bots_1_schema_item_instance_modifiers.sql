SET @ddl := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'item_instance_modifiers' AND COLUMN_NAME = 'challengeMapID') = 0,
  'ALTER TABLE `item_instance_modifiers` ADD COLUMN `challengeMapID` int unsigned DEFAULT ''0'' AFTER `artifactKnowledgeLevel`', 'DO 0');
PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
SET @ddl := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'item_instance_modifiers' AND COLUMN_NAME = 'challengeKeystoneLevel') = 0,
  'ALTER TABLE `item_instance_modifiers` ADD COLUMN `challengeKeystoneLevel` int unsigned DEFAULT ''0'' AFTER `challengeMapID`', 'DO 0');
PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
SET @ddl := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'item_instance_modifiers' AND COLUMN_NAME = 'challengeAffix1') = 0,
  'ALTER TABLE `item_instance_modifiers` ADD COLUMN `challengeAffix1` int unsigned DEFAULT ''0'' AFTER `challengeKeystoneLevel`', 'DO 0');
PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
SET @ddl := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'item_instance_modifiers' AND COLUMN_NAME = 'challengeAffix2') = 0,
  'ALTER TABLE `item_instance_modifiers` ADD COLUMN `challengeAffix2` int unsigned DEFAULT ''0'' AFTER `challengeAffix1`', 'DO 0');
PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
SET @ddl := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'item_instance_modifiers' AND COLUMN_NAME = 'challengeAffix3') = 0,
  'ALTER TABLE `item_instance_modifiers` ADD COLUMN `challengeAffix3` int unsigned DEFAULT ''0'' AFTER `challengeAffix2`', 'DO 0');
PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
SET @ddl := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'item_instance_modifiers' AND COLUMN_NAME = 'challengeAffix4') = 0,
  'ALTER TABLE `item_instance_modifiers` ADD COLUMN `challengeAffix4` int unsigned DEFAULT ''0'' AFTER `challengeAffix3`', 'DO 0');
PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
SET @ddl := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'item_instance_modifiers' AND COLUMN_NAME = 'craftingQualityId') = 0,
  'ALTER TABLE `item_instance_modifiers` ADD COLUMN `craftingQualityId` int unsigned DEFAULT ''0'' AFTER `challengeAffix4`', 'DO 0');
PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
SET @ddl := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'item_instance_modifiers' AND COLUMN_NAME = 'craftingSkillLineAbilityId') = 0,
  'ALTER TABLE `item_instance_modifiers` ADD COLUMN `craftingSkillLineAbilityId` int unsigned DEFAULT ''0'' AFTER `craftingQualityId`', 'DO 0');
PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
SET @ddl := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'item_instance_modifiers' AND COLUMN_NAME = 'craftingDataId') = 0,
  'ALTER TABLE `item_instance_modifiers` ADD COLUMN `craftingDataId` int unsigned DEFAULT ''0'' AFTER `craftingSkillLineAbilityId`', 'DO 0');
PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
