-- Chasing Sendrax 65997 (Waking Shores): spawns Sendrax 187406 in the Ruby Life Pools ruins, gives her the gossip option 55225
-- "What is happening here?" that credits objective 427534 ("Sendrax found", Type 0 monster, ObjectID 187406), and makes her
-- the questender of 65997 (she already starts 65998, 65999, 66001).
-- creature guid 99401990, gossip MenuID 91419 (above the live maxima and every id in sql/updates).
-- Sources: spawn + addon = third-party-cores/stefalwow/sql/custom/world/World/DragonIsles/TheWakingShores/TheWakingShores_Spawns.sql
-- lines 3089 and 9719 (map 2444, area 13709, phase 0, build 67451); wowhead npc 187406 map point 55.2,24.8 (uiMap 2022);
-- option id/text and turn-in = Zygor ZygorLevelingCommonDRAGON.lua:1681-1690 (talk Sendrax, |gossip 55225, |q 65997/1 at
-- 55.18,24.96; turnin 65997 at 55.18,24.95).
-- Option shown while 65997 is incomplete (CONDITION_QUESTSTATE 47, mask 8).

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=91419 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 91419, 0, 0, 0, 47, 0, 65997, 8, 0, '', 'Chasing Sendrax gossip: quest 65997 incomplete');

DELETE FROM `creature` WHERE `guid`=99401990;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `npcflag`, `VerifiedBuild`) VALUES
(99401990, 187406, 2444, 13644, 13709, 4045.0208, 252.46701, 54.35758, 0.13766412, 7200, 3, 67451);

DELETE FROM `creature_addon` WHERE `guid`=99401990;
INSERT INTO `creature_addon` (`guid`, `emote`, `auras`) VALUES
(99401990, 27, '');

DELETE FROM `creature_questender` WHERE `id`=187406 AND `quest`=65997;
INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(187406, 65997);

UPDATE `creature_template` SET `faction`=35, `npcflag`=2, `AIName`='SmartAI' WHERE `entry`=187406;

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=187406;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(187406, 91419);

DELETE FROM `gossip_menu` WHERE `MenuID`=91419;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(91419, 68);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=91419;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(91419, 55225, 0, 'What is happening here?');

DELETE FROM `smart_scripts` WHERE `entryorguid`=187406 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(187406, 0, 0, 1, 62, 91419, 33, 187406, 7, 'On gossip option 0 selected - credit 187406 to the invoker (65997)'),
(187406, 0, 1, 0, 61, 0, 72, 0, 7, 'Linked - close gossip');
