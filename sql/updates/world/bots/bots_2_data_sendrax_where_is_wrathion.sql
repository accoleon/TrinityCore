-- Sendrax 193362: spawn, gossip option 55636 and the credit 193817 for 70125 (Alliance) / 69910 (Horde) "Where is Wrathion?".
-- creature guid 99401200, gossip MenuID 91100 (above the live maxima 99400893 / 90621 and every id in sql/updates and slice branches).
-- Sources: spawn = third-party-cores/stefalwow/sql/custom/world/World/DragonIsles/TheWakingShores/TheWakingShores_Spawns.sql:1630
-- (map 2444, build 67451; agrees with wowhead (76.6,33.6)); Zygor ZygorLevelingCommonDRAGON.lua:974-977 and 1266-1274
-- (`talk Sendrax##193362`, `Select "Why aren't the dragons here to meet us?" |gossip 55636`, `Inquire After the Missing Dragons |q 70125/1`);
-- wowhead npc 193362 ends 69910, 69911, 70125, 72293. No dialogue is reproduced: the credit is given on the option pick.
-- Option shown while 70125 (Alliance) or 69910 (Horde) is incomplete (CONDITION_QUESTSTATE 47, mask 8 = incomplete; two ElseGroups).

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=91100 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 91100, 0, 0, 0, 47, 0, 70125, 8, 0, '', 'Sendrax gossip: quest 70125 incomplete'),
(15, 91100, 0, 0, 1, 47, 0, 69910, 8, 0, '', 'Sendrax gossip: quest 69910 incomplete');

DELETE FROM `creature` WHERE `guid`=99401200;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `npcflag`, `VerifiedBuild`) VALUES
(99401200, 193362, 2444, 13644, 13722, 3581.514, -1455.5122, 91.41146, 5.369129, 7200, 3, 67451);

DELETE FROM `creature_questender` WHERE `id`=193362 AND `quest` IN (69910, 70125);
INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(193362, 69910),
(193362, 70125);

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=193362;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(193362, 91100);

DELETE FROM `gossip_menu` WHERE `MenuID`=91100;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(91100, 68);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=91100 AND `OptionID`=0;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(91100, 55636, 0, 'Why aren\'t the dragons here to meet us?');

DELETE FROM `smart_scripts` WHERE `entryorguid`=193362 AND `source_type`=0 AND (`id`, `link`) IN ((0, 1), (1, 0));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(193362, 0, 0, 1, 62, 91100, 33, 193817, 7, 'Sendrax - On gossip option 0 selected - credit 193817 to the invoker (70125 / 69910)'),
(193362, 0, 1, 0, 61, 0, 72, 0, 7, 'Sendrax - Linked - close gossip');
