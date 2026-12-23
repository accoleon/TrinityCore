-- Lesser Ghoul 237409: attacks its owner's target and casts Claw 199373 on Energy.
-- Claw 47468 (Risen Ghoul autocast): strikes with Claw 91776 or, during Dark Transformation, Sweeping Claws 91778.

UPDATE `creature_template` SET `faction`=35, `ScriptName`='npc_dk_lesser_ghoul' WHERE `entry`=237409;

DELETE FROM `spell_script_names` WHERE `spell_id`=47468;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(47468, 'spell_dk_ghoul_claw');
