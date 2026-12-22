-- Bring Me Another 1265129: "Drinking a Brew has a 20% chance to leave you with an Empty Barrel". The client data procs it on every
-- successful cast; the script keeps the Brews.
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_monk_bring_me_another_barrel';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1265129,'spell_monk_bring_me_another_barrel');
