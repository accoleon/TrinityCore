-- Arms: Mortal Wounds 1261062 (Mortal Strike, Slam and Heroic Strike critical strikes inflict Deep Wounds 262115); Dreadnaught
-- 262150 (each target Overpower 7384 hits sends the seismic wave 315961, which strikes the other enemies in its line).
-- Tactical Edge 1261051 is read by spell_warr_colossus_smash.

DELETE FROM `spell_script_names` WHERE `spell_id` IN (315961, 1261062);
DELETE FROM `spell_script_names` WHERE `spell_id`=7384 AND `ScriptName`='spell_warr_dreadnaught';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(7384, 'spell_warr_dreadnaught'),
(315961, 'spell_warr_dreadnaught_damage'),
(1261062, 'spell_warr_mortal_wounds');
