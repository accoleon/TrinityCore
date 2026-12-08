-- `item_instance_modifiers` gains the crafted item modifiers (crafting quality, crafting SkillLineAbility, CraftingData),
-- so a crafted item keeps its quality across a save and a relog.
-- Idempotent: each column is added only when missing.

SET @c := (SELECT COUNT(*) FROM information_schema.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'item_instance_modifiers' AND COLUMN_NAME = 'craftingQualityId');
SET @s := IF(@c = 0, 'ALTER TABLE `item_instance_modifiers` ADD COLUMN `craftingQualityId` int unsigned DEFAULT ''0'' AFTER `challengeAffix4`', 'DO 0');
PREPARE stmt FROM @s;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM information_schema.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'item_instance_modifiers' AND COLUMN_NAME = 'craftingSkillLineAbilityId');
SET @s := IF(@c = 0, 'ALTER TABLE `item_instance_modifiers` ADD COLUMN `craftingSkillLineAbilityId` int unsigned DEFAULT ''0'' AFTER `craftingQualityId`', 'DO 0');
PREPARE stmt FROM @s;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;

SET @c := (SELECT COUNT(*) FROM information_schema.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'item_instance_modifiers' AND COLUMN_NAME = 'craftingDataId');
SET @s := IF(@c = 0, 'ALTER TABLE `item_instance_modifiers` ADD COLUMN `craftingDataId` int unsigned DEFAULT ''0'' AFTER `craftingSkillLineAbilityId`', 'DO 0');
PREPARE stmt FROM @s;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
