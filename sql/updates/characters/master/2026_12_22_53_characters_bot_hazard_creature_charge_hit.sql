-- bot_hazard_creature_charge.hit_spell_id: what the player a charging creature stops on takes. The party's charge plan reads the
-- hit's size on each member from it, and the projections count the hits the plan gives a member.
SET @c := (SELECT COUNT(*) FROM information_schema.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_hazard_creature_charge' AND COLUMN_NAME = 'hit_spell_id');
SET @s := IF(@c = 0, 'ALTER TABLE `bot_hazard_creature_charge` ADD COLUMN `hit_spell_id` INT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''the hit on the player it stops on (0: not known)'' AFTER `prepare_power_pct`', 'DO 0');
PREPARE st FROM @s;
EXECUTE st;
DEALLOCATE PREPARE st;

-- Echo of Nalorakk: Echoing Fury.
UPDATE `bot_hazard_creature_charge` SET `hit_spell_id`=1243408 WHERE `entry`=247301;
