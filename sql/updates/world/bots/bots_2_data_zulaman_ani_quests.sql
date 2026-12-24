-- Ani's quest line in Zul'Aman: Growing Up is Hard (92450), I Think I Can (92451), Not According to Plan (92452) and Fearless (92453).

-- Each quest opens the next one.
DELETE FROM `quest_template_addon` WHERE `ID` IN (92450, 92451, 92452, 92453);
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`, `ScriptName`) VALUES
(92450, 0, 'quest_growing_up_is_hard'),
(92451, 92450, 'quest_i_think_i_can'),
(92452, 92451, 'quest_not_according_to_plan'),
(92453, 92452, 'quest_fearless');

-- Speaking to Ani gives no credit: each objective has its own source.
UPDATE `creature_template` SET `KillCredit1` = 0, `KillCredit2` = 0, `faction` = 35, `npcflag` = 3, `ScriptName` = 'npc_zulaman_ani' WHERE `entry` = 251258;
UPDATE `creature_template` SET `npcflag` = 1 WHERE `entry` = 255471;
DELETE FROM `creature_template_addon` WHERE `entry` = 255471;
INSERT INTO `creature_template_addon` (`entry`, `auras`) VALUES (255471, '29266');

DELETE FROM `npc_text` WHERE `ID` IN (99251258, 99251259, 99255471);
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`, `VerifiedBuild`) VALUES
(99251258, 1, 303856, 0),
(99251259, 1, 303860, 0),
(99255471, 1, 304001, 0);
DELETE FROM `gossip_menu` WHERE `MenuID` IN (99251258, 99255471);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(99251258, 99251258, 0),
(99251258, 99251259, 0),
(99255471, 99255471, 0);
DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (251258, 255471);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(251258, 99251258),
(255471, 99255471);

DELETE FROM `creature_text` WHERE `CreatureID` = 251258;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(251258, 0, 0, 'You came to find me!', 12, 0, 100, 0, 0, 0, 0, 0, 'Ani - the player finds her in the bog');

-- Ani waits in the village, at the waterfall and in the bog, with Jynx. Her friends stand with her for the end of the line, and the
-- scalebiters she killed lie on the way to her. Where the friends, Jynx and the scalebiters stand is our own choice.
DELETE FROM `creature` WHERE `guid` BETWEEN 99935000 AND 99935019;
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99935000, 251258, 0, '0', 0, 4134.1, -7686.12, 154.104, 5.29876, 120, 0, 0),
(99935001, 255459, 0, '0', 0, 4136.2, -7689.0, 154.1, 5.29876, 120, 0, 0),
(99935002, 251360, 0, '0', 0, 4138.4, -7688.2, 153.9, 2.6, 120, 0, 0),
(99935003, 255313, 0, '0', 0, 4132.0, -7689.6, 154.3, 1.0, 120, 0, 0),
(99935004, 255312, 0, '0', 0, 4138.0, -7684.2, 153.9, 3.6, 120, 0, 0),
(99935005, 251258, 0, '0', 0, 4266, -7947, 136.52, 5.7, 120, 0, 0),
(99935006, 255459, 0, '0', 0, 4263.5, -7945.5, 136.6, 5.7, 120, 0, 0),
(99935007, 255312, 0, '0', 0, 4256, -7956, 136.54, 0.7, 120, 0, 0),
(99935008, 251258, 0, '0', 0, 4684.2, -7633.37, 6.28224, 2.87258, 120, 0, 0),
(99935009, 255459, 0, '0', 0, 4686.5, -7635.5, 6.3, 2.87258, 120, 0, 0),
(99935010, 255471, 0, '0', 0, 4511, -7886, 15.42, 1.2, 120, 0, 0),
(99935011, 255471, 0, '0', 0, 4603, -7760, 5.78, 4.0, 120, 0, 0),
(99935012, 255471, 0, '0', 0, 4652, -7690, 4.47, 2.1, 120, 0, 0),
(99935013, 255471, 0, '0', 0, 4681, -7636, 6.86, 0.4, 120, 0, 0);

