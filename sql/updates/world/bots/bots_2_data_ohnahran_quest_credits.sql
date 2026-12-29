-- Ohn'ahran Plains: the talks, clicks and arrivals whose credit no other row gives.
-- Toward the City (65803), Maruukai (65806): Scout Tomul's option meets the caravan; coming to its two stops credits them. The caravan
-- itself does not travel.
-- Release the Hounds (65954): Batu and Sarnai each give their collar once.
-- Food or Floof (65902): the hoppers are released by a click beside Theramus.
-- Eagle-itarian (66256): a click breaks an Ohuna Binding Totem and frees one Child of Ohn'ahra.
-- The Primalist Front (66331): the reports of Belika, Boku, Ohn Seshteng and Merithra are options; Seshteng's flight is not played.
-- With the Wind at Our Backs (66344): Gerithus sets the player down at Shady Sanctuary, where his flight ends.
-- Saving Centaur (69094): a click rescues each villager, the two under a beam once it is moved.
-- Homeward Hound (69095): coming to Healer Selbekh in Maruukai credits the ride; Taivan does not carry the player.
-- Bloodlines, Sweets, and Teerai (70739): Hearthkeeper Erden credits a player beside her who carries the tart bought from her.
-- Options whose menu the world data lacks carry the guides' option ids and texts. Estimates: the ranges of the arrivals.

UPDATE `creature_template` SET `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry` IN (191325, 191343);
UPDATE `creature_template` SET `faction`=35, `npcflag`=1, `AIName`='SmartAI' WHERE `entry` IN (186970, 187067, 187841, 189599, 191480, 196009, 196180, 196187);
UPDATE `creature_template` SET `faction`=35, `unit_flags`=33554432, `AIName`='SmartAI' WHERE `entry` IN (193602, 198259, 198262);

