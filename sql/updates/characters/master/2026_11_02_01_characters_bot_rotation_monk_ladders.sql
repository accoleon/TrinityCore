-- Roadmap item 855: native Windwalker ladder re-derived from the 12.1.5 priority (no Crackling Jade
-- Lightning, Combo Strikes guards, chi/energy gates); native Mistweaver loses its damage CJL rung.
-- Compiled from bot_rotations_dsl/native/{269_windwalker,270_mistweaver}.dsl by
-- tools/rotation-dsl/compile_dsl.py - edit the .dsl and recompile, never this file.
SET NAMES utf8mb4;

DELETE FROM `bot_rotation_strategies` WHERE `name` = 'native' AND `spec_id` = 269;
INSERT INTO `bot_rotation_strategies`
  (`name`, `spec_id`, `comment`, `threat_ceiling`, `threat_ceiling_aoe`, `hold_tank_swing`, `wait_for_attack_ms`, `out_of_melee_ladder`, `ladder`) VALUES
DELETE FROM `bot_rotation_strategies` WHERE `name` = 'native' AND `spec_id` = 270;
INSERT INTO `bot_rotation_strategies`
  (`name`, `spec_id`, `comment`, `threat_ceiling`, `threat_ceiling_aoe`, `hold_tank_swing`, `wait_for_attack_ms`, `out_of_melee_ladder`, `ladder`) VALUES
