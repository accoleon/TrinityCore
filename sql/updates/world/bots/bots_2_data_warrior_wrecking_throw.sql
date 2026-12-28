-- Wrecking Throw 394354: its first damage effect strikes absorb shields only, by effect 2's percent more.

DELETE FROM `spell_script_names` WHERE `spell_id`=394354;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(394354, 'spell_warr_wrecking_throw');
