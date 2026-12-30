-- The War of Light and Shadow, the campaign that opens the war against the Voidspire: Feeding the Flame (90777), The Devouring Citadel (88696),
-- Clarity of Purpose (88697), Powerless (88699), The Memory Remains (88701), Aegis of the Redeemer (88702), The Night Before (88703),
-- The Patient Hunter (88704), Killing Blow (88705) and Nothing Stands Forever (88706).
-- 90777: Venel fights until 20% of his health, yields to everyone who fought him, and is back 30 s later.
-- 88696: the portal's own spell teleports and credits; its destination is the muster point, with the arrival's areatrigger.
-- 88697: each use of the Void Scryer shows the next view; the camera flights are not played.
-- 88702: the option of a kneeling scout calls three waves (a click alone in retail); the last one's death credits every player within 40 yd.
-- 88704: the ambushers stand at the end of the trail; the portal's own spell teleports to the cave and credits.
-- 88705: Nadia is freed by a click and stays in the cave: whoever comes to its exit has led her out.
-- Prerequisites: the order of quest line 5792. Seek out Arator (91417) follows Powerless: the flight of Two Tons of Metal and Holy Fire (88700)
-- has no warframe to ride.
-- Places: quest_poi_points and the guides' points, heights from the navmesh where it has a floor there. Estimates: the options' texts, the cage
-- objects, the waves' creatures, the scouts' and the mementos' places (inside the
-- quest's area, over 50 yd from its elite creatures), the ambushers' places, the reach of each approach, every respawn, Venel's 20% and the levels of Venel and the
-- voidstalkers.

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (239810, 239828, 243886, 247414);
UPDATE `creature_template` SET `npcflag`=1, `unit_flags`=768, `AIName`='SmartAI' WHERE `entry` IN (239903, 240264, 242727, 243683, 243733, 247304, 247306);
UPDATE `creature_template` SET `npcflag`=1, `unit_flags`=0, `AIName`='SmartAI' WHERE `entry`=247305;
UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128, `AIName`='SmartAI' WHERE `entry` IN (239790, 243826);
UPDATE `creature_template` SET `faction`=14 WHERE `entry`=243145;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=3321 WHERE `Entry` IN (240227, 243145, 247305, 248926);

DELETE FROM `creature_template_addon` WHERE `entry` IN (239903, 243683, 243733);
INSERT INTO `creature_template_addon` (`entry`, `StandState`) VALUES
(239903, 8),
(243683, 7),
(243733, 7);

DELETE FROM `creature` WHERE `guid` BETWEEN 99998700 AND 99998749;
INSERT INTO `creature` (`guid`, `id`, `map`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99998700, 247304, 0, 0, 10713.8, -4539.1, 35.5, 4.7, 60, 0, 0),
(99998701, 247306, 0, 0, 10746.6, -4581.7, 35.7, 0, 60, 0, 0),
(99998702, 247305, 0, 0, 10727.6, -4665.2, 35.6, 3.1, 30, 0, 0),
(99998703, 242727, 2771, 0, 1371.5, 190.5, -266.8, 0, 60, 0, 0),
(99998704, 248612, 2771, 0, 1062, 137, -160, 0, 60, 0, 0),
(99998705, 248612, 2771, 0, 1001, -75, -162, 0, 60, 0, 0),
(99998706, 248612, 2771, 0, 722, 36, -165, 0, 60, 0, 0),
(99998707, 239903, 2771, 0, 1423, -103, -306.4, 0, 30, 0, 0),
(99998708, 239903, 2771, 0, 1445, -135, -309.7, 0, 30, 0, 0),
(99998709, 239903, 2771, 0, 1475, -60, -308.0, 0, 30, 0, 0),
(99998710, 239903, 2771, 0, 1490, -105, -311.9, 0, 30, 0, 0),
(99998711, 239903, 2771, 0, 1484, -144, -311.2, 0, 30, 0, 0),
(99998712, 239903, 2771, 0, 1529, -111, -311.4, 0, 30, 0, 0),
(99998713, 239903, 2771, 0, 1544, -143, -310.5, 0, 30, 0, 0),
(99998714, 239903, 2771, 0, 1574, -111, -310.8, 0, 30, 0, 0),
(99998715, 240264, 2771, 0, 1251.8, -458, -278.6, 1.5, 30, 0, 0),
(99998716, 243733, 2771, 0, 1184, -536, -281.6, 0, 60, 0, 0),
(99998717, 243683, 2771, 0, 1226.5, -611, -271, 0, 60, 0, 0),
(99998718, 243826, 2771, 0, 1299.3, -812, -274.5, 0, 60, 0, 0),
(99998719, 248926, 2771, 0, 1303, -822, -274.6, 1.6, 30, 0, 0),
(99998720, 248926, 2771, 0, 1296, -826, -273, 1.6, 30, 0, 0),
(99998721, 248926, 2771, 0, 1299.3, -819.4, -274.2, 1.6, 30, 0, 0),
(99998722, 239790, 2771, 0, 1225.4, -911, -251.9, 0, 60, 0, 0),
(99998723, 240227, 2771, 0, 1219.5, -895.5, -253.4, 1.5, 30, 0, 0);

