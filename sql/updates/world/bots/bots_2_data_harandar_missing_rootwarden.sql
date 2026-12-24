-- Harandar campaign: The Missing Rootwarden. Ruia's three notes, found one after the other.
DELETE FROM `quest_template_addon` WHERE `ID` = 94677;
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`, `ExclusiveGroup`) VALUES
(94677, 86865, -86866);

-- The storage in Har'alnor's den, the scroll by the campfire below it and the scroll on the round platform west of it.
DELETE FROM `gameobject` WHERE `guid` IN (99910601, 99910602, 99910603);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnDifficulties`, `PhaseId`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99910601, 620318, 2694, '0', 0, -739.9, 1233.8, 1290.4, 0, 0, 0, 0, 1, 30, 255, 1),
(99910602, 620497, 2694, '0', 0, -757.1, 1082.4, 1271.5, 0, 0, 0, 0, 1, 30, 255, 1),
(99910603, 620498, 2694, '0', 0, -882.3, 1273.2, 1303.1, 0, 0, 0, 0, 1, 30, 255, 1);

DELETE FROM `gameobject_loot_template` WHERE `Entry` IN (138737, 138739, 138740);
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(138737, 0, 265818, 100, 0, 1, 0, 1, 1, 'Ruia''s Storage - Ruia''s Musings, Part 1'),
(138739, 0, 265819, 100, 0, 1, 0, 1, 1, 'Ruia''s Musings - Ruia''s Musings, Part 2'),
(138740, 0, 265820, 100, 0, 1, 0, 1, 1, 'Ruia''s Musings - Ruia''s Musings, Part 3');

UPDATE `gameobject_template` SET `AIName` = '' WHERE `entry` IN (620318, 620497, 620498);
DELETE FROM `smart_scripts` WHERE `source_type` = 1 AND `entryorguid` IN (620318, 620497, 620498);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceId` = 1 AND `SourceEntry` IN (620318, 620497, 620498);

-- A note stays in sight until its pages are taken. Opening it casts its own kill credit.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 32 AND `SourceGroup` = 8 AND `SourceEntry` IN (620318, 620497, 620498);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(32, 8, 620318, 0, 0, 48, 0, 469057, 0, 0, '', 0, 'Ruia''s Storage - seen while no note is found'),
(32, 8, 620318, 0, 1, 48, 0, 469057, 0, 1, '', 0, 'Ruia''s Storage - or seen once opened'),
(32, 8, 620318, 0, 1, 2, 0, 265818, 1, 1, '', 1, 'Ruia''s Storage - until part 1 is taken'),
(32, 8, 620497, 0, 0, 48, 0, 469058, 0, 1, '', 0, 'Ruia''s Musings - seen while one note is found'),
(32, 8, 620497, 0, 1, 48, 0, 469058, 0, 2, '', 0, 'Ruia''s Musings - or seen once opened'),
(32, 8, 620497, 0, 1, 2, 0, 265819, 1, 1, '', 1, 'Ruia''s Musings - until part 2 is taken'),
(32, 8, 620498, 0, 0, 48, 0, 469085, 0, 2, '', 0, 'Ruia''s Musings - seen while two notes are found'),
(32, 8, 620498, 0, 1, 48, 0, 469085, 0, 3, '', 0, 'Ruia''s Musings - or seen once opened'),
(32, 8, 620498, 0, 1, 2, 0, 265820, 1, 1, '', 1, 'Ruia''s Musings - until part 3 is taken');
