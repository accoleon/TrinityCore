-- The Midnight dungeon unlock quest givers and enders. Each dungeon's Normal difficulty opens on the player being
-- on its unlock quest (ModifierTreeType 84, MapDifficultyXCondition): 93850 Windrunner Spire, 90822 Murder Row,
-- 91958 Den of Nalorakk, 93575 Maisara Caverns, 93651 The Blinding Vale, 86543 Magisters' Terrace. The quests carry
-- no PrevQuestID gate. Positions: Wowhead uiMap percentages converted through UiMapAssignment; z is the floor the
-- client shows at x/y. Every spawn is unphased (PhaseId 0, PhaseGroup 0). creature guids 99401600..99401608.
-- Re-applying this file leaves the same rows (DELETE-then-INSERT, npcflag OR).

DELETE FROM `creature` WHERE `guid` IN (99401600, 99401601, 99401602, 99401603, 99401604, 99401605, 99401606);
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `spawntimesecs`, `VerifiedBuild`) VALUES
(99401600, 256875, 0, 5205.69, -3198.43, 156.27, 300, 69497),
(99401601, 245297, 0, 9288.37, -4239.03, 4.69, 300, 69497),
(99401602, 244446, 0, 8627.97, -4920.95, 18.71, 300, 69497),
(99401603, 240215, 0, 3598.27, -6648.87, 331.87, 300, 69497),
(99401604, 244521, 0, 6241.5, -7579.67, 139.84, 300, 69497),
(99401605, 255822, 0, 8491.4, -4359.7, -7.4, 300, 69497),
(99401606, 255828, 2694, -148.31, -267.87, 988.14, 300, 69497);

DELETE FROM `creature_questender` WHERE `id` IN (235405, 244446, 244521, 255828, 256875);
DELETE FROM `creature_questender` WHERE `id`=255822 AND `quest`=93651;
INSERT INTO `creature_questender` (`id`, `quest`, `VerifiedBuild`) VALUES
(235405, 86543, 69497),
(244446, 90822, 69497),
(244521, 93575, 69497),
(255822, 93651, 69497),
(255828, 93651, 69497),
(256875, 93850, 69497);
UPDATE `creature_questender` SET `VerifiedBuild`=69497 WHERE `id`=240215 AND `quest`=91958;

DELETE FROM `creature_queststarter` WHERE `id` IN (235386, 244521, 245297, 255822, 255828, 256875);
DELETE FROM `creature_queststarter` WHERE `id`=240215 AND `quest`=91958;
INSERT INTO `creature_queststarter` (`id`, `quest`, `VerifiedBuild`) VALUES
(235386, 86543, 69497),
(240215, 91958, 69497),
(244521, 93575, 69497),
(245297, 90822, 69497),
(255822, 93651, 69497),
(255828, 93651, 69497),
(256875, 93850, 69497);

UPDATE `creature_template` SET `faction`=35, `npcflag`=2 WHERE `entry` IN (235386, 244446, 244521, 245297, 255822, 255828, 256875);