DELETE FROM `gameobject_template` WHERE `entry` IN (8388699, 8388700, 8388701, 8388704);
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `size`, `Data0`, `Data3`, `AIName`) VALUES
(8388699, 10, 82794, 'Siphon Cage', 'questinteract', 'Disabling', 1, 0, 3000, 'SmartGameObjectAI'),
(8388700, 10, 82794, 'Siphon Cage', 'questinteract', 'Disabling', 1, 0, 3000, 'SmartGameObjectAI'),
(8388701, 10, 82794, 'Siphon Cage', 'questinteract', 'Disabling', 1, 0, 3000, 'SmartGameObjectAI'),
(8388704, 22, 86858, 'Void Portal', 'questinteract', '', 1.2, 1233668, 1, '');

UPDATE `gameobject_template` SET `Data1`=-1 WHERE `entry`=8388704;
UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry`=536313;
UPDATE `gameobject_template` SET `name`='Fallen Vanguard' WHERE `entry`=531891;

DELETE FROM `gameobject` WHERE `guid` BETWEEN 99945500 AND 99945529;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99945500, 555560, 0, 10763.9, -4594.8, 35.5, 0, 0, 1, 20, 255, 1),
(99945501, 8388699, 2771, 1062, 137, -160, 0, 0, 1, 20, 255, 1),
(99945502, 8388700, 2771, 1001, -75, -162, 0, 0, 1, 20, 255, 1),
(99945503, 8388701, 2771, 722, 36, -165, 0, 0, 1, 20, 255, 1),
(99945504, 638301, 2771, 902, 38, -179.1, 0, 0, 1, 20, 255, 1),
(99945505, 536313, 2771, 1224, -687, -270.7, 0, 0, 1, 20, 255, 1),
(99945506, 8388704, 2771, 1292, -833, -273, 0, 0, 1, 20, 255, 1),
(99945507, 531891, 2771, 1445, -90, -308.6, 0, 0, 1, 20, 255, 1),
(99945508, 531891, 2771, 1400, -120, -287.8, 0, 0, 1, 20, 255, 1),
(99945509, 531891, 2771, 1490, -150, -312.3, 0, 0, 1, 20, 255, 1),
(99945510, 531891, 2771, 1535, -105, -311.6, 0, 0, 1, 20, 255, 1),
(99945511, 531891, 2771, 1550, -150, -310.6, 0, 0, 1, 20, 255, 1),
(99945512, 531891, 2771, 1580, -105, -311.4, 0, 0, 1, 20, 255, 1),
(99945513, 531891, 2771, 1580, -30, -295.6, 0, 0, 1, 20, 255, 1),
(99945514, 531891, 2771, 1625, -105, -307.4, 0, 0, 1, 20, 255, 1),
(99945515, 531891, 2771, 1325, -60, -302.9, 0, 0, 1, 20, 255, 1);

DELETE FROM `gameobject_loot_template` WHERE `Entry`=132891;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `QuestRequired`, `MinCount`, `MaxCount`, `Comment`) VALUES
(132891, 0, 237827, 1, 1, 1, 'Fallen Vanguard - Fallen Vanguard\'s Memento');

DELETE FROM `spell_target_position` WHERE `ID` IN (1233668, 1242359);
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`) VALUES
(1242359, 0, 0, 2771, 1377, 189, -266.9, 0),
(1233668, 1, 0, 2771, 1243, -919, -248.3, 4);

DELETE FROM `areatrigger` WHERE `SpawnId`=99945500;
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `Comment`) VALUES
(99945500, 99945500, 1, 2771, 1377, 189, -266.9, 0, 1, 'The Devouring Citadel (88696) - Muster Point reached');

