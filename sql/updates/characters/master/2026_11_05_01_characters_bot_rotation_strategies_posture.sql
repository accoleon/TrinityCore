-- The strategy row's combat posture: 'melee' or 'ranged', NULL = the engine's class/spec posture.
ALTER TABLE `bot_rotation_strategies` ADD COLUMN `posture` VARCHAR(8) NULL DEFAULT NULL AFTER `out_of_melee_ladder`;
