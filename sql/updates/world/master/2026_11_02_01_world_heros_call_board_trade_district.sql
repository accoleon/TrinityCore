-- Stormwind's Trade District Hero's Call Board (281339, spawn 301205, the spot every
-- Zygor Cataclysm breadcrumb click points at: Stormwind 62.9,71.5) was spawned in
-- phase 169, whose only phase_area rows are Highbank, Obsidian Breakers and the
-- Pandaren start - invisible in Stormwind - and started no quest.
--   * the spawn goes to the default phase;
--   * the board starts the six Stormwind Cataclysm breadcrumbs (Hero's Call:
--     Mount Hyjal! 27726, Vashj'ir! 27724, Deepholm! 27727, Uldum! 28558,
--     Twilight Highlands! 28716, Westfall! 28562);
--   * those six are available only in Cataclysm Chromie Time
--     (CONDITION_CHROMIE_TIME 61, value1 = UIChromieTimeExpansionInfo 5). The row
--     shares ElseGroup 0 with 28562's existing not-rewarded-26209 row, so both hold.

UPDATE `gameobject` SET `PhaseId` = 0 WHERE `guid` = 301205 AND `id` = 281339;

DELETE FROM `gameobject_queststarter` WHERE `id` = 281339 AND `quest` IN (28562, 27726, 27724, 27727, 28558, 28716);
INSERT INTO `gameobject_queststarter` (`id`, `quest`, `VerifiedBuild`) VALUES
(281339, 28562, 0),
(281339, 27726, 0),
(281339, 27724, 0),
(281339, 27727, 0),
(281339, 28558, 0),
(281339, 28716, 0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 19 AND `ConditionTypeOrReference` = 61
    AND `SourceEntry` IN (28562, 27726, 27724, 27727, 28558, 28716);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`,
    `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`,
    `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(19, 0, 28562, 0, 0, 61, 0, 5, 0, 0, '', 0, 0, 0, '', 'Hero''s Call: Westfall!: Cataclysm Chromie Time only'),
(19, 0, 27726, 0, 0, 61, 0, 5, 0, 0, '', 0, 0, 0, '', 'Hero''s Call: Mount Hyjal!: Cataclysm Chromie Time only'),
(19, 0, 27724, 0, 0, 61, 0, 5, 0, 0, '', 0, 0, 0, '', 'Hero''s Call: Vashj''ir!: Cataclysm Chromie Time only'),
(19, 0, 27727, 0, 0, 61, 0, 5, 0, 0, '', 0, 0, 0, '', 'Hero''s Call: Deepholm!: Cataclysm Chromie Time only'),
(19, 0, 28558, 0, 0, 61, 0, 5, 0, 0, '', 0, 0, 0, '', 'Hero''s Call: Uldum!: Cataclysm Chromie Time only'),
(19, 0, 28716, 0, 0, 61, 0, 5, 0, 0, '', 0, 0, 0, '', 'Hero''s Call: Twilight Highlands!: Cataclysm Chromie Time only');