DELETE FROM `areatrigger_create_properties` WHERE `Id`=99945500 AND `IsCustom`=1;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`) VALUES
(99945500, 1, 37375, 0, 15, 15);

DELETE FROM `areatrigger_template` WHERE `Id`=37375 AND `IsCustom`=0;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(37375, 0);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (247414, 247304, 247306, 247305, 239828, 239810, 239903);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(247414, 10247414),
(247304, 10247304),
(247306, 10247306),
(247305, 10247305),
(239828, 10239828),
(239810, 10239810),
(239903, 10239903);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (10247414, 10247304, 10247306, 10247305, 10239828, 10239810, 10239903);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(10247414, 16777215),
(10247304, 16777215),
(10247306, 16777215),
(10247305, 16777215),
(10239828, 16777215),
(10239810, 16777215),
(10239903, 16777215);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (10247414, 10247304, 10247306, 10247305, 10239828, 10239810, 10239903);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(10247414, 133700, 0, 'How does the Sunwell fare, Liadrin?'),
(10247304, 134577, 0, 'Are the warframes prepared, Commander?'),
(10247306, 134509, 0, 'Will you bless me, Chaplain?'),
(10247305, 134511, 0, 'Let\'s give these recruits something to aspire to.'),
(10239828, 133258, 0, 'Scrying platform?'),
(10239810, 138593, 0, 'Let\'s move on. <Skip.>'),
(10239903, 102399030, 0, '<Defend the wounded scout.>');

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`) IN ((15, 10239810, 0, 0), (15, 10239828, 0, 0), (15, 10239903, 0, 0), (15, 10247304, 0, 0), (15, 10247305, 0, 0), (15, 10247306, 0, 0), (15, 10247414, 0, 0), (22, 1, 240264, 0), (22, 1, 242727, 0), (22, 1, 243683, 0), (22, 1, 243733, 0), (22, 1, 243886, 0), (22, 1, 536313, 1), (22, 1, 8388699, 1), (22, 1, 8388700, 1), (22, 1, 8388701, 1), (22, 2, 242727, 0), (22, 3, 242727, 0), (22, 4, 242727, 0));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(15, 10247414, 0, 0, 0, 47, 0, 90777, 8, 0, 0, '90777: option while the quest is in progress'),
(15, 10247414, 0, 0, 0, 48, 0, 461547, 0, 0, 0, '90777: option until its objective is done'),
(15, 10247304, 0, 0, 0, 47, 0, 90777, 8, 0, 0, '90777: option while the quest is in progress'),
(15, 10247304, 0, 0, 0, 48, 0, 462877, 0, 0, 0, '90777: option until its objective is done'),
(15, 10247306, 0, 0, 0, 47, 0, 90777, 8, 0, 0, '90777: option while the quest is in progress'),
(15, 10247306, 0, 0, 0, 48, 0, 462878, 0, 0, 0, '90777: option until its objective is done'),
(15, 10247305, 0, 0, 0, 47, 0, 90777, 8, 0, 0, '90777: option while the quest is in progress'),
(15, 10247305, 0, 0, 0, 48, 0, 462879, 0, 0, 0, '90777: option until its objective is done'),
(15, 10239828, 0, 0, 0, 47, 0, 88697, 8, 0, 0, '88697: option while the quest is in progress'),
(15, 10239828, 0, 0, 0, 48, 0, 461048, 0, 0, 0, '88697: option until its objective is done'),
(15, 10239810, 0, 0, 0, 47, 0, 88706, 8, 0, 0, '88706: option while the quest is in progress'),
(15, 10239810, 0, 0, 0, 48, 0, 469836, 0, 0, 0, '88706: option until its objective is done'),
(22, 1, 242727, 0, 0, 47, 0, 88697, 8, 0, 0, 'Void Scryer: one view a click'),
(22, 1, 242727, 0, 0, 48, 0, 459131, 0, 1, 0, 'Void Scryer: after the view before'),
(22, 1, 242727, 0, 0, 48, 0, 459132, 0, 0, 0, 'Void Scryer: each view once'),
(22, 2, 242727, 0, 0, 47, 0, 88697, 8, 0, 0, 'Void Scryer: one view a click'),
(22, 2, 242727, 0, 0, 48, 0, 459130, 0, 1, 0, 'Void Scryer: after the view before'),
(22, 2, 242727, 0, 0, 48, 0, 459131, 0, 0, 0, 'Void Scryer: each view once'),
(22, 3, 242727, 0, 0, 47, 0, 88697, 8, 0, 0, 'Void Scryer: one view a click'),
(22, 3, 242727, 0, 0, 48, 0, 459129, 0, 1, 0, 'Void Scryer: after the view before'),
(22, 3, 242727, 0, 0, 48, 0, 459130, 0, 0, 0, 'Void Scryer: each view once'),
(22, 4, 242727, 0, 0, 47, 0, 88697, 8, 0, 0, 'Void Scryer: one view a click'),
(22, 4, 242727, 0, 0, 48, 0, 461048, 0, 1, 0, 'Void Scryer: after the view before'),
(22, 4, 242727, 0, 0, 48, 0, 459129, 0, 0, 0, 'Void Scryer: each view once'),
(22, 1, 8388699, 1, 0, 47, 0, 88699, 8, 0, 0, 'Siphon Cage: credits while the quest is in progress'),
(22, 1, 8388699, 1, 0, 48, 0, 459210, 0, 0, 0, 'Siphon Cage: credits once'),
(22, 1, 8388700, 1, 0, 47, 0, 88699, 8, 0, 0, 'Siphon Cage: credits while the quest is in progress'),
(22, 1, 8388700, 1, 0, 48, 0, 459211, 0, 0, 0, 'Siphon Cage: credits once'),
(22, 1, 8388701, 1, 0, 47, 0, 88699, 8, 0, 0, 'Siphon Cage: credits while the quest is in progress'),
(22, 1, 8388701, 1, 0, 48, 0, 459212, 0, 0, 0, 'Siphon Cage: credits once'),
(22, 1, 240264, 0, 0, 47, 0, 88703, 8, 0, 0, 'Voidstalker: credits while the quest is in progress'),
(22, 1, 243733, 0, 0, 47, 0, 88704, 8, 0, 0, 'Dead Vanguard: credits while the quest is in progress'),
(22, 1, 243733, 0, 0, 48, 0, 459041, 0, 0, 0, 'Dead Vanguard: credits once'),
(22, 1, 243683, 0, 0, 47, 0, 88704, 8, 0, 0, 'Vanguard Medic: credits while the quest is in progress'),
(22, 1, 243683, 0, 0, 48, 0, 459042, 0, 0, 0, 'Vanguard Medic: credits once'),
(22, 1, 536313, 1, 0, 47, 0, 88704, 8, 0, 0, 'Bloody Trail: credits while the quest is in progress'),
(22, 1, 536313, 1, 0, 48, 0, 459043, 0, 0, 0, 'Bloody Trail: credits once'),
(22, 1, 243886, 0, 0, 47, 0, 88705, 8, 0, 0, 'Nadia Brighton: credits while the quest is in progress'),
(22, 1, 243886, 0, 0, 48, 0, 463623, 0, 0, 0, 'Nadia Brighton: credits once'),
(15, 10239903, 0, 0, 0, 47, 0, 88702, 8, 0, 0, '88702: option while the quest is in progress');

