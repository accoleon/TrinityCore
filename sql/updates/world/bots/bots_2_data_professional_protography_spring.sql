-- Professional Protography (66527), The Waking Shores: jump on the Vertical Enhancement Apparatus (credit 193865
-- "[DNT] Kill Credit: Used Trampoline", an optional objective) to reach the pillar top, then photograph the Slumbering
-- Proto-Dragon 193868 with Wulferd's camera (Catalog 372815, see 2026_12_04_14_world_wulferd_camera_catalog.sql) for
-- credit 193863 "[DNT] Kill Credit: Camera Credit Big Dragon". The dragon then knocks the photographer off the pillar.
-- The camera spot credits 193886-193888 are optional and hidden objectives; nothing here gives them.
-- gameobject -> the spring 376894 and its stabilizer 379038, positions and rotations from the LoreWalker TDB.
-- areatrigger -> a serverside sphere (radius 4, inferred) on the spring, scripted by
-- at_waking_shores_vertical_enhancement_apparatus: a player on 66527 gets 193865 and is jumped
-- to the pillar top.
-- smart_scripts -> inferred from the quest text and the guide: the dragon stays passive (asleep); Catalog on it
-- credits 193863 to the photographer.
-- spell_script_names-> spell_wulferd_camera_catalog: Catalog on the dragon knocks the photographer off the pillar with
-- Knockback Big [DNT] 372792's speeds (inferred from the quest text and the guide).
-- conditions -> Catalog's cone also accepts the dragon.

DELETE FROM `areatrigger` WHERE `SpawnId`=99444401;
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `ScriptName`, `Comment`) VALUES
(99444401, 99444401, 1, 2444, 936.255, 1548.1, 45.3, 0, 'at_waking_shores_vertical_enhancement_apparatus', 'Vertical Enhancement Apparatus - launch to the pillar top, credit 193865 (66527)');

DELETE FROM `areatrigger_create_properties` WHERE `Id`=99444401;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`) VALUES
(99444401, 1, 99444401, 1, 4, 4);

DELETE FROM `areatrigger_template` WHERE `Id`=99444401;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`) VALUES
(99444401, 1, 1);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=372815 AND `SourceId`=0 AND `ElseGroup`=5 AND `ConditionTypeOrReference`=31 AND `ConditionTarget`=0 AND `ConditionValue1`=3 AND `ConditionValue2`=193868 AND `ConditionValue3`=0 AND `ConditionStringValue1`='';
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(13, 1, 372815, 0, 5, 31, 0, 3, 193868, 0, '', 'Catalog - target Slumbering Proto-Dragon');

UPDATE `creature_template` SET `faction`=16, `AIName`='SmartAI' WHERE `entry`=193868;

DELETE FROM `gameobject` WHERE `guid` IN (99444401, 99444402);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99444401, 376894, 2444, 13644, 13733, 936.255, 1548.1, 45.2996, 1.69246, 0.0865135, 0.0977364, 0.742382, 0.657139, 7200, 255, 1),
(99444402, 379038, 2444, 13644, 13733, 936.521, 1548.38, 45.1986, 6.00893, 0, 0, -0.136698, 0.990613, 7200, 255, 1);

DELETE FROM `smart_scripts` WHERE `entryorguid`=193868 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(193868, 0, 0, 0, 63, 0, 8, 0, 1, 'Slumbering Proto-Dragon - On Just Created - Set Reactstate Passive'),
(193868, 0, 1, 0, 25, 0, 8, 0, 1, 'Slumbering Proto-Dragon - On Reset - Set Reactstate Passive'),
(193868, 0, 2, 0, 8, 372815, 33, 193863, 7, 'Slumbering Proto-Dragon - On Spellhit Catalog - Quest Credit Camera Credit Big Dragon [DNT] to Invoker');

DELETE FROM `spell_script_names` WHERE `spell_id`=372815;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(372815, 'spell_wulferd_camera_catalog');
