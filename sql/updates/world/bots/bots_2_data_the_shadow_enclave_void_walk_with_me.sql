-- Void Walk With Me (86636), Eversong Woods: a solo story visit of The Shadow Enclave (map 2952, difficulty 208).
-- The fog wall "Enter Delve" (212407) at the end of the cave takes a player who has the quest, also complete and not turned in,
-- into the delve (npc_enter_delve). Arriving in the area gives "Deathholme Delve entered"; opening the Delvers' Supplies (207283)
-- the credit 220749; a role picked from Valeera Sanguinar's (248567) gossip the combat role, whose client frame the server has no
-- trait data for; Lord Antenorian (246717) his kill and the Stolen Knowledge (253153). A Leave Delve portal and, after the boss,
-- the Leave-O-Bot lead out.
-- Points: the entry, the boss and the exit are the sniffed ones of the DoomCore delve scripts (third-party-cores/stefalwow,
-- src/server/scripts/Custom/DoomcoreCustom/Delves); the supplies, the Darkcallers, the Void Focuses, Antenorian's Devoted and the
-- cultists' places are the map points of the RestedXP delve guide. Estimates: which cultist stands at which of those places, the
-- second and third creature of a place, the portals, every orientation but the boss's, and the boss's health for one player.
-- Heights are the navmesh's.

UPDATE `creature_template` SET `faction`=16 WHERE `entry` IN (246348, 246352, 246354, 246357, 246359, 250275);
UPDATE `creature_template` SET `faction`=35, `npcflag`=1, `AIName`='SmartAI', `ScriptName`='' WHERE `entry`=207283;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=4898 WHERE `Entry` IN (246354, 246359) AND `DifficultyID`=0;
DELETE FROM `creature_template_difficulty` WHERE `Entry`=246717;
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthModifier`, `CreatureDifficultyID`, `TypeFlags`, `TypeFlags2`, `LootID`) VALUES
(246717, 0, 4898, 10, 326248, 2097256, 128, 246717),
(246717, 208, 4898, 6, 326248, 2097256, 128, 246717);

DELETE FROM `creature` WHERE `guid` BETWEEN 99992300 AND 99992339;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99992300, 248567, 2952, 16594, 16594, '208', 0, -34, 139, 255.9, 5.3, 7200, 0, 0),
(99992301, 207283, 2952, 16594, 16594, '208', 0, -30.574, 134.572, 255.5, 2.2, 7200, 0, 0),
(99992302, 250266, 2952, 16594, 16594, '208', 0, -12, 75, 219.4, 0, 7200, 0, 0),
(99992303, 250266, 2952, 16594, 16594, '208', 0, -5, 75, 219.4, 0, 7200, 0, 0),
(99992304, 250242, 2952, 16594, 16594, '208', 0, -89.638, 10.096, 200.9, 1.2, 7200, 0, 0),
(99992305, 251899, 2952, 16594, 16594, '208', 0, -41.982, -142.601, 209.3, 1.0, 7200, 0, 0),
(99992306, 251898, 2952, 16594, 16594, '208', 0, 80.516, -129.698, 208.6, 2.4, 7200, 0, 0),
(99992307, 250275, 2952, 16594, 16594, '208', 0, 139.028, -46.001, 215.6, 1.3, 7200, 0, 0),
(99992308, 250275, 2952, 16594, 16594, '208', 0, 142.5, -43, 215.5, 1.3, 7200, 0, 0),
(99992309, 250275, 2952, 16594, 16594, '208', 0, 136, -42, 215.2, 1.3, 7200, 0, 0),
(99992310, 246717, 2952, 16594, 16594, '208', 0, 127.458, -56.413, 215.583, 5.563, 604800, 0, 0),
(99992311, 246352, 2952, 16594, 16594, '208', 0, -19.074, 90.205, 219.1, 1.5, 7200, 0, 0),
(99992312, 246352, 2952, 16594, 16594, '208', 0, 62.576, 158.17, 238.6, 3.1, 7200, 0, 0),
(99992313, 246354, 2952, 16594, 16594, '208', 0, 71.73, 120.703, 231.6, 1.6, 7200, 0, 0),
(99992314, 246348, 2952, 16594, 16594, '208', 0, 43.118, 129.949, 219.8, 0.5, 7200, 0, 0),
(99992315, 246352, 2952, 16594, 16594, '208', 0, -89.822, 35.695, 201.1, 1.2, 7200, 0, 0),
(99992316, 246348, 2952, 16594, 16594, '208', 0, -74.366, 1.402, 201.9, 1.5, 7200, 0, 0),
(99992317, 246359, 2952, 16594, 16594, '208', 0, 44.038, -69.737, 208.3, 2.4, 7200, 0, 0),
(99992318, 246352, 2952, 16594, 16594, '208', 0, -32.736, -79.811, 208.1, 1.4, 7200, 0, 0),
(99992319, 246348, 2952, 16594, 16594, '208', 0, -44.834, -149.018, 209.4, 1.0, 7200, 0, 0),
(99992320, 246354, 2952, 16594, 16594, '208', 0, 25.132, -172.823, 209.5, 2.9, 7200, 0, 0),
(99992321, 246357, 2952, 16594, 16594, '208', 0, 88.566, -134.804, 208.9, 2.4, 7200, 0, 0),
(99992322, 246359, 2952, 16594, 16594, '208', 0, 102.09, -81.605, 213.0, 4.0, 7200, 0, 0),
(99992323, 246352, 2952, 16594, 16594, '208', 0, -22.754, 77.095, 216.4, 1.2, 7200, 0, 0),
(99992324, 246357, 2952, 16594, 16594, '208', 0, 72.742, 43.285, 217.5, 2.9, 7200, 0, 0),
(99992325, 246352, 2952, 16594, 16594, '208', 0, 157.336, 49.15, 207.9, 2.9, 7200, 0, 0),
(99992326, 246359, 2952, 16594, 16594, '208', 0, 197.816, 52.255, 212.8, 3.1, 7200, 0, 0),
(99992327, 246348, 2952, 16594, 16594, '208', 0, 194.734, 18.514, 211.9, 1.6, 7200, 0, 0),
(99992328, 246354, 2952, 16594, 16594, '208', 0, 148.826, -18.263, 210.9, 0.7, 7200, 0, 0),
(99992339, 212407, 0, 15968, 0, '0', 0, 4744, -4149, 22.4, 0.62, 30, 0, 0);

DELETE FROM `gameobject` WHERE `guid` IN (99940300, 99940301);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99940300, 408227, 2952, 16594, 16594, '208', -8, 239.5, 267.2, 3.678, 0.964246, -0.265010, 120, 255, 1),
(99940301, 408227, 2952, 16594, 16594, '208', 152, -65, 218.2, 2.79, 0.984589, 0.174886, 120, 255, 1);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=207283 AND `id`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(207283, 0, 0, 0, 64, 0, 33, 220749, 7, 'Delvers'' Supplies - On Gossip Hello - Quest Credit ''Open the Delvers'' Supplies''');

DELETE FROM `npc_text` WHERE `ID`=10212407;
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`) VALUES
(10212407, 1, 296637);

