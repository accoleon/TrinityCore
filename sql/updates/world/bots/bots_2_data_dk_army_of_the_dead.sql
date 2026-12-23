-- Army of the Dead 42650: with Forbidden Knowledge 1242158 known, the cast applies the Forbidden Knowledge window 1242223 (Death Coil -> Necrotic Coil,
-- Epidemic -> Graveyard).

DELETE FROM `spell_script_names` WHERE `spell_id`=42650 AND `ScriptName`='spell_dk_army_of_the_dead';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(42650, 'spell_dk_army_of_the_dead');
