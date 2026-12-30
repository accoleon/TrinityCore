-- One Adventurous Hatchling (89383): the lost Hawkstrider Fledgling at Stillwhisper Pond. The click casts Sending Home (1236659), which credits
-- the player; who has sent him home no longer sees him.
-- Place: quest_poi_points.

UPDATE `creature_template` SET `npcflag`=16777216, `unit_flags`=768 WHERE `entry`=243837;

DELETE FROM `creature` WHERE `guid` IN (99998603);
INSERT INTO `creature` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99998603, 243837, 7953, -4908, 21.4, 0, 60);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (243837);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(243837, 1236659, 1, 0);

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`) IN ((18, 243837, 1236659, 0), (32, 5, 243837, 0));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(18, 243837, 1236659, 0, 0, 47, 0, 89383, 8, 0, '', 0, 'Hawkstrider Fledgling: sent home while the quest is in progress'),
(32, 5, 243837, 0, 0, 47, 0, 89383, 8, 0, '', 0, 'Hawkstrider Fledgling: seen while the quest is in progress'),
(32, 5, 243837, 0, 0, 48, 0, 461433, 0, 0, '', 0, 'Hawkstrider Fledgling: seen until sent home');
