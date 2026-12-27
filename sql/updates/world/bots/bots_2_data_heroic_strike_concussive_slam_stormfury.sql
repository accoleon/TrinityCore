-- Warrior Arms 12.1 Class Set 2pc 1296643: Heroic Strike 1269383, the upgraded Slam, deals Concussive Slam 1300660 as well.
-- Stormfury 269005 of the Primal Storm Elemental: each strike of the channel is stronger than the one before.

DELETE FROM `spell_script_names` WHERE `spell_id`=269005 AND `ScriptName`='spell_sha_stormfury_damage';
DELETE FROM `spell_script_names` WHERE `spell_id`=1269383 AND `ScriptName`='spell_warr_arms_12_1_class_set_2pc_slam';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(269005, 'spell_sha_stormfury_damage'),
(1269383, 'spell_warr_arms_12_1_class_set_2pc_slam');
