-- Zul'Aman campaign, the end: Conduit Crisis (86687) and the way to the arena of Clear de Way (91001).
-- Each of the four loa areas has three Void Conduits, destroyed by the channel their click starts; the spell gives the credit.
-- Estimates: the conduits stand 8 yd around the point the guide names for each area, at terrain height, those of Jan'alai on the platform's floor; they return after 30 s.
-- The arrival radius of Clear de Way (20 yd) is an estimate as well.

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`) IN ((18, 244880, 1236325, 0), (18, 244881, 1235619, 0), (18, 244882, 1235609, 0), (18, 244883, 1235618, 0), (22, 1, 240034, 0));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `Comment`) VALUES
(18, 244881, 1235619, 0, 0, 47, 0, 86687, 8, 0, 'Void Conduit near Jan\'alai - destroyed only on quest 86687'),
(18, 244883, 1235618, 0, 0, 47, 0, 86687, 8, 0, 'Void Conduit near Halazzi - destroyed only on quest 86687'),
(18, 244882, 1235609, 0, 0, 47, 0, 86687, 8, 0, 'Void Conduit near Akil\'zon - destroyed only on quest 86687'),
(18, 244880, 1236325, 0, 0, 47, 0, 86687, 8, 0, 'Void Conduit near Nalorakk - destroyed only on quest 86687'),
(22, 1, 240034, 0, 0, 47, 0, 91001, 8, 0, 'Zul\'jarra - arrival credit only on quest 91001');

DELETE FROM `creature` WHERE `guid` IN (99864030, 99864031, 99864032, 99864033, 99864034, 99864035, 99864036, 99864037, 99864038, 99864039, 99864040, 99864041);
INSERT INTO `creature` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99864030, 244881, 4038.01, -5776.3, 468.6, 0, 30),
(99864031, 244881, 4031.08, -5788.3, 468.6, 0, 30),
(99864032, 244881, 4044.94, -5788.3, 468.6, 0, 30),
(99864033, 244883, 3801.13, -5710.96, 435.6, 0, 30),
(99864034, 244883, 3794.2, -5722.96, 435.4, 0, 30),
(99864035, 244883, 3808.06, -5722.96, 435.4, 0, 30),
(99864036, 244882, 3495.04, -5812.99, 435.1, 0, 30),
(99864037, 244882, 3488.11, -5824.99, 433.4, 0, 30),
(99864038, 244882, 3501.97, -5824.99, 435.1, 0, 30),
(99864039, 244880, 3474.76, -6076.12, 434.4, 0, 30),
(99864040, 244880, 3467.83, -6088.12, 434.0, 0, 30),
(99864041, 244880, 3481.69, -6088.12, 434.4, 0, 30);

UPDATE `creature_template` SET `npcflag`=16777216, `AIName`='SmartAI' WHERE `entry` IN (244880, 244881, 244882, 244883);
UPDATE `creature_template` SET `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry` IN (240034);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (244880, 244881, 244882, 244883);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(244881, 1235619, 1, 0),
(244883, 1235618, 1, 0),
(244882, 1235609, 1, 0),
(244880, 1236325, 1, 0);

DELETE FROM `quest_template_addon` WHERE `ID` IN (86692, 91001);
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`) VALUES
(91001, 86687),
(86692, 91001);

DELETE FROM `smart_scripts` WHERE (`entryorguid`, `source_type`) IN ((240034, 0), (244880, 0), (244881, 0), (244882, 0), (244883, 0));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(244881, 0, 0, 0, 73, 0, 0, 0, 0, 0, 41, 3000, 0, 1, 'Void Conduit near Jan\'alai - On spell click - Despawn after the channel'),
(244883, 0, 0, 0, 73, 0, 0, 0, 0, 0, 41, 3000, 0, 1, 'Void Conduit near Halazzi - On spell click - Despawn after the channel'),
(244882, 0, 0, 0, 73, 0, 0, 0, 0, 0, 41, 3000, 0, 1, 'Void Conduit near Akil\'zon - On spell click - Despawn after the channel'),
(244880, 0, 0, 0, 73, 0, 0, 0, 0, 0, 41, 3000, 0, 1, 'Void Conduit near Nalorakk - On spell click - Despawn after the channel'),
(240034, 0, 0, 0, 10, 1, 20, 1000, 1000, 1, 33, 249415, 0, 7, 'Zul\'jarra - A player on quest 91001 within 20 yd - Arrival credit'),
(240034, 0, 1, 2, 62, 10240034, 0, 0, 0, 0, 72, 0, 0, 7, 'Zul\'jarra - On gossip option 0 - Close gossip'),
(240034, 0, 2, 0, 61, 0, 0, 0, 0, 0, 33, 249419, 0, 7, 'Zul\'jarra - On link - Credit of quest 86692');
