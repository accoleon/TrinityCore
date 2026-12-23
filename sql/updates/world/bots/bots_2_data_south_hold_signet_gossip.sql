-- An ITEM and a MONSTER objective collected from friendly bodies: each body's gossip hello gives the shared kill
-- credit and the item, then despawns the body until it respawns. A click without the incomplete quest does nothing.
-- A body is talkable and runs its script.
-- The hello runs only while the invoker's quest is incomplete.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry` IN (187516, 187518);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 187516, 0, 0, 47, 0, 66245, 8, 0, '', 'Gossip hello - only while the invoker\'s quest is incomplete'),
(22, 1, 187518, 0, 0, 47, 0, 66245, 8, 0, '', 'Gossip hello - only while the invoker\'s quest is incomplete');

UPDATE `creature_template` SET `faction`=1665, `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=187516;
UPDATE `creature_template` SET `faction`=35, `npcflag`=1, `AIName`='SmartAI' WHERE `entry`=187518;

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (187516, 187518);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(187516, 0, 0, 1, 64, 33, 187516, 0, 7, 'South Hold Guardian - On gossip hello - Give the kill credit to the invoker'),
(187516, 0, 1, 2, 61, 56, 191269, 1, 7, 'South Hold Guardian - Linked - Add the item to the invoker'),
(187516, 0, 2, 0, 61, 41, 1, 20, 1, 'South Hold Guardian - Linked - Despawn and respawn after 20 seconds'),
(187518, 0, 0, 1, 64, 33, 187516, 0, 7, 'South Hold Magus - On gossip hello - Give the kill credit to the invoker'),
(187518, 0, 1, 2, 61, 56, 191269, 1, 7, 'South Hold Magus - Linked - Add the item to the invoker'),
(187518, 0, 2, 0, 61, 41, 1, 20, 1, 'South Hold Magus - Linked - Despawn and respawn after 20 seconds');
