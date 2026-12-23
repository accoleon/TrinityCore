-- Brewmaster: Purifying Brew clears Stagger, Keg Smash / Blackout Kick grant Shuffle, Keg Smash / Tiger Palm reduce the Brew cooldowns

DELETE FROM `spell_script_names` WHERE `spell_id`=119582;
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((100780, 'spell_monk_tiger_palm'), (121253, 'spell_monk_keg_smash'), (205523, 'spell_monk_blackout_kick'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(100780, 'spell_monk_tiger_palm'),
(119582, 'spell_monk_purifying_brew'),
(121253, 'spell_monk_keg_smash'),
(205523, 'spell_monk_blackout_kick');
