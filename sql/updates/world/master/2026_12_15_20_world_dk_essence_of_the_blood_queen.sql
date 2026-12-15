-- Essence of the Blood Queen 433925: effect 0 haste is in tenths of a percent per stack
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_dk_essence_of_the_blood_queen';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(433925, 'spell_dk_essence_of_the_blood_queen');