-- The trinkets Ani dropped in the bog. Each gives its keepsake once, and the keepsake gives the credit.
DELETE FROM `gameobject` WHERE `guid` BETWEEN 99935000 AND 99935002;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99935000, 587574, 0, '0', 4513.5, -7889.3, 14.65, 0.5, 0.2474040, 0.9689124, 10, 255, 1),
(99935001, 587576, 0, '0', 4600.4, -7756.9, 6.93, 2.2, 0.8912074, 0.4535961, 10, 255, 1),
(99935002, 587577, 0, '0', 4656.4, -7692.4, 3.52, 3.9, 0.9289597, -0.3701808, 10, 255, 1);
DELETE FROM `gameobject_loot_template` WHERE `Entry` IN (137117, 137120, 137121);
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(137117, 0, 259345, 100, 1, 1, 0, 1, 1, 'Ani''s Feathered Totem'),
(137120, 0, 259348, 100, 1, 1, 0, 1, 1, 'Scented Strobilus'),
(137121, 0, 259350, 100, 1, 1, 0, 1, 1, 'Carved Effigy');
DELETE FROM `quest_objectives_completion_effect` WHERE `ObjectiveID` IN (466741, 466742, 466743, 466033, 466080, 466081);
INSERT INTO `quest_objectives_completion_effect` (`ObjectiveID`, `SpellID`, `ConversationID`) VALUES
(466741, 1260240, NULL),
(466742, 1260391, NULL),
(466743, 1260392, NULL),
(466033, NULL, 989084),
(466080, NULL, 989084),
(466081, NULL, 989084);

