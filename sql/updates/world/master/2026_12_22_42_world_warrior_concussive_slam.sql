-- Warrior Arms 12.1 Class Set 2pc 1296643: Slam 1464 deals Concussive Slam 1300660 to the other enemies around its target;
-- Heroic Strike 1269383 sends none.
DELETE FROM `spell_script_names` WHERE `spell_id`=1269383 AND `ScriptName`='spell_warr_arms_12_1_class_set_2pc_slam';
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_warr_arms_12_1_class_set_2pc_concussive_slam';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1300660, 'spell_warr_arms_12_1_class_set_2pc_concussive_slam');
