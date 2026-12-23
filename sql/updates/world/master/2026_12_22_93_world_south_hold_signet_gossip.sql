-- An ITEM and a MONSTER objective collected from friendly bodies: each body's gossip hello gives the shared kill
-- credit and the item, then despawns the body until it respawns. A click without the incomplete quest does nothing.

-- A body is talkable and runs its script.
UPDATE `creature_template` SET `AIName` = 'SmartAI', `npcflag` = `npcflag` | 1 WHERE `entry` IN (187516, 187518);

DELETE FROM `smart_scripts` WHERE `entryorguid` IN (187516, 187518) AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_chance`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(187516, 0, 0, 1, 64, 100, 33, 187516, 0, 7, 'South Hold Guardian - On gossip hello - Give the kill credit to the invoker'),
(187516, 0, 1, 2, 61, 100, 56, 191269, 1, 7, 'South Hold Guardian - Linked - Add the item to the invoker'),
(187516, 0, 2, 0, 61, 100, 41, 1, 20, 1, 'South Hold Guardian - Linked - Despawn and respawn after 20 seconds'),
(187518, 0, 0, 1, 64, 100, 33, 187516, 0, 7, 'South Hold Magus - On gossip hello - Give the kill credit to the invoker'),
(187518, 0, 1, 2, 61, 100, 56, 191269, 1, 7, 'South Hold Magus - Linked - Add the item to the invoker'),
(187518, 0, 2, 0, 61, 100, 41, 1, 20, 1, 'South Hold Magus - Linked - Despawn and respawn after 20 seconds');

-- The hello runs only while the invoker's quest is incomplete.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` IN (187516, 187518) AND `SourceId` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `Comment`) VALUES
(22, 1, 187516, 0, 47, 0, 66245, 8, 'Gossip hello - only while the invoker''s quest is incomplete'),
(22, 1, 187518, 0, 47, 0, 66245, 8, 'Gossip hello - only while the invoker''s quest is incomplete');
