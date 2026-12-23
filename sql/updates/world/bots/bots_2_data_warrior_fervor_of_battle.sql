-- Fervor of Battle 202316: a Cleave that hits 3 or more targets also Slams the primary target for 50 percent more damage.

DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((845, 'spell_warr_fervor_of_battle'), (1464, 'spell_warr_fervor_of_battle_slam'), (1269383, 'spell_warr_fervor_of_battle_slam'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(845, 'spell_warr_fervor_of_battle'),
(1464, 'spell_warr_fervor_of_battle_slam'),
(1269383, 'spell_warr_fervor_of_battle_slam');
