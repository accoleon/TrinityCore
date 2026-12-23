-- Balance Eclipse: Solar Eclipse 1233346 / Lunar Eclipse 1233272 enter 48517 / 48518; Starfire turns the button to Lunar (1233353), Wrath back

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1233272, 1233346);
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_dru_eclipse_mode' AND `spell_id` IN (190984, 194153);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(190984, 'spell_dru_eclipse_mode'),
(194153, 'spell_dru_eclipse_mode'),
(1233272, 'spell_dru_eclipse_activate'),
(1233346, 'spell_dru_eclipse_activate');
