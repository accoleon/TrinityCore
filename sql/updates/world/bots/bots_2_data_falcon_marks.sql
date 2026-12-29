-- A Sight For Sore Eyes (38646): Granny's Flare Grenades 127030 cast 186052 Marking Target, whose only effect is a dummy aura. The spell is
-- for the Black Rook Falcons 93064 and 94009. Its hit credits objective 278271 (monster 93999) to the player who threw it; the marked falcon
-- can no longer be attacked, scatters after 3 s and is back after 30 s, so one falcon counts once. The rows of 94009 stand in
-- bots_2_data_six_maps_smart_scripts.sql, which owns that creature's script.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=17 AND `SourceGroup`=0 AND `SourceEntry`=186052;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(17, 0, 186052, 0, 0, 31, 1, 3, 93064, 0, '', 'Marking Target - target Black Rook Falcon'),
(17, 0, 186052, 0, 1, 31, 1, 3, 94009, 0, '', 'Marking Target - target Black Rook Falcon');

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=93064;

DELETE FROM `smart_scripts` WHERE `entryorguid`=93064 AND `source_type`=0 AND `id` IN (0, 1, 2);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_flags`, `event_param1`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(93064, 0, 0, 1, 8, 1, 186052, 33, 93999, 0, 7, 'Black Rook Falcon - On Spellhit Marking Target - Quest Credit to Invoker'),
(93064, 0, 1, 2, 61, 0, 0, 144, 1, 0, 1, 'Black Rook Falcon - Linked - Set Immune to Players'),
(93064, 0, 2, 0, 61, 0, 0, 41, 3000, 30, 1, 'Black Rook Falcon - Linked - Despawn after 3 s, respawn 30 s');