-- Who the player sees where: each spawn shows for the quests it belongs to.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 32 AND `SourceGroup` = 5 AND `SourceEntry` IN (251258, 251360, 255312, 255313, 255459, 255471);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 32 AND `SourceGroup` = 8 AND `SourceEntry` IN (587574, 587576, 587577);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 14 AND `SourceGroup` = 99251258;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(32, 5, 251258, 0, 0, 51, 1, 5, 251258, 99935000, 0, 'Ani - Ani''s place in the village'),
(32, 5, 251258, 0, 0, 47, 0, 92450, 1, 0, 0, 'Ani - Ani''s place in the village'),
(32, 5, 251258, 0, 1, 51, 1, 5, 251258, 99935000, 0, 'Ani - Ani''s place in the village'),
(32, 5, 251258, 0, 1, 47, 0, 92453, 74, 0, 0, 'Ani - Ani''s place in the village'),
(32, 5, 255459, 0, 0, 51, 1, 5, 255459, 99935001, 0, 'Jynx - Ani''s place in the village'),
(32, 5, 255459, 0, 0, 47, 0, 92450, 1, 0, 0, 'Jynx - Ani''s place in the village'),
(32, 5, 255459, 0, 1, 51, 1, 5, 255459, 99935001, 0, 'Jynx - Ani''s place in the village'),
(32, 5, 255459, 0, 1, 47, 0, 92453, 74, 0, 0, 'Jynx - Ani''s place in the village'),
(32, 5, 251360, 0, 0, 51, 1, 5, 251360, 99935002, 0, 'Vis - Ani''s friends hear the tale'),
(32, 5, 251360, 0, 0, 47, 0, 92453, 74, 0, 0, 'Vis - Ani''s friends hear the tale'),
(32, 5, 255313, 0, 0, 51, 1, 5, 255313, 99935003, 0, 'Grel - Ani''s friends hear the tale'),
(32, 5, 255313, 0, 0, 47, 0, 92453, 74, 0, 0, 'Grel - Ani''s friends hear the tale'),
(32, 5, 255312, 0, 0, 51, 1, 5, 255312, 99935004, 0, 'Bwom - Ani''s friends hear the tale'),
(32, 5, 255312, 0, 0, 47, 0, 92453, 74, 0, 0, 'Bwom - Ani''s friends hear the tale'),
(32, 5, 251258, 0, 2, 51, 1, 5, 251258, 99935005, 0, 'Ani - the waterfall'),
(32, 5, 251258, 0, 2, 47, 0, 92450, 10, 0, 0, 'Ani - the waterfall'),
(32, 5, 251258, 0, 3, 51, 1, 5, 251258, 99935005, 0, 'Ani - the waterfall'),
(32, 5, 251258, 0, 3, 47, 0, 92450, 64, 0, 0, 'Ani - the waterfall'),
(32, 5, 251258, 0, 3, 47, 0, 92451, 1, 0, 0, 'Ani - the waterfall'),
(32, 5, 251258, 0, 4, 51, 1, 5, 251258, 99935005, 0, 'Ani - the waterfall'),
(32, 5, 251258, 0, 4, 47, 0, 92451, 8, 0, 0, 'Ani - the waterfall'),
(32, 5, 251258, 0, 4, 48, 0, 466005, 0, 0, 0, 'Ani - the waterfall'),
(32, 5, 255459, 0, 2, 51, 1, 5, 255459, 99935006, 0, 'Jynx - the waterfall'),
(32, 5, 255459, 0, 2, 47, 0, 92450, 10, 0, 0, 'Jynx - the waterfall'),
(32, 5, 255459, 0, 3, 51, 1, 5, 255459, 99935006, 0, 'Jynx - the waterfall'),
(32, 5, 255459, 0, 3, 47, 0, 92450, 64, 0, 0, 'Jynx - the waterfall'),
(32, 5, 255459, 0, 3, 47, 0, 92451, 1, 0, 0, 'Jynx - the waterfall'),
(32, 5, 255459, 0, 4, 51, 1, 5, 255459, 99935006, 0, 'Jynx - the waterfall'),
(32, 5, 255459, 0, 4, 47, 0, 92451, 8, 0, 0, 'Jynx - the waterfall'),
(32, 5, 255459, 0, 4, 48, 0, 466005, 0, 0, 0, 'Jynx - the waterfall'),
(32, 5, 255312, 0, 1, 51, 1, 5, 255312, 99935007, 0, 'Bwom - Bwom at the waterfall'),
(32, 5, 255312, 0, 1, 47, 0, 92450, 74, 0, 0, 'Bwom - Bwom at the waterfall'),
(32, 5, 255312, 0, 1, 47, 0, 92451, 64, 0, 1, 'Bwom - Bwom at the waterfall'),
(32, 5, 251258, 0, 5, 51, 1, 5, 251258, 99935008, 0, 'Ani - Ani in the bog'),
(32, 5, 251258, 0, 5, 47, 0, 92452, 2, 0, 0, 'Ani - Ani in the bog'),
(32, 5, 251258, 0, 6, 51, 1, 5, 251258, 99935008, 0, 'Ani - Ani in the bog'),
(32, 5, 251258, 0, 6, 47, 0, 92452, 64, 0, 0, 'Ani - Ani in the bog'),
(32, 5, 251258, 0, 6, 47, 0, 92453, 1, 0, 0, 'Ani - Ani in the bog'),
(32, 5, 255459, 0, 5, 51, 1, 5, 255459, 99935009, 0, 'Jynx - Ani in the bog'),
(32, 5, 255459, 0, 5, 47, 0, 92452, 2, 0, 0, 'Jynx - Ani in the bog'),
(32, 5, 255459, 0, 6, 51, 1, 5, 255459, 99935009, 0, 'Jynx - Ani in the bog'),
(32, 5, 255459, 0, 6, 47, 0, 92452, 64, 0, 0, 'Jynx - Ani in the bog'),
(32, 5, 255459, 0, 6, 47, 0, 92453, 1, 0, 0, 'Jynx - Ani in the bog'),
(32, 5, 255471, 0, 0, 51, 1, 5, 255471, 99935010, 0, 'Hungry Scalebiter - a scalebiter Ani killed'),
(32, 5, 255471, 0, 0, 47, 0, 92452, 10, 0, 0, 'Hungry Scalebiter - a scalebiter Ani killed'),
(32, 5, 255471, 0, 1, 51, 1, 5, 255471, 99935010, 0, 'Hungry Scalebiter - a scalebiter Ani killed'),
(32, 5, 255471, 0, 1, 47, 0, 92453, 8, 0, 0, 'Hungry Scalebiter - a scalebiter Ani killed'),
(32, 5, 255471, 0, 2, 51, 1, 5, 255471, 99935011, 0, 'Hungry Scalebiter - a scalebiter Ani killed'),
(32, 5, 255471, 0, 2, 47, 0, 92452, 10, 0, 0, 'Hungry Scalebiter - a scalebiter Ani killed'),
(32, 5, 255471, 0, 3, 51, 1, 5, 255471, 99935011, 0, 'Hungry Scalebiter - a scalebiter Ani killed'),
(32, 5, 255471, 0, 3, 47, 0, 92453, 8, 0, 0, 'Hungry Scalebiter - a scalebiter Ani killed'),
(32, 5, 255471, 0, 4, 51, 1, 5, 255471, 99935012, 0, 'Hungry Scalebiter - a scalebiter Ani killed'),
(32, 5, 255471, 0, 4, 47, 0, 92452, 10, 0, 0, 'Hungry Scalebiter - a scalebiter Ani killed'),
(32, 5, 255471, 0, 5, 51, 1, 5, 255471, 99935012, 0, 'Hungry Scalebiter - a scalebiter Ani killed'),
(32, 5, 255471, 0, 5, 47, 0, 92453, 8, 0, 0, 'Hungry Scalebiter - a scalebiter Ani killed'),
(32, 5, 255471, 0, 6, 51, 1, 5, 255471, 99935013, 0, 'Hungry Scalebiter - a scalebiter Ani killed'),
(32, 5, 255471, 0, 6, 47, 0, 92452, 10, 0, 0, 'Hungry Scalebiter - a scalebiter Ani killed'),
(32, 5, 255471, 0, 7, 51, 1, 5, 255471, 99935013, 0, 'Hungry Scalebiter - a scalebiter Ani killed'),
(32, 5, 255471, 0, 7, 47, 0, 92453, 8, 0, 0, 'Hungry Scalebiter - a scalebiter Ani killed'),
(32, 8, 587574, 0, 0, 47, 0, 92452, 8, 0, 0, 'Ani''s Feathered Totem - Not According to Plan in progress'),
(32, 8, 587576, 0, 0, 47, 0, 92452, 8, 0, 0, 'Scented Strobilus - Not According to Plan in progress'),
(32, 8, 587577, 0, 0, 47, 0, 92452, 8, 0, 0, 'Carved Effigy - Not According to Plan in progress'),
(14, 99251258, 99251259, 0, 0, 47, 0, 92451, 8, 0, 0, 'Ani - gossip text while I Think I Can is in progress'),
(14, 99251258, 99251258, 0, 0, 47, 0, 92451, 8, 0, 1, 'Ani - gossip text outside I Think I Can');

