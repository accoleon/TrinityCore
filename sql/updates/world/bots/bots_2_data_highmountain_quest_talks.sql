-- Highmountain quests done by picking an option of a creature's gossip menu.
-- Rock Troll in a Hard Place (39381): Navarrogg (96286) holds menu 18673, whose option is the quest's credit (his script
-- rows are in bots_2_data_six_maps_smart_scripts.sql).

UPDATE `creature_template` SET `npcflag`=`npcflag`|1 WHERE `entry`=96286;

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (96286);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(96286, 18673);

UPDATE `gossip_menu_option` SET `GossipOptionID`=44308 WHERE `MenuID`=18673 AND `OptionID`=0;

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceEntry`=0 AND `SourceGroup` IN (18673);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `Comment`) VALUES
(15, 18673, 0, 0, 0, 47, 0, 39381, 8, 0, 'Navarrogg shows option 0 while quest 39381 is incomplete');
