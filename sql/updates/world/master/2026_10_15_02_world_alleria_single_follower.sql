-- Item 552: single Alleria. Follower 130919 (summoned per player by the upstream conversation) is the 48962 giver again;
-- undo the item-529 run 5/6 owner-clone rows for 126321 (migration 2026_10_14_05, applied, not edited).
DELETE FROM `creature_queststarter` WHERE `id` IN (130919, 126321);
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES (130919, 48962);
DELETE FROM `creature_questender` WHERE `id` = 126321;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 126321 AND `source_type` = 0;
DELETE FROM `creature_text` WHERE `CreatureID` = 126321;
UPDATE `creature_template` SET `AIName` = '' WHERE `entry` = 126321;

-- accept line 142599 on the follower
DELETE FROM `smart_scripts` WHERE `entryorguid` = 130919 AND `source_type` = 0 AND `id` = 4;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(130919, 0, 4, 0, 19, 0, 100, 0, 48962, 1, 0, 7, 'Alleria follower - on accept 48962 - say 142599');
DELETE FROM `creature_text` WHERE `CreatureID` = 130919;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `SoundPlayType`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(130919, 0, 0, 'We are ready to proceed. Stay on your guard, $p. We do not know what we might find inside.', 12, 0, 100, 0, 0, 94968, 0, 142599, 0, 'Alleria follower - accept 48962');