-- The places where Ani speaks up as the player comes near. Their sizes are our own choice.
DELETE FROM `areatrigger_template` WHERE `IsCustom` = 1 AND `Id` IN (99880030, 99880031, 99880032, 99880033);
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(99880030, 1, 0, 0, 0, 0),
(99880031, 1, 0, 0, 0, 0),
(99880032, 1, 0, 0, 0, 0),
(99880033, 1, 0, 0, 0, 0);
DELETE FROM `areatrigger_create_properties` WHERE `IsCustom` = 1 AND `Id` IN (99880030, 99880031, 99880032, 99880033);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `AnimId`, `Shape`, `ShapeData0`, `ShapeData1`, `ScriptName`) VALUES
(99880030, 1, 99880030, 1, 0, -1, 0, 40, 40, 'at_ani_waterfall_approach'),
(99880031, 1, 99880031, 1, 0, -1, 0, 22, 22, 'at_ani_waterfall'),
(99880032, 1, 99880032, 1, 0, -1, 0, 25, 25, 'at_ani_bog'),
(99880033, 1, 99880033, 1, 0, -1, 0, 35, 35, 'at_ani_village');
DELETE FROM `areatrigger` WHERE `SpawnId` IN (99880030, 99880031, 99880032, 99880033);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`, `ScriptName`, `Comment`) VALUES
(99880030, 99880030, 1, 0, '0', 4266, -7947, 136.5, 0, 'at_ani_waterfall_approach', 'Growing Up is Hard - near the waterfall'),
(99880031, 99880031, 1, 0, '0', 4266, -7947, 136.5, 0, 'at_ani_waterfall', 'I Think I Can - beside Ani at the waterfall'),
(99880032, 99880032, 1, 0, '0', 4684.2, -7633.4, 6.3, 0, 'at_ani_bog', 'Not According to Plan - near Ani in the bog'),
(99880033, 99880033, 1, 0, '0', 4134.1, -7686.1, 154.1, 0, 'at_ani_village', 'Fearless - near Ani in the village');

-- What Ani and her friends say. The lines follow each other in the client's data; an actor without a spawn is Ani as the player's own
-- run of her, added by its script.
DELETE FROM `conversation_template` WHERE `Id` IN (988132, 988025, 989447, 32270, 989459, 989084, 989140, 989129);
INSERT INTO `conversation_template` (`Id`, `FirstLineId`, `TextureKitId`, `Flags`, `ScriptName`, `VerifiedBuild`) VALUES
(988132, 88132, 0, 0, '', 0),
(988025, 88025, 0, 0, '', 0),
(989447, 89447, 0, 0, 'conversation_ani_boast', 0),
(32270, 89451, 0, 0, 'conversation_ani_cheer', 0),
(989459, 89459, 0, 0, '', 0),
(989084, 89084, 0, 0, '', 0),
(989140, 89140, 0, 0, '', 0),
(989129, 89129, 0, 0, '', 0);
DELETE FROM `conversation_line_template` WHERE `Id` IN (88132, 88133, 88134, 88025, 89447, 89448, 89450, 89449, 89451, 89458, 89453, 89454, 89455, 89456, 89457, 89459, 89460, 88151, 89084, 89140, 89129, 89130, 89131, 89132, 89135, 89136, 89137);
INSERT INTO `conversation_line_template` (`Id`, `UiCameraID`, `ActorIdx`, `Flags`, `ChatType`, `VerifiedBuild`) VALUES
(88132, 119, 0, 0, 0, 0),
(88133, 119, 1, 0, 0, 0),
(88134, 119, 0, 0, 0, 0),
(88025, 119, 0, 0, 0, 0),
(89447, 119, 0, 0, 0, 0),
(89448, 119, 1, 0, 0, 0),
(89450, 119, 1, 0, 0, 0),
(89449, 119, 1, 0, 0, 0),
(89451, 119, 0, 0, 0, 0),
(89458, 119, 0, 0, 0, 0),
(89453, 119, 0, 0, 0, 0),
(89454, 119, 1, 0, 0, 0),
(89455, 119, 0, 0, 0, 0),
(89456, 119, 0, 0, 0, 0),
(89457, 119, 0, 0, 0, 0),
(89459, 119, 0, 0, 0, 0),
(89460, 119, 1, 0, 0, 0),
(88151, 119, 1, 0, 0, 0),
(89084, 119, 0, 0, 0, 0),
(89140, 119, 0, 0, 0, 0),
(89129, 119, 0, 0, 0, 0),
(89130, 119, 1, 0, 0, 0),
(89131, 119, 2, 0, 0, 0),
(89132, 119, 0, 0, 0, 0),
(89135, 119, 0, 0, 0, 0),
(89136, 119, 3, 0, 0, 0),
(89137, 119, 0, 0, 0, 0);
DELETE FROM `conversation_actors` WHERE `ConversationId` IN (988132, 988025, 989447, 32270, 989459, 989084, 989140, 989129);
INSERT INTO `conversation_actors` (`ConversationId`, `ConversationActorId`, `ConversationActorGuid`, `Idx`, `CreatureId`, `CreatureDisplayInfoId`, `NoActorObject`, `ActivePlayerObject`, `VerifiedBuild`) VALUES
(988132, 0, 0, 0, 0, 0, 0, 0, 0),
(988132, 0, 99482446, 1, 0, 0, 0, 0, 0),
(988025, 0, 99935005, 0, 0, 0, 0, 0, 0),
(989447, 0, 99935007, 0, 0, 0, 0, 0, 0),
(989447, 0, 99935005, 1, 0, 0, 0, 0, 0),
(32270, 0, 99935005, 0, 0, 0, 0, 0, 0),
(32270, 0, 99935007, 1, 0, 0, 0, 0, 0),
(989459, 0, 0, 0, 0, 0, 0, 0, 0),
(989459, 0, 0, 1, 251258, 131577, 0, 0, 0),
(989084, 0, 0, 0, 251258, 131577, 0, 0, 0),
(989140, 0, 0, 0, 251258, 131577, 0, 0, 0),
(989129, 0, 99935000, 0, 0, 0, 0, 0, 0),
(989129, 0, 99935002, 1, 0, 0, 0, 0, 0),
(989129, 0, 99935003, 2, 0, 0, 0, 0, 0),
(989129, 0, 99935004, 3, 0, 0, 0, 0, 0);
