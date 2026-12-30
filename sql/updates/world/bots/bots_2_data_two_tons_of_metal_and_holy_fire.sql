-- Two Tons of Metal and Holy Fire (88700): the player clicks the Assault Warframe 247506 beside Turalyon, rides the Assault Warframe 240124 and
-- shoots the defenders of the ramparts from the air until the bar is full.
-- From the client data: the click's spell 1243463, the linked summon 1243465 -> 1243466, the seat and its credit 1243467, the client scene 3716
-- (its creatures, their places, the two shots with their radii, the credit of each kill) and the action bar 3390.
-- A player fights the scene's own creatures. A bot has no client: zone_voidstorm_two_tons_of_metal_and_holy_fire.cpp summons the same
-- creatures at the scene's points for it alone, so nobody shares them and each rider's bar fills by itself.
-- Estimates: the vehicle 9054 (a flying one with a single seat its rider controls), the flight speed, the direction the warframe faces, the set-down
-- beside it for a rider who leaves in the air, and the creatures' level.

UPDATE `creature_template` SET `faction`=35, `npcflag`=16777216 WHERE `entry`=247506;
UPDATE `creature_template` SET `faction`=35, `VehicleId`=9054, `ScriptName`='npc_voidstorm_assault_warframe' WHERE `entry`=240124;
UPDATE `creature_template` SET `faction`=14, `KillCredit1`=247673, `flags_extra`=64 WHERE `entry` IN (240548, 240857, 248423, 248431);
UPDATE `creature_template_difficulty` SET `ContentTuningID`=3321 WHERE `Entry` IN (240548, 240857, 248423, 248431);

DELETE FROM `creature` WHERE `guid`=99998750;
INSERT INTO `creature` (`guid`, `id`, `map`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99998750, 247506, 2771, 0, 1361.7, 214.1, -266.8, 5.2, 60, 0, 0);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=247506;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(247506, 1243463, 1, 0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=247506;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(18, 247506, 1243463, 0, 0, 47, 0, 88700, 8, 0, 0, 'Assault Warframe: spellclick with Two Tons of Metal and Holy Fire in progress');

-- Suiting Up, once cast, brings the warframe.
DELETE FROM `spell_linked_spell` WHERE `spell_trigger`=1243463;
INSERT INTO `spell_linked_spell` (`spell_trigger`, `spell_effect`, `type`, `comment`) VALUES
(1243463, 1243465, 0, 'Suiting Up - Summon Assault Warframe');

DELETE FROM `spell_target_position` WHERE `ID`=1243466;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`, `VerifiedBuild`) VALUES
(1243466, 0, 0, 2771, 1361.7, 214.1, -266.8, 5.2, 0);

-- The ride and its scene are not saved with the player.
DELETE FROM `spell_custom_attr` WHERE `entry` IN (1243313, 1243465);
INSERT INTO `spell_custom_attr` (`entry`, `attributes`) VALUES
(1243313, 16777216),
(1243465, 16777216);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1243733, 1243816, 1247922);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1243733, 'spell_voidstorm_light_dart'),
(1243816, 'spell_voidstorm_leave_warframe'),
(1247922, 'spell_voidstorm_purifying_blast');

UPDATE `scene_template` SET `ScriptName`='scene_voidstorm_bombing_run' WHERE `SceneId`=3716;
