-- An item objective that becomes complete casts the kill credit spell of the quest's counting objective on the player
DELETE FROM `quest_objectives_completion_effect` WHERE `ObjectiveID` IN (446774, 446775, 446776);
INSERT INTO `quest_objectives_completion_effect` (`ObjectiveID`, `GameEventID`, `SpellID`, `ConversationID`, `UpdatePhaseShift`, `UpdateZoneAuras`) VALUES
(446774, NULL, 435462, NULL, 0, 0),
(446775, NULL, 435462, NULL, 0, 0),
(446776, NULL, 435462, NULL, 0, 0);

-- Each quest pile holds its own item only
DELETE FROM `gameobject_loot_template` WHERE `Entry` IN (423602, 423603) AND `ItemType` = 0 AND `Item` = 215177;

-- The underwater pile stands on the lake bed: the map height at its point
UPDATE `gameobject` SET `position_z` = -13.15 WHERE `guid` = 99530431 AND `id` = 423596;
