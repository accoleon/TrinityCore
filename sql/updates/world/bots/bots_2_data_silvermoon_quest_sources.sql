-- Silvermoon City and its surroundings: what credits the objectives of Fishy Dis-pondencies (92869), Scoot Along Now (92870), Murder Row: Loose
-- Lips (90818), Murder Row: Acting the Part (90819), Murder Row: Harbored Secrets (90821), Stir the Nest (89202), Rats Can Bite (89207),
-- A Test of Blood (91291) and Clothes Make the Man (91389).
-- Places: quest_poi_points and the guides' points; heights from the navmesh and the floors. Gossip options: the guides' ids and texts.
-- 90818: eavesdropping is a button spell of the client, so coming to one of the three conversations is enough; each counts once.
-- 89202: a Row Rat walks off once it is questioned. 91291: the bout ends at a quarter of the trainer's health.
-- Estimates: the number and places of the fish and the Row Rats, every health and damage value, the reach of the come-near credits and every
-- respawn time.

UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=255787;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=256394;
UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128 WHERE `entry`=252443;
UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128 WHERE `entry`=245082;
UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128 WHERE `entry`=245288;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=241425;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=260519;
UPDATE `creature_template` SET `faction`=14 WHERE `entry` IN (241483);
UPDATE `creature_template_difficulty` SET `ContentTuningID`=3085, `HealthModifier`=3, `DamageModifier`=1 WHERE `Entry` IN (241483);
UPDATE `creature_template_difficulty` SET `ContentTuningID`=3085, `HealthModifier`=3, `DamageModifier`=1 WHERE `Entry` IN (247085);
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=247085;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (241425, 245082, 245288, 247085, 252177, 252443, 255787, 256394, 260519);

DELETE FROM `creature` WHERE `guid` BETWEEN 99997000 AND 99997199;
INSERT INTO `creature` (`guid`, `id`, `map`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99997000, 255787, 0, 0, 8612.6, -4616.8, 19.1, 0.0, 20, 0, 0),
(99997001, 255787, 0, 0, 8618, -4607, 19.1, 0.9, 20, 0, 0),
(99997002, 255787, 0, 0, 8622, -4603, 19.1, 1.8, 20, 0, 0),
(99997003, 255787, 0, 0, 8629, -4599, 19.1, 2.7, 20, 0, 0),
(99997004, 255787, 0, 0, 8657, -4598, 19.1, 3.6, 20, 0, 0),
(99997005, 255787, 0, 0, 8665, -4601, 19.1, 4.5, 20, 0, 0),
(99997006, 255787, 0, 0, 8672, -4608, 19.1, 5.4, 20, 0, 0),
(99997007, 255787, 0, 0, 8670, -4625, 19.1, 0.02, 20, 0, 0),
(99997008, 255787, 0, 0, 8663, -4632, 19.1, 0.92, 20, 0, 0),
(99997009, 255787, 0, 0, 8657, -4635, 19.1, 1.82, 20, 0, 0),
(99997010, 255787, 0, 0, 8630, -4634, 19.1, 2.72, 20, 0, 0),
(99997011, 255787, 0, 0, 8620, -4627, 19.1, 3.62, 20, 0, 0),
(99997012, 255787, 0, 0, 8615, -4621, 19.1, 4.52, 20, 0, 0),
(99997013, 255787, 0, 0, 8625, -4631, 19.1, 5.42, 20, 0, 0),
(99997014, 256394, 0, 0, 8616.7, -4517.7, 18.82, 1.6, 30, 2, 1),
(99997015, 252443, 0, 0, 8759.9, -4915, 7.51, 0, 60, 0, 0),
(99997016, 245082, 0, 0, 8799.2, -4955.5, 11.61, 0, 60, 0, 0),
(99997017, 245288, 0, 0, 9286.5, -4239.3, 4.69, 0, 60, 0, 0),
(99997018, 260519, 0, 0, 8581.2, -4868.8, 18.71, 0.0, 20, 0, 0),
(99997019, 241425, 0, 0, 8595, -4895, 18.71, 1.1, 20, 0, 0),
(99997020, 260519, 0, 0, 8600, -4870, 18.71, 2.2, 20, 0, 0),
(99997021, 241425, 0, 0, 8615, -4890, 18.71, 3.3, 20, 0, 0),
(99997022, 260519, 0, 0, 8620, -4870, 18.71, 4.4, 20, 0, 0),
(99997023, 241425, 0, 0, 8640, -4890, 18.71, 5.5, 20, 0, 0),
(99997024, 260519, 0, 0, 8610, -4840, 18.71, 0.32, 20, 0, 0),
(99997025, 241425, 0, 0, 8630, -4850, 18.71, 1.42, 20, 0, 0),
(99997026, 260519, 0, 0, 8640, -4840, 18.71, 2.52, 20, 0, 0),
(99997027, 241425, 0, 0, 8644, -4822.5, 18.71, 3.62, 20, 0, 0),
(99997028, 260519, 0, 0, 8638, -4823, 18.71, 4.72, 20, 0, 0),
(99997029, 241425, 0, 0, 8670, -4785, 18.71, 5.82, 20, 0, 0),
(99997030, 260519, 0, 0, 8685, -4780, 18.71, 0.64, 20, 0, 0),
(99997031, 241425, 0, 0, 8660, -4775, 18.71, 1.74, 20, 0, 0),
(99997032, 260519, 0, 0, 8696.2, -4750.9, 18.71, 2.84, 20, 0, 0),
(99997033, 241425, 0, 0, 8690, -4765, 18.71, 3.94, 20, 0, 0),
(99997034, 241483, 0, 0, 9151.4, -4852.2, -7.81, 1.6, 30, 0, 0),
(99997035, 247085, 0, 0, 9240.6, -3945, 197.16, 0, 15, 0, 0),
(99997036, 247085, 0, 0, 9238, -3950, 197.25, 0, 15, 0, 0),
(99997037, 252177, 0, 0, 8011, -4106, 42.55, 2.3, 60, 0, 0);

