-- Brewmaster: Purifying Brew clears Stagger, Keg Smash / Blackout Kick grant Shuffle, Keg Smash / Tiger Palm reduce the Brew cooldowns
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_monk_purifying_brew','spell_monk_keg_smash','spell_monk_blackout_kick','spell_monk_tiger_palm');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(119582,'spell_monk_purifying_brew'),
(121253,'spell_monk_keg_smash'),
(205523,'spell_monk_blackout_kick'),
(100780,'spell_monk_tiger_palm');