DELETE FROM `smart_scripts` WHERE (`entryorguid`, `source_type`) IN ((239790, 0), (239810, 0), (239828, 0), (239903, 0), (240264, 0), (242727, 0), (243683, 0), (243733, 0), (243826, 0), (243886, 0), (247304, 0), (247305, 0), (247306, 0), (247414, 0), (536313, 1), (8388699, 1), (8388700, 1), (8388701, 1));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_x`, `target_y`, `comment`) VALUES
(247414, 0, 0, 1, 62, 0, 10247414, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, '247414 - Option Selected - Close Gossip'),
(247414, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 243995, 0, 0, 0, 0, 0, 7, 0, 0, 0, '247414 - Option Selected - Quest Credit'),
(247304, 0, 0, 1, 62, 0, 10247304, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, '247304 - Option Selected - Close Gossip'),
(247304, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 247408, 0, 0, 0, 0, 0, 7, 0, 0, 0, '247304 - Option Selected - Quest Credit'),
(247306, 0, 0, 1, 62, 0, 10247306, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, '247306 - Option Selected - Close Gossip'),
(247306, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 247410, 0, 0, 0, 0, 0, 7, 0, 0, 0, '247306 - Option Selected - Quest Credit'),
(239828, 0, 0, 1, 62, 0, 10239828, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, '239828 - Option Selected - Close Gossip'),
(239828, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 242722, 0, 0, 0, 0, 0, 7, 0, 0, 0, '239828 - Option Selected - Quest Credit'),
(239810, 0, 0, 1, 62, 0, 10239810, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, '239810 - Option Selected - Close Gossip'),
(239810, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 243944, 0, 0, 0, 0, 0, 7, 0, 0, 0, '239810 - Option Selected - Quest Credit'),
(247305, 0, 0, 1, 62, 0, 10247305, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 'Commander Venel Lightblood - Option Selected - Close Gossip'),
(247305, 0, 1, 2, 61, 0, 0, 0, 0, 0, 83, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 'Commander Venel Lightblood - Option Selected - Remove Gossip Flag'),
(247305, 0, 2, 3, 61, 0, 0, 0, 0, 0, 2, 14, 0, 0, 0, 0, 0, 1, 0, 0, 0, 'Commander Venel Lightblood - Option Selected - Set Faction Monster'),
(247305, 0, 3, 4, 61, 0, 0, 0, 0, 0, 42, 0, 10, 0, 0, 0, 0, 1, 0, 0, 0, 'Commander Venel Lightblood - Option Selected - Cannot Die'),
(247305, 0, 4, 0, 61, 0, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 'Commander Venel Lightblood - Option Selected - Attack'),
(247305, 0, 5, 6, 2, 0, 0, 20, 1000, 1000, 33, 247411, 0, 0, 0, 0, 0, 27, 0, 0, 0, 'Commander Venel Lightblood - At 20% Health - Quest Credit'),
(247305, 0, 6, 7, 61, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 'Commander Venel Lightblood - At 20% Health - Set Own Faction'),
(247305, 0, 7, 8, 61, 0, 0, 0, 0, 0, 24, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 'Commander Venel Lightblood - At 20% Health - Evade'),
(247305, 0, 8, 0, 61, 0, 0, 0, 0, 0, 41, 3000, 30, 0, 0, 0, 0, 1, 0, 0, 0, 'Commander Venel Lightblood - At 20% Health - Despawn'),
(247305, 0, 9, 10, 7, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 'Commander Venel Lightblood - On Evade - Set Own Faction'),
(247305, 0, 10, 0, 61, 0, 0, 0, 0, 0, 82, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 'Commander Venel Lightblood - On Evade - Add Gossip Flag'),
(242727, 0, 0, 0, 64, 0, 0, 0, 0, 0, 33, 239937, 0, 0, 0, 0, 0, 7, 0, 0, 0, 'Void Scryer - Clicked - Show The Next View'),
(242727, 0, 1, 0, 64, 0, 0, 0, 0, 0, 33, 239936, 0, 0, 0, 0, 0, 7, 0, 0, 0, 'Void Scryer - Clicked - Show The Next View'),
(242727, 0, 2, 0, 64, 0, 0, 0, 0, 0, 33, 239935, 0, 0, 0, 0, 0, 7, 0, 0, 0, 'Void Scryer - Clicked - Show The Next View'),
(242727, 0, 3, 0, 64, 0, 0, 0, 0, 0, 33, 239938, 0, 0, 0, 0, 0, 7, 0, 0, 0, 'Void Scryer - Clicked - Show The Next View'),
(8388699, 1, 0, 0, 64, 0, 0, 0, 0, 0, 33, 240117, 0, 0, 0, 0, 0, 7, 0, 0, 0, 'Siphon Cage - Clicked - Quest Credit'),
(8388700, 1, 0, 0, 64, 0, 0, 0, 0, 0, 33, 240118, 0, 0, 0, 0, 0, 7, 0, 0, 0, 'Siphon Cage - Clicked - Quest Credit'),
(8388701, 1, 0, 0, 64, 0, 0, 0, 0, 0, 33, 240119, 0, 0, 0, 0, 0, 7, 0, 0, 0, 'Siphon Cage - Clicked - Quest Credit'),
(240264, 0, 0, 1, 64, 0, 0, 0, 0, 0, 33, 247225, 0, 0, 0, 0, 0, 7, 0, 0, 0, 'Voidstalker - Clicked - Quest Credit'),
(240264, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 247236, 0, 0, 0, 0, 0, 7, 0, 0, 0, 'Voidstalker - Clicked - Quest Credit'),
(243733, 0, 0, 0, 64, 0, 0, 0, 0, 0, 33, 239787, 0, 0, 0, 0, 0, 7, 0, 0, 0, 'Dead Vanguard - Clicked - Quest Credit'),
(243683, 0, 0, 0, 64, 0, 0, 0, 0, 0, 33, 239788, 0, 0, 0, 0, 0, 7, 0, 0, 0, 'Vanguard Medic - Clicked - Quest Credit'),
(536313, 1, 0, 0, 64, 0, 0, 0, 0, 0, 33, 239789, 0, 0, 0, 0, 0, 7, 0, 0, 0, 'Bloody Trail - Clicked - Quest Credit'),
(243886, 0, 0, 0, 64, 0, 0, 0, 0, 0, 33, 248891, 0, 0, 0, 0, 0, 7, 0, 0, 0, 'Nadia Brighton - Clicked - Quest Credit'),
(243826, 0, 0, 0, 60, 0, 1000, 1000, 1000, 1000, 33, 243826, 0, 0, 0, 0, 0, 18, 15, 0, 0, 'The pursuit - Every 1 s, players within 15 yd - Quest Credit'),
(239790, 0, 0, 0, 60, 0, 1000, 1000, 1000, 1000, 33, 239790, 0, 0, 0, 0, 0, 18, 12, 0, 0, 'The way out - Every 1 s, players within 12 yd - Quest Credit'),
(239903, 0, 0, 0, 25, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 'Vanguard Scout - On Reset - Set Phase 1'),
(239903, 0, 1, 2, 62, 1, 10239903, 0, 0, 0, 22, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 'Vanguard Scout - Option Selected - Set Phase 2'),
(239903, 0, 2, 12, 61, 0, 0, 0, 0, 0, 83, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 'Vanguard Scout - Option Selected - Remove Gossip Flag'),
(239903, 0, 12, 3, 61, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 'Vanguard Scout - Option Selected - Close Gossip'),
(239903, 0, 3, 4, 61, 0, 0, 0, 0, 0, 12, 243132, 4, 180000, 0, 4, 0, 1, 0, 6, 0, 'Vanguard Scout - Option Selected - First Wave'),
(239903, 0, 4, 0, 61, 0, 0, 0, 0, 0, 12, 243132, 4, 180000, 0, 4, 0, 1, 0, -6, 0, 'Vanguard Scout - Option Selected - First Wave'),
(239903, 0, 5, 0, 82, 2, 0, 0, 0, 0, 63, 1, 1, 0, 0, 0, 0, 1, 0, 0, 0, 'Vanguard Scout - An Attacker Dies - Count It'),
(239903, 0, 6, 7, 77, 2, 1, 2, 0, 0, 12, 235637, 4, 180000, 0, 4, 0, 1, 0, 0, 6, 'Vanguard Scout - Two Dead - Second Wave'),
(239903, 0, 7, 0, 61, 0, 0, 0, 0, 0, 12, 235637, 4, 180000, 0, 4, 0, 1, 0, 0, -6, 'Vanguard Scout - Two Dead - Second Wave'),
(239903, 0, 8, 0, 77, 2, 1, 4, 0, 0, 12, 243145, 4, 180000, 0, 4, 0, 1, 0, 6, 4, 'Vanguard Scout - Four Dead - Third Wave'),
(239903, 0, 9, 10, 77, 2, 1, 5, 0, 0, 33, 239783, 0, 0, 0, 0, 0, 18, 40, 0, 0, 'Vanguard Scout - Five Dead - Quest Credit'),
(239903, 0, 10, 0, 61, 0, 0, 0, 0, 0, 41, 3000, 30, 0, 0, 0, 0, 1, 0, 0, 0, 'Vanguard Scout - Five Dead - Despawn'),
(239903, 0, 11, 0, 60, 2, 180000, 180000, 180000, 180000, 41, 1, 10, 0, 0, 0, 0, 1, 0, 0, 0, 'Vanguard Scout - Waves Not Beaten In 180 s - Start Over');

INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`) VALUES
(88697, 88696),
(88698, 88697),
(88699, 88697),
(88700, 88699),
(91417, 88699),
(88701, 91417),
(88702, 91417),
(91426, 88701),
(88703, 91426),
(88704, 88703),
(88705, 88704),
(88706, 88705)
ON DUPLICATE KEY UPDATE `PrevQuestID`=VALUES(`PrevQuestID`);

-- The Devouring Citadel follows either opening of the campaign.
INSERT INTO `quest_template_addon` (`ID`, `NextQuestID`) VALUES
(90777, 88696),
(94957, 88696)
ON DUPLICATE KEY UPDATE `NextQuestID`=VALUES(`NextQuestID`);