DELETE FROM `areatrigger` WHERE `SpawnId` BETWEEN 99997000 AND 99997004;
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `ScriptName`, `Comment`) VALUES
(99997000, 99997000, 1, 0, 8584.5, -4808, 18.71, 0, 1, 'SmartAreaTriggerAI', 'The nobles talking'),
(99997001, 99997001, 1, 0, 8638.7, -4802.5, 18.71, 0, 1, 'SmartAreaTriggerAI', 'The students talking'),
(99997002, 99997002, 1, 0, 8701.6, -4774, 18.71, 0, 1, 'SmartAreaTriggerAI', 'The destitutes talking'),
(99997003, 99997000, 1, 0, 8584.5, -4808, 72.3, 0, 1, 'SmartAreaTriggerAI', 'The nobles talking, the floor above'),
(99997004, 99997002, 1, 0, 8701.6, -4774, 72.4, 0, 1, 'SmartAreaTriggerAI', 'The destitutes talking, the floor above');

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (99997000, 99997001, 99997002) AND `IsCustom`=1;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`) VALUES
(99997000, 1, 99997000, 1, 14, 14),
(99997001, 1, 99997001, 1, 14, 14),
(99997002, 1, 99997002, 1, 14, 14);

DELETE FROM `areatrigger_template` WHERE `Id` IN (99997000, 99997001, 99997002) AND `IsCustom`=1;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(99997000, 1),
(99997001, 1),
(99997002, 1);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (241425, 260519, 247085);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(241425, 10241425, 0),
(260519, 10241425, 0),
(247085, 10247085, 0);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (10241425, 10247085);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(10241425, 16777215, 0),
(10247085, 16777215, 0);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (10241425, 10247085);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`, `ActionMenuID`) VALUES
(10241425, 132989, 0, 'I''m looking for Jaeth. Do you know where he is?', 1, 0),
(10247085, 134482, 0, '<I am ready to fight.>', 1, 0);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (255787, 256394, 252443, 245082, 245288, 241425, 260519, 247085, 252177);
DELETE FROM `smart_scripts` WHERE `source_type`=12 AND `entryorguid` IN (99997000, 99997001, 99997002);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(255787, 0, 0, 1, 64, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Displaced Sunwhisker - Clicked - Close Gossip'),
(255787, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 255787, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Displaced Sunwhisker - Clicked - Quest Credit'),
(255787, 0, 2, 0, 61, 0, 0, 0, 0, 0, 0, 41, 500, 20, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Displaced Sunwhisker - Clicked - Despawn'),
(256394, 0, 0, 1, 64, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Lil'' Scoots - Clicked - Close Gossip'),
(256394, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 33, 256394, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Lil'' Scoots - Clicked - Quest Credit'),
(252443, 0, 0, 0, 60, 0, 0, 1000, 1000, 1000, 1000, 33, 252443, 0, 0, 0, 0, 0, 18, 12, 0, 0, 0, 0, 'Den of Indulgence - Every 1 s, players within 12 yd - Quest Credit'),
(245082, 0, 0, 0, 60, 0, 0, 1000, 1000, 1000, 1000, 33, 245082, 0, 0, 0, 0, 0, 18, 12, 0, 0, 0, 0, 'Vira''s den - Every 1 s, players within 12 yd - Quest Credit'),
(245288, 0, 0, 0, 60, 0, 0, 1000, 1000, 1000, 1000, 33, 245288, 0, 0, 0, 0, 0, 18, 12, 0, 0, 0, 0, 'The harbor - Every 1 s, players within 12 yd - Quest Credit'),
(241425, 0, 0, 1, 62, 0, 10241425, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Row Rat - Option selected - Close Gossip'),
(241425, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 242130, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Row Rat - Option selected - Quest Credit'),
(241425, 0, 2, 0, 61, 0, 0, 0, 0, 0, 0, 41, 2000, 20, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Row Rat - Option selected - Walks off'),
(260519, 0, 0, 1, 62, 0, 10241425, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Row Rat - Option selected - Close Gossip'),
(260519, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 242130, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Row Rat - Option selected - Quest Credit'),
(260519, 0, 2, 0, 61, 0, 0, 0, 0, 0, 0, 41, 2000, 20, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Row Rat - Option selected - Walks off'),
(247085, 0, 0, 1, 62, 0, 10247085, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Jesthenis Sunstriker - Option selected - Close Gossip'),
(247085, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 83, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Jesthenis Sunstriker - Option selected - No gossip in the fight'),
(247085, 0, 2, 3, 61, 0, 0, 0, 0, 0, 0, 2, 14, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Jesthenis Sunstriker - Option selected - Turn hostile'),
(247085, 0, 3, 0, 61, 0, 0, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Jesthenis Sunstriker - Option selected - Attack the player'),
(247085, 0, 4, 5, 25, 0, 0, 0, 0, 0, 0, 2, 35, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Jesthenis Sunstriker - On reset - Friendly'),
(247085, 0, 5, 0, 61, 0, 0, 0, 0, 0, 0, 81, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Jesthenis Sunstriker - On reset - Gossip'),
(247085, 0, 6, 7, 2, 1, 0, 25, 0, 0, 0, 33, 245200, 0, 0, 0, 0, 0, 27, 0, 0, 0, 0, 0, 'Jesthenis Sunstriker - Under 25% health - Quest Credit'),
(247085, 0, 7, 0, 61, 0, 0, 0, 0, 0, 0, 41, 100, 15, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Jesthenis Sunstriker - Under 25% health - The bout is over'),
(252177, 0, 0, 0, 60, 0, 0, 1000, 1000, 1000, 1000, 33, 252177, 0, 0, 0, 0, 0, 18, 12, 0, 0, 0, 0, 'Gaari - Every 1 s, players within 12 yd - Quest Credit'),
(99997000, 12, 0, 1, 46, 0, 0, 0, 0, 0, 0, 33, 245000, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'The nobles talking - A player comes near - Quest Credit'),
(99997000, 12, 1, 0, 61, 0, 0, 0, 0, 0, 0, 33, 244997, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'The nobles talking - A player comes near - This conversation is heard'),
(99997001, 12, 0, 1, 46, 0, 0, 0, 0, 0, 0, 33, 245000, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'The students talking - A player comes near - Quest Credit'),
(99997001, 12, 1, 0, 61, 0, 0, 0, 0, 0, 0, 33, 244998, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'The students talking - A player comes near - This conversation is heard'),
(99997002, 12, 0, 1, 46, 0, 0, 0, 0, 0, 0, 33, 245000, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'The destitutes talking - A player comes near - Quest Credit'),
(99997002, 12, 1, 0, 61, 0, 0, 0, 0, 0, 0, 33, 244999, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'The destitutes talking - A player comes near - This conversation is heard');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceId`=0 AND `SourceEntry` IN (255787, 256394);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=5 AND `SourceId`=0 AND `SourceEntry` IN (256394);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10241425 AND `SourceId`=0 AND `SourceEntry` IN (0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10247085 AND `SourceId`=0 AND `SourceEntry` IN (0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceId`=12 AND `SourceEntry` IN (99997000, 99997001, 99997002);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 255787, 0, 0, 47, 0, 92869, 8, 0, 0, 'Displaced Sunwhisker - while the quest needs it'),
(22, 1, 256394, 0, 0, 47, 0, 92870, 8, 0, 0, 'Lil'' Scoots - while the quest needs it'),
(22, 1, 256394, 0, 0, 48, 0, 467456, 0, 0, 0, 'Lil'' Scoots - while the quest needs it'),
(32, 5, 256394, 0, 0, 47, 0, 92870, 8, 0, 0, 'Lil'' Scoots - runs around until he is caught'),
(32, 5, 256394, 0, 0, 48, 0, 467456, 0, 0, 0, 'Lil'' Scoots - runs around until he is caught'),
(15, 10241425, 0, 0, 0, 47, 0, 89202, 8, 0, 0, 'Row Rat - option 0 while the quest needs it'),
(15, 10247085, 0, 0, 0, 47, 0, 91291, 8, 0, 0, 'Jesthenis Sunstriker - option 0 while the quest needs it'),
(15, 10247085, 0, 0, 0, 48, 0, 462420, 0, 0, 0, 'Jesthenis Sunstriker - option 0 while the quest needs it'),
(22, 1, 99997000, 12, 0, 47, 0, 90818, 8, 0, 0, 'The nobles talking - until this conversation is heard'),
(22, 1, 99997000, 12, 0, 48, 0, 461878, 0, 0, 0, 'The nobles talking - until this conversation is heard'),
(22, 1, 99997001, 12, 0, 47, 0, 90818, 8, 0, 0, 'The students talking - until this conversation is heard'),
(22, 1, 99997001, 12, 0, 48, 0, 461879, 0, 0, 0, 'The students talking - until this conversation is heard'),
(22, 1, 99997002, 12, 0, 47, 0, 90818, 8, 0, 0, 'The destitutes talking - until this conversation is heard'),
(22, 1, 99997002, 12, 0, 48, 0, 461880, 0, 0, 0, 'The destitutes talking - until this conversation is heard');
