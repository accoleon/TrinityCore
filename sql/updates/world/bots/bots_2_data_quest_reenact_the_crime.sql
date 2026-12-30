-- Reenact the Crime (88977): the three Frozen Moments of Magister Meledor. Once the Arcane Timepiece has been used, the player sees them; a talk
-- with each credits its hidden objective, and each of those counts one moment as investigated. The echoes' conversations are not played.
-- Places: the guides' points; heights from the navmesh. The quest script's name is in bots_2_data_dberrors_residual_families.sql.

UPDATE `creature_template` SET `npcflag`=1, `unit_flags`=768, `AIName`='SmartAI' WHERE `entry` IN (240411, 240947, 240948);

DELETE FROM `creature` WHERE `guid` IN (99998604, 99998605, 99998606);
INSERT INTO `creature` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99998604, 240411, 7707.1, -3731.3, 23.74, 0, 60),
(99998605, 240947, 7734.7, -3651.3, 25.91, 0, 60),
(99998606, 240948, 7726, -3589.1, 37.14, 0, 60);

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`) IN ((32, 5, 240411, 0), (32, 5, 240947, 0), (32, 5, 240948, 0));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(32, 5, 240411, 0, 0, 47, 0, 88977, 8, 0, '', 0, 'Frozen Moment: seen while Reenact the Crime is in progress'),
(32, 5, 240411, 0, 0, 48, 0, 460819, 0, 1, '', 0, 'Frozen Moment: seen once the timepiece has been used'),
(32, 5, 240947, 0, 0, 47, 0, 88977, 8, 0, '', 0, 'Frozen Moment: seen while Reenact the Crime is in progress'),
(32, 5, 240947, 0, 0, 48, 0, 460819, 0, 1, '', 0, 'Frozen Moment: seen once the timepiece has been used'),
(32, 5, 240948, 0, 0, 47, 0, 88977, 8, 0, '', 0, 'Frozen Moment: seen while Reenact the Crime is in progress'),
(32, 5, 240948, 0, 0, 48, 0, 460819, 0, 1, '', 0, 'Frozen Moment: seen once the timepiece has been used');

DELETE FROM `smart_scripts` WHERE (`entryorguid`, `source_type`) IN ((240411, 0), (240947, 0), (240948, 0), (88977, 5));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `comment`) VALUES
(240411, 0, 0, 0, 64, 0, 0, 0, 0, 153, 0, 0, 7, 0, 'Magister Meledor - On Gossip Hello - Credit The Talk'),
(240947, 0, 0, 0, 64, 0, 0, 0, 0, 153, 0, 0, 7, 0, 'Magister Meledor - On Gossip Hello - Credit The Talk'),
(240948, 0, 0, 0, 64, 0, 0, 0, 0, 153, 0, 0, 7, 0, 'Magister Meledor - On Gossip Hello - Credit The Talk'),
(88977, 5, 0, 0, 48, 459712, 0, 0, 0, 33, 240526, 0, 7, 0, 'Reenact the Crime - Moment 1 Seen - Credit Frozen Moment Investigated'),
(88977, 5, 1, 0, 48, 459713, 0, 0, 0, 33, 240526, 0, 7, 0, 'Reenact the Crime - Moment 2 Seen - Credit Frozen Moment Investigated'),
(88977, 5, 2, 0, 48, 459714, 0, 0, 0, 33, 240526, 0, 7, 0, 'Reenact the Crime - Moment 3 Seen - Credit Frozen Moment Investigated');
