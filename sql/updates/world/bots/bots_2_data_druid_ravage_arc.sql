-- Ravage 441591: EFFECT_2's arc strikes the other enemies in front of the druid; spell_dru_ravage_arc drops the primary
-- target from the cone, which EFFECT_0 already strikes.

DELETE FROM `spell_script_names` WHERE `spell_id`=441591 AND `ScriptName`='spell_dru_ravage_arc';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(441591, 'spell_dru_ravage_arc');
