-- Roadmap item 916: a Zygor target line naming several `##ids` keeps them all. The guide compiler
-- (`compile_guides.py --npc-ids-column`) writes every id of such a line, comma-joined (creature ids for a
-- kill/talk row, gameobject ids for a click row); NULL for a single-id line (npc_id/gameobject_id only).
SET @c := (SELECT COUNT(*) FROM information_schema.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_guide_step' AND COLUMN_NAME = 'npc_ids');
SET @s := IF(@c = 0, 'ALTER TABLE `bot_guide_step` ADD COLUMN `npc_ids` TEXT NULL DEFAULT NULL', 'DO 0');
PREPARE stmt FROM @s;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
