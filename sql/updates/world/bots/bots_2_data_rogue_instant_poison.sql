-- Instant Poison 315584 comes from strikes, not from their copies and shares (Nimble Flurry 459497, Shadowed Finishers).

DELETE FROM `spell_script_names` WHERE `spell_id`=315584 AND `ScriptName`='spell_rog_instant_poison';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(315584, 'spell_rog_instant_poison');