DELETE FROM `creature` WHERE `guid` IN (99989300, 99989301, 99989302, 99989303, 99989304);
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99989300, 186970, 2444, -1840, 4942, 62.5, 0, 60),
(99989301, 198259, 2444, -178, 1090, 371, 0, 60),
(99989302, 198262, 2444, -574, 2166, 435.5, 0, 60),
(99989303, 193602, 2444, -598, 2190, 435.7, 0, 60),
(99989304, 189599, 2444, -624, 4881, 62.8, 5.9, 120);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (189599, 189697);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(189599, 10189599),
(189697, 10189697);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (10189599, 10189697);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(10189599, 16777215),
(10189697, 16777215);
DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (10189599, 10189697);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`) VALUES
(10189599, 55241, 0, 'Show me what you see.', 1),
(10189697, 54859, 0, 'I''m ready to go.', 1);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (186175, 186970, 187067, 187841, 189599, 189697, 191325, 191343, 191480, 191485, 193602, 196009, 196175, 196179, 196180, 196187, 198259, 198262);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(191485, 0, 10, 11, 62, 27883, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Scout Tomul - On option - Close gossip'),
(191485, 0, 11, 0, 61, 0, 0, 0, 0, 0, 33, 190702, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Scout Tomul - Linked - Credit'),
(198259, 0, 0, 0, 10, 2, 25, 0, 0, 1, 33, 198259, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'First stop - Player within 25 yd - Credit'),
(198262, 0, 0, 0, 10, 2, 25, 0, 0, 1, 33, 198262, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Maruukai - Player within 25 yd - Credit'),
(187841, 0, 0, 1, 64, 0, 0, 0, 0, 0, 56, 191540, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Batu - On gossip hello - Give the item'),
(187841, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 189882, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Batu - Linked - Credit'),
(187067, 0, 0, 1, 64, 0, 0, 0, 0, 0, 56, 191539, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Sarnai - On gossip hello - Give the item'),
(187067, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 189882, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Sarnai - Linked - Credit'),
(186970, 0, 0, 0, 64, 0, 0, 0, 0, 0, 33, 186970, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Glade hoppers - On gossip hello - Credit'),
(191480, 0, 0, 1, 64, 0, 0, 0, 0, 0, 33, 191515, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Ohuna Binding Totem - On gossip hello - Credit'),
(191480, 0, 1, 0, 61, 0, 0, 0, 0, 0, 41, 1000, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Ohuna Binding Totem - Linked - Despawn'),
(186175, 0, 10, 11, 62, 28291, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Belika - On option - Close gossip'),
(186175, 0, 11, 0, 61, 0, 0, 0, 0, 0, 33, 191333, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Belika - Linked - Credit'),
(191325, 0, 0, 1, 62, 28300, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Boku - On option - Close gossip'),
(191325, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 191325, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Boku - Linked - Credit'),
(191343, 0, 0, 1, 62, 28301, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Ohn Seshteng - On option - Close gossip'),
(191343, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 191343, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Ohn Seshteng - Linked - Credit'),
(189599, 0, 0, 1, 62, 10189599, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Merithra - On option - Close gossip'),
(189599, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 188601, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Merithra - Linked - Credit'),
(189697, 0, 10, 11, 62, 10189697, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Gerithus - On option - Close gossip'),
(189697, 0, 11, 12, 61, 0, 0, 0, 0, 0, 33, 190948, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Gerithus - Linked - Credit'),
(189697, 0, 12, 0, 61, 0, 0, 0, 0, 0, 62, 2444, 0, 0, 0, 0, 0, 7, -1497, 4675, 159.4, 0.6, 'Gerithus - Linked - Carry the player'),
(196009, 0, 0, 1, 64, 0, 0, 0, 0, 0, 33, 193600, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Weaver Daavu - On gossip hello - Credit'),
(196009, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 197202, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Weaver Daavu - Linked - Credit'),
(196175, 0, 0, 1, 64, 0, 0, 0, 0, 0, 33, 196026, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Smith Gaan - On gossip hello - Credit'),
(196175, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 197202, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Smith Gaan - Linked - Credit'),
(196179, 0, 0, 1, 64, 0, 0, 0, 0, 0, 33, 196028, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Leatherworker Tukhtai - On gossip hello - Credit'),
(196179, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 197202, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Leatherworker Tukhtai - Linked - Credit'),
(196180, 0, 0, 1, 64, 0, 0, 0, 0, 0, 33, 196030, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Weaver Sagaa - On gossip hello - Credit'),
(196180, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 197202, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Weaver Sagaa - Linked - Credit'),
(196187, 0, 0, 1, 64, 0, 0, 0, 0, 0, 33, 196148, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Fletcher Nisekh - On gossip hello - Credit'),
(196187, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 197202, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Fletcher Nisekh - Linked - Credit'),
(193602, 0, 0, 0, 10, 2, 25, 0, 0, 1, 33, 193602, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Taivan in Maruukai - Player within 25 yd - Credit'),
(191485, 0, 0, 0, 64, 0, 0, 0, 0, 0, 33, 191485, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Scout Tomul - On gossip hello - Credit'),
(191485, 0, 1, 2, 62, 191485, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Scout Tomul - On option - Speak'),
(191485, 0, 2, 0, 61, 0, 0, 0, 0, 0, 33, 200419, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Scout Tomul - Linked - Credit'),
(186175, 0, 0, 0, 64, 0, 0, 0, 0, 0, 33, 186175, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Belika - On gossip hello - Credit'),
(189697, 0, 0, 0, 64, 0, 0, 0, 0, 0, 33, 189697, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Gerithus - On gossip hello - Credit');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=14 AND `SourceGroup`=191485 AND `SourceEntry`=191485 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=198259 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=198262 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=187841 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=187067 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=186970 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=191480 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=28291 AND `SourceEntry`=0 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=28300 AND `SourceEntry`=0 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=28301 AND `SourceEntry`=0 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10189599 AND `SourceEntry`=0 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10189697 AND `SourceEntry`=0 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=196009 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=196175 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=196179 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=196180 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=196187 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=193602 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=17 AND `SourceGroup`=0 AND `SourceEntry`=369467 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(14, 191485, 191485, 0, 0, 48, 0, 423553, 0, 0, 1, '', 'Scout Tomul - the caravan option comes first while Meet with the caravan is open'),
(22, 1, 198259, 0, 0, 9, 0, 65803, 0, 0, 0, '', 'First stop - while Toward the City is taken'),
(22, 1, 198262, 0, 0, 9, 0, 65806, 0, 0, 0, '', 'Maruukai - while the quest is taken'),
(22, 1, 187841, 0, 0, 48, 0, 424201, 0, 0, 0, '', 'Batu - until his collar is taken'),
(22, 1, 187067, 0, 0, 48, 0, 424200, 0, 0, 0, '', 'Sarnai - until her collar is taken'),
(22, 1, 186970, 0, 0, 48, 0, 423787, 0, 1, 0, '', 'Glade hoppers - once Theramus is fed'),
(22, 1, 191480, 0, 0, 9, 0, 66256, 0, 0, 0, '', 'Ohuna Binding Totem - while the quest is taken'),
(22, 1, 191480, 0, 0, 48, 0, 424150, 0, 6, 1, '', 'Ohuna Binding Totem - until six are freed'),
(15, 28291, 0, 0, 0, 48, 0, 428349, 0, 0, 0, '', 'Belika - until her report is heard'),
(15, 28300, 0, 0, 0, 48, 0, 428348, 0, 0, 0, '', 'Boku - until his report is heard'),
(15, 28301, 0, 0, 0, 48, 0, 428350, 0, 0, 0, '', 'Ohn Seshteng - until his report is heard'),
(15, 10189599, 0, 0, 0, 48, 0, 428348, 0, 1, 0, '', 'Merithra - after Boku''s report'),
(15, 10189599, 0, 0, 0, 48, 0, 428349, 0, 1, 0, '', 'Merithra - after Belika''s report'),
(15, 10189599, 0, 0, 0, 48, 0, 428350, 0, 1, 0, '', 'Merithra - after Ohn Seshteng''s report'),
(15, 10189599, 0, 0, 0, 48, 0, 428351, 0, 0, 0, '', 'Merithra - until she has shown it'),
(15, 10189697, 0, 0, 0, 48, 0, 427268, 0, 0, 0, '', 'Gerithus - until the flight'),
(22, 1, 196009, 0, 0, 48, 0, 429296, 0, 1, 0, '', 'Weaver Daavu - once the beam is moved'),
(22, 1, 196009, 0, 0, 48, 0, 430793, 0, 0, 0, '', 'Weaver Daavu - until rescued'),
(22, 1, 196175, 0, 0, 48, 0, 430793, 0, 1, 0, '', 'Smith Gaan - after Weaver Daavu'),
(22, 1, 196175, 0, 0, 48, 0, 429520, 0, 0, 0, '', 'Smith Gaan - until rescued'),
(22, 1, 196179, 0, 0, 48, 0, 430793, 0, 1, 0, '', 'Leatherworker Tukhtai - after Weaver Daavu'),
(22, 1, 196179, 0, 0, 48, 0, 430858, 0, 0, 0, '', 'Leatherworker Tukhtai - until rescued'),
(22, 1, 196180, 0, 0, 48, 0, 430960, 0, 1, 0, '', 'Weaver Sagaa - once the beam is moved'),
(22, 1, 196180, 0, 0, 48, 0, 430859, 0, 0, 0, '', 'Weaver Sagaa - until rescued'),
(22, 1, 196187, 0, 0, 48, 0, 430961, 0, 1, 0, '', 'Fletcher Nisekh - once the beam is moved'),
(22, 1, 196187, 0, 0, 48, 0, 430932, 0, 0, 0, '', 'Fletcher Nisekh - until rescued'),
(22, 1, 193602, 0, 0, 48, 0, 430934, 0, 1, 0, '', 'Taivan in Maruukai - after the talk with him'),
(17, 0, 369467, 0, 0, 2, 0, 199918, 1, 0, 0, '', 'Honey Plum Tart purchased - the caster carries the tart'),
(17, 0, 369467, 0, 0, 48, 0, 431128, 0, 0, 0, '', 'Honey Plum Tart purchased - until credited');
