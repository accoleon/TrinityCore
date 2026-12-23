-- Waking Shores, the chain after Chasing Sendrax 65997:
-- * Library of Alexstrasza 66000: spawns its starter gameobject 377499 "On the Origin of Draconic Species" (the
-- gameobject_queststarter row already exists).
-- * Future of the Flights 65998, Red in Tooth and Claw 65999, Library of Alexstrasza 66000 turn in to Ruby Egg Guardian
-- 190171 (spawned beside Sendrax 187406; it already starts A Last Hope 66001).
-- * A Last Hope 66001: spawns Sendrax 190269 at the ritual site with the gossip option 55259 "I am ready." that credits
-- objective 427620 ("Meet Sendrax by the ritual site", Type 0 monster, ObjectID 190269); it turns in to Majordomo
-- Selistra 186795, spawned at the Conservatory Outpost (her only other spawn is elsewhere in the zone).
-- * A Two for One Deal 70179 turns in to Apprentice Caretaker Zefren 194525 (who already starts it).
-- Ids: creature guids 99466423 (Sendrax 190269) and 99466424 (Majordomo Selistra 186795), gameobject guid 99466423,
-- gossip MenuID 91423 (above the live maxima and every id in sql/updates).
-- Library of Alexstrasza 66000 starter: On the Origin of Draconic Species 377499 (type 2 questgiver).
-- Sendrax 190269 at the ritual site.
-- Option shown while 66001 is incomplete (CONDITION_QUESTSTATE 47, mask 8).

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=91423 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 91423, 0, 0, 0, 47, 0, 66001, 8, 0, '', 'A Last Hope gossip: quest 66001 incomplete');

DELETE FROM `creature` WHERE `guid` IN (99466423, 99466424);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `npcflag`, `VerifiedBuild`) VALUES
(99466423, 190269, 2444, 13644, 13709, 4198.913, 167.46701, 51.467995, 5.4279737, 7200, 1, 67451),
(99466424, 186795, 2444, 13644, 14107, 3722.4758, 259.63196, 69.86608, 0.40706736, 7200, NULL, 67451);

DELETE FROM `creature_questender` WHERE `id` IN (186795, 190171, 194525);
INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(186795, 66001),
(190171, 65998),
(190171, 65999),
(190171, 66000),
(194525, 70179);

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=190269;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(190269, 91423);

DELETE FROM `gameobject` WHERE `guid`=99466423;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99466423, 377499, 2444, 13644, 13709, 4058.6704, 250.6, 55.0671, 1, 300, 255, 1);

DELETE FROM `gossip_menu` WHERE `MenuID`=91423;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(91423, 68);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=91423;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(91423, 55259, 0, 'I am ready.');

DELETE FROM `smart_scripts` WHERE `entryorguid`=190269 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(190269, 0, 0, 1, 62, 91423, 33, 190269, 7, 'On gossip option 0 selected - credit 190269 to the invoker (66001)'),
(190269, 0, 1, 0, 61, 0, 72, 0, 7, 'Linked - close gossip');
