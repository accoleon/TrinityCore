-- Putrefy 1247378 summons a Lesser Ghoul that strikes (1277016) and explodes (390220); with Lord of the Dead 1256813 each
-- putrefied ghoul raises a Magus of the Dead 163366, and three of them become a Lord of the Dead 264321.
-- Implosion 196278: the destination line-of-sight check measures a destination a unit stands on with the unit-to-unit
-- check (Spell::IsDestAtUnitWithinLOS), so the explosion no longer needs a line-of-sight exemption.

UPDATE `creature_template` SET `faction`=35, `ScriptName`='npc_dk_magus_of_the_dead' WHERE `entry` IN (163366, 264321);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (317791, 317792, 1247378, 1292107, 1297055, 1297086, 1297091);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(317791, 'spell_dk_magus_of_the_dead_bolt'),
(317792, 'spell_dk_magus_of_the_dead_bolt'),
(1247378, 'spell_dk_putrefy'),
(1292107, 'spell_dk_magus_of_the_dead_bolt'),
(1297055, 'spell_dk_magus_of_the_dead_bolt'),
(1297086, 'spell_dk_magus_of_the_dead_bolt'),
(1297091, 'spell_dk_magus_withering_grasp');
