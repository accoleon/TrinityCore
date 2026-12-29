-- Realignment (65847): each Decay Infection used counts one destroyed infection beside its own objective, and the Ley Crystal at the
-- quest's point is focused by a click. An infection counts once for each player: its own objective is what the quest asks for besides
-- the three destroyed, so a second use of the same one is no credit.
UPDATE `gameobject_template` SET `AIName` = 'SmartGameObjectAI' WHERE `entry` IN (377917, 377919, 377920);
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (377917, 377919, 377920) AND `source_type` = 1;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(377917, 1, 0, 0, 64, 1, 33, 192521, 7, 'Decay Infection - On Use - Credit an Infection Destroyed'),
(377919, 1, 0, 0, 64, 1, 33, 192521, 7, 'Decay Infection - On Use - Credit an Infection Destroyed'),
(377920, 1, 0, 0, 64, 1, 33, 192521, 7, 'Decay Infection - On Use - Credit an Infection Destroyed');

UPDATE `creature_template` SET `npcflag` = 1, `AIName` = 'SmartAI' WHERE `entry` = 189779;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 189779 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(189779, 0, 0, 0, 64, 0, 33, 189774, 7, 'Ley Crystal - On Gossip Hello - Credit the Ley Line Focused');
DELETE FROM `creature` WHERE `guid` = 99402352;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `MovementType`) VALUES
(99402352, 189779, 2444, -3795, 3821, 127, 0, 120, 0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry` IN (377917, 377919, 377920) AND `SourceId`=1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 377917, 1, 0, 48, 0, 429018, 0, 0, '', 'Decay Infection - until this infection is destroyed'),
(22, 1, 377919, 1, 0, 48, 0, 429019, 0, 0, '', 'Decay Infection - until this infection is destroyed'),
(22, 1, 377920, 1, 0, 48, 0, 429020, 0, 0, '', 'Decay Infection - until this infection is destroyed');
