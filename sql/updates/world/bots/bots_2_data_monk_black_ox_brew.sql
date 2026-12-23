-- Brewmaster: Black Ox Brew refills Purifying Brew and grants a Celestial Brew / Celestial Infusion charge

DELETE FROM `spell_script_names` WHERE `spell_id`=115399;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(115399, 'spell_monk_black_ox_brew');