-- The combat roles of the companion: each option carries the spell of the role in Valeera's trait tree (1168).
DELETE FROM `creature_template_gossip` WHERE `CreatureID`=248567;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(248567, 10248567);
DELETE FROM `gossip_menu` WHERE `MenuID`=10248567;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(10248567, 16777215);
DELETE FROM `gossip_menu_option` WHERE `MenuID`=10248567;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `SpellID`) VALUES
(10248567, -63633152, 0, 'Fight as a damage dealer.', 1249646),
(10248567, -63633153, 1, 'Fight as a healer.', 1250821),
(10248567, -63633154, 2, 'Fight as a tank.', 1251118);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10248567;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(15, 10248567, 0, 0, 0, 48, 0, 472361, 0, 1, 0, 'Valeera Sanguinar - role option once the Delvers'' Supplies are opened'),
(15, 10248567, 0, 0, 0, 48, 0, 472362, 0, 0, 0, 'Valeera Sanguinar - role option while no role is chosen'),
(15, 10248567, 1, 0, 0, 48, 0, 472361, 0, 1, 0, 'Valeera Sanguinar - role option once the Delvers'' Supplies are opened'),
(15, 10248567, 1, 0, 0, 48, 0, 472362, 0, 0, 0, 'Valeera Sanguinar - role option while no role is chosen'),
(15, 10248567, 2, 0, 0, 48, 0, 472361, 0, 1, 0, 'Valeera Sanguinar - role option once the Delvers'' Supplies are opened'),
(15, 10248567, 2, 0, 0, 48, 0, 472362, 0, 0, 0, 'Valeera Sanguinar - role option while no role is chosen');

-- A player who dies inside is a ghost at the entry of the delve.
DELETE FROM `world_safe_locs` WHERE `ID`=99992300;
INSERT INTO `world_safe_locs` (`ID`, `MapID`, `LocX`, `LocY`, `LocZ`, `Facing`, `Comment`) VALUES
(99992300, 2952, -17.399, 233.831, 265.446, 210.7, 'The Shadow Enclave - Entrance');
DELETE FROM `graveyard_zone` WHERE `ID`=99992300;
INSERT INTO `graveyard_zone` (`ID`, `GhostZone`, `Comment`) VALUES
(99992300, 16594, 'The Shadow Enclave - Entrance');
