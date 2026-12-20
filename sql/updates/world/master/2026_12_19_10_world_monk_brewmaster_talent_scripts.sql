-- Brewmaster: Dragonfire Brew's extra breaths on Breath of Fire, Celestial Infusion's share-of-hit absorb
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_monk_breath_of_fire_dragonfire_brew','spell_monk_celestial_infusion');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(115181,'spell_monk_breath_of_fire_dragonfire_brew'),
(1241059,'spell_monk_celestial_infusion');
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_monk_vital_flame','spell_monk_celestial_fortune');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1262659,'spell_monk_vital_flame'),
(216519,'spell_monk_celestial_fortune');
