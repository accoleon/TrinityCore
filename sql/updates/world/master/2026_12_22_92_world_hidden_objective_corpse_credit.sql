-- A quest with hidden per-body objectives beside a visible body counter is completable only when
-- each body has its own creature entry, is spawned, and credits both objectives on gossip hello.

-- The spawn at the point of the unspawned body carries that body's entry.
UPDATE `creature` SET `id` = 190247 WHERE `guid` = 99030940 AND `id` = 190442;

-- A body is talkable and runs its script.
UPDATE `creature_template` SET `AIName` = 'SmartAI', `npcflag` = `npcflag` | 1 WHERE `entry` = 190247;

-- Gossip hello gives the visible body credit, then, linked, the body's own hidden credit.
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (190247, 190440, 190442) AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_chance`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(190247, 0, 0, 1, 64, 100, 33, 191198, 7, 'Mangled Corpse - On gossip hello - Give the body credit to the invoker'),
(190247, 0, 1, 0, 61, 100, 33, 190247, 7, 'Mangled Corpse - Linked - Give the own-body credit to the invoker'),
(190440, 0, 0, 1, 64, 100, 33, 191198, 7, 'Mangled Corpse - On gossip hello - Give the body credit to the invoker'),
(190440, 0, 1, 0, 61, 100, 33, 190440, 7, 'Mangled Corpse - Linked - Give the own-body credit to the invoker'),
(190442, 0, 0, 1, 64, 100, 33, 191198, 7, 'Badly Injured Guardian - On gossip hello - Give the body credit to the invoker'),
(190442, 0, 1, 0, 61, 100, 33, 190442, 7, 'Badly Injured Guardian - Linked - Give the own-body credit to the invoker');

-- A body counts once: the hello runs only while the invoker holds the quest and the body's own objective is empty.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` IN (190247, 190440, 190442) AND `SourceId` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue3`, `Comment`) VALUES
(22, 1, 190247, 0, 48, 0, 427744, 0, 'Gossip hello - invoker has the quest and this body''s objective is empty'),
(22, 1, 190440, 0, 48, 0, 427745, 0, 'Gossip hello - invoker has the quest and this body''s objective is empty'),
(22, 1, 190442, 0, 48, 0, 427746, 0, 'Gossip hello - invoker has the quest and this body''s objective is empty');
