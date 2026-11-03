-- Stormwind's Trade District has no quest-giving Hero's Call Board: the Cataclysm board there
-- (281339, spawn 301205 in phase 169, invisible in Stormwind) is a type-10 GOOBER Warboard, which
-- Player::CanInteractWithQuestGiver refuses (it takes GAMEOBJECT_TYPE_QUESTGIVER only). The spawn stays
-- as it is (the Warboard quest starters are another item).
--   * a type-2 Hero's Call Board 206294 (the Keep's board 220456 uses it) is spawned in phase 0 at
--     301205's spot, the spot every Zygor Cataclysm breadcrumb click points at (Stormwind 62.9,71.5);
--     it already starts the six breadcrumbs (Mount Hyjal! 27726, Vashj'ir! 27724, Deepholm! 27727,
--     Uldum! 28558, Twilight Highlands! 28716, Westfall! 28562) in gameobject_queststarter;
--   * those six are available only in Cataclysm Chromie Time
--     (CONDITION_CHROMIE_TIME 61, value1 = UIChromieTimeExpansionInfo 5). The row
--     shares ElseGroup 0 with 28562's existing not-rewarded-26209 row, so both hold.
-- gameobject guid 70708117 is above the DB's max guid (70708116).

-- Undo the earlier revision of this file (a database that applied it): 281339 is untouched.
UPDATE `gameobject` SET `PhaseId` = 169 WHERE `guid` = 301205 AND `id` = 281339;
DELETE FROM `gameobject_queststarter` WHERE `id` = 281339;

DELETE FROM `gameobject` WHERE `guid` = 70708117;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(70708117, 206294, 0, 1519, 5148, '0', 0, 0, 0, -1, -8823.85, 630.573, 94.3177, 3.83973, 0, 0, -0.939692, 0.342021, 120, 255, 1, '', NULL, 0);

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
