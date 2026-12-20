-- Prowl 102547 (Incarnation: Avatar of Ashamane's in-combat Prowl): the Prowl spends 252071, which allows it once in combat.
DELETE FROM `spell_script_names` WHERE `spell_id` = 102547 AND `ScriptName` = 'spell_dru_incarnation_prowl';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(102547, 'spell_dru_incarnation_prowl');
