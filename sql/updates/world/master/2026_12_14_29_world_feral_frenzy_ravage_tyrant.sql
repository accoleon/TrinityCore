-- Feral: Feral Frenzy 274837's periodic aura strikes its target with 274838; Ravage 441583 (Druid of the Claw) turns the next
-- Ferocious Bite into Ravage 441591, which spends the override and scales with the energy it consumes as Ferocious Bite does.
-- Demonology: Burning Cleave 1264093 deals its spell power coefficient from the Demonic Tyrant's spell power (no script).
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_dru_feral_frenzy','spell_dru_ravage','spell_dru_ravage_consume');
DELETE FROM `spell_script_names` WHERE `spell_id` = 441591 AND `ScriptName` = 'spell_dru_ferocious_bite';
DELETE FROM `spell_script_names` WHERE `spell_id` = 1264093 AND `ScriptName` = 'spell_warl_burning_cleave';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(274837,'spell_dru_feral_frenzy'),
(441583,'spell_dru_ravage'),
(441591,'spell_dru_ferocious_bite'),
(441591,'spell_dru_ravage_consume');
