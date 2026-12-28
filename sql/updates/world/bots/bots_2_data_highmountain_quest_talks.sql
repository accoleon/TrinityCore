-- Highmountain quests done by picking an option of a creature's gossip menu.
-- Rock Troll in a Hard Place (39381): Navarrogg (96286) holds menu 18673, whose option is the quest's credit (his script
-- rows are in bots_2_data_six_maps_smart_scripts.sql).
-- That Guy in the Costume (40244): Tamara Sigmund (94973), the flight master at Nesingwary's camp, holds menu 18943, whose
-- option gives the quest's optional objective and starts the flight to Shipwreck Cove (TaxiPath 5598).

UPDATE `creature_template` SET `npcflag`=`npcflag`|1 WHERE `entry`=96286;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=94973;

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (94973, 96286);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(94973, 18943),
(96286, 18673);

UPDATE `gossip_menu_option` SET `GossipOptionID`=44308 WHERE `MenuID`=18673 AND `OptionID`=0;
UPDATE `gossip_menu_option` SET `GossipOptionID`=44837 WHERE `MenuID`=18943 AND `OptionID`=0;

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceEntry`=0 AND `SourceGroup` IN (18673, 18943);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `Comment`) VALUES
(15, 18673, 0, 0, 0, 47, 0, 39381, 8, 0, 'Navarrogg shows option 0 while quest 39381 is incomplete'),
(15, 18943, 0, 0, 0, 47, 0, 40244, 10, 0, 'Tamara Sigmund shows option 0 while quest 40244 is in the log');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=94973;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(94973, 0, 0, 1, 62, 18943, 72, 0, 0, 7, 'Tamara Sigmund - On gossip option 0 selected - Close gossip'),
(94973, 0, 1, 2, 61, 0, 33, 94973, 0, 7, 'Tamara Sigmund - Linked - Quest credit \'That Guy in the Costume\''),
(94973, 0, 2, 0, 61, 0, 52, 5598, 0, 7, 'Tamara Sigmund - Linked - Start the flight to Shipwreck Cove');
