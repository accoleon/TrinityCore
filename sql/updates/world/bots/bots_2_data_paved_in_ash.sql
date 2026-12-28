-- Paved in Ash (86735 Alliance, 86736 Horde): each civilian's gossip option gives the credit of its objective.
-- The options are in bots_2_data_silvermoon_hub_spawns.sql; Valeera Sanguinar's are in bots_2_data_valeera_reliquary_gossip_credit.sql.
-- Option ids and texts, and Magistrix Nizara's point: the Zygor guide's steps; her menu id is not known.

DELETE FROM `creature` WHERE `guid` IN (99412000);
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99412000, 240940, 0, 8509, -5277, 67.18, 1.57, 300);

UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=240940;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (239630, 239639, 239664, 239673, 240936, 240940, 248629);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (240940);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(240940, 10240940);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (10240940);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(10240940, 16777215);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (10240940);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`) VALUES
(10240940, 134014, 0, 'The Alliance will be staying here slightly longer than expected.', 1);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup` IN (38471, 38475, 38476, 38477, 38604, 40066, 10240940);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 38471, 2, 0, 0, 47, 0, 86735, 8, 0, '', 'Innkeeper Jovia - option while 86735 is in progress'),
(15, 38471, 2, 0, 0, 48, 0, 459708, 0, 0, '', 'Innkeeper Jovia - option until its objective is done'),
(15, 38471, 3, 0, 0, 47, 0, 86736, 8, 0, '', 'Innkeeper Jovia - option while 86736 is in progress'),
(15, 38471, 3, 0, 0, 48, 0, 459739, 0, 0, '', 'Innkeeper Jovia - option until its objective is done'),
(15, 38475, 1, 0, 0, 47, 0, 86735, 8, 0, '', 'Skymaster Skyles - option while 86735 is in progress'),
(15, 38475, 1, 0, 0, 48, 0, 459710, 0, 0, '', 'Skymaster Skyles - option until its objective is done'),
(15, 38475, 2, 0, 0, 47, 0, 86736, 8, 0, '', 'Skymaster Skyles - option while 86736 is in progress'),
(15, 38475, 2, 0, 0, 48, 0, 459741, 0, 0, '', 'Skymaster Skyles - option until its objective is done'),
(15, 38476, 1, 0, 0, 47, 0, 86735, 8, 0, '', 'Ceera - option while 86735 is in progress'),
(15, 38476, 1, 0, 0, 48, 0, 459711, 0, 0, '', 'Ceera - option until its objective is done'),
(15, 38476, 2, 0, 0, 47, 0, 86736, 8, 0, '', 'Ceera - option while 86736 is in progress'),
(15, 38476, 2, 0, 0, 48, 0, 459742, 0, 0, '', 'Ceera - option until its objective is done'),
(15, 38477, 1, 0, 0, 47, 0, 86735, 8, 0, '', 'Magistrix Narinth - option while 86735 is in progress'),
(15, 38477, 1, 0, 0, 48, 0, 459709, 0, 0, '', 'Magistrix Narinth - option until its objective is done'),
(15, 38477, 2, 0, 0, 47, 0, 86736, 8, 0, '', 'Magistrix Narinth - option while 86736 is in progress'),
(15, 38477, 2, 0, 0, 48, 0, 459740, 0, 0, '', 'Magistrix Narinth - option until its objective is done'),
(15, 38604, 0, 0, 0, 47, 0, 86735, 8, 0, '', 'Guard Captain Goldblade - option while 86735 is in progress'),
(15, 38604, 0, 0, 0, 48, 0, 459731, 0, 0, '', 'Guard Captain Goldblade - option until its objective is done'),
(15, 10240940, 0, 0, 0, 47, 0, 86736, 8, 0, '', 'Magistrix Nizara - option while 86736 is in progress'),
(15, 10240940, 0, 0, 0, 48, 0, 459743, 0, 0, '', 'Magistrix Nizara - option until its objective is done'),
(15, 40066, 0, 0, 0, 47, 0, 86735, 8, 0, '', 'General Amias Bellamy - option while 86735 is in progress'),
(15, 40066, 0, 0, 0, 48, 0, 464102, 0, 0, '', 'General Amias Bellamy - option until its objective is done'),
(15, 40066, 0, 0, 1, 47, 0, 86736, 8, 0, '', 'General Amias Bellamy - option while 86736 is in progress'),
(15, 40066, 0, 0, 1, 48, 0, 464103, 0, 0, '', 'General Amias Bellamy - option until its objective is done');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (239630, 239639, 239664, 239673, 240936, 240940, 248629);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(239630, 0, 0, 1, 62, 38471, 2, 72, 0, 0, 7, 0, 0, 'Innkeeper Jovia - On Gossip Select - Close Gossip'),
(239630, 0, 1, 0, 61, 0, 0, 33, 239630, 0, 7, 0, 0, 'Innkeeper Jovia - Linked - Credit Quest Objective'),
(239630, 0, 2, 3, 62, 38471, 3, 72, 0, 0, 7, 0, 0, 'Innkeeper Jovia - On Gossip Select - Close Gossip'),
(239630, 0, 3, 0, 61, 0, 0, 33, 239630, 0, 7, 0, 0, 'Innkeeper Jovia - Linked - Credit Quest Objective'),
(239639, 0, 0, 1, 62, 38475, 1, 72, 0, 0, 7, 0, 0, 'Skymaster Skyles - On Gossip Select - Close Gossip'),
(239639, 0, 1, 0, 61, 0, 0, 33, 239639, 0, 7, 0, 0, 'Skymaster Skyles - Linked - Credit Quest Objective'),
(239639, 0, 2, 3, 62, 38475, 2, 72, 0, 0, 7, 0, 0, 'Skymaster Skyles - On Gossip Select - Close Gossip'),
(239639, 0, 3, 0, 61, 0, 0, 33, 239639, 0, 7, 0, 0, 'Skymaster Skyles - Linked - Credit Quest Objective'),
(239664, 0, 0, 1, 62, 38476, 1, 72, 0, 0, 7, 0, 0, 'Ceera - On Gossip Select - Close Gossip'),
(239664, 0, 1, 0, 61, 0, 0, 33, 239664, 0, 7, 0, 0, 'Ceera - Linked - Credit Quest Objective'),
(239664, 0, 2, 3, 62, 38476, 2, 72, 0, 0, 7, 0, 0, 'Ceera - On Gossip Select - Close Gossip'),
(239664, 0, 3, 0, 61, 0, 0, 33, 239664, 0, 7, 0, 0, 'Ceera - Linked - Credit Quest Objective'),
(239673, 0, 0, 1, 62, 38477, 1, 72, 0, 0, 7, 0, 0, 'Magistrix Narinth - On Gossip Select - Close Gossip'),
(239673, 0, 1, 0, 61, 0, 0, 33, 239673, 0, 7, 0, 0, 'Magistrix Narinth - Linked - Credit Quest Objective'),
(239673, 0, 2, 3, 62, 38477, 2, 72, 0, 0, 7, 0, 0, 'Magistrix Narinth - On Gossip Select - Close Gossip'),
(239673, 0, 3, 0, 61, 0, 0, 33, 239673, 0, 7, 0, 0, 'Magistrix Narinth - Linked - Credit Quest Objective'),
(240936, 0, 0, 1, 62, 38604, 0, 72, 0, 0, 7, 0, 0, 'Guard Captain Goldblade - On Gossip Select - Close Gossip'),
(240936, 0, 1, 0, 61, 0, 0, 33, 240936, 0, 7, 0, 0, 'Guard Captain Goldblade - Linked - Credit Quest Objective'),
(240940, 0, 0, 1, 62, 10240940, 0, 72, 0, 0, 7, 0, 0, 'Magistrix Nizara - On Gossip Select - Close Gossip'),
(240940, 0, 1, 0, 61, 0, 0, 33, 240940, 0, 7, 0, 0, 'Magistrix Nizara - Linked - Credit Quest Objective'),
(248629, 0, 0, 1, 62, 40066, 0, 72, 0, 0, 7, 0, 0, 'General Amias Bellamy - On Gossip Select - Close Gossip'),
(248629, 0, 1, 0, 61, 0, 0, 33, 248629, 0, 7, 0, 0, 'General Amias Bellamy - Linked - Credit Quest Objective');
