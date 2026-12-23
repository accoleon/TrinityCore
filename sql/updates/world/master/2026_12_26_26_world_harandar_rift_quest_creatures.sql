-- Creatures of the rift that a quest's progress bar and the quest after it count: hostile, scaled like the other
-- creatures of their content tuning, and spawned at their map points. Without a spawn neither quest can be completed.
-- The one creature of the cave is the target of every player on its quest, so it is back within a minute.

UPDATE `creature_template` SET `faction` = 14 WHERE `entry` IN (237658, 237681, 237684, 241639);
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 4283, `DamageModifier` = 0.1, `StaticFlags1` = 268435456 WHERE `Entry` IN (237658, 237681, 237684, 241639) AND `DifficultyID` = 0;
UPDATE `creature_template_difficulty` SET `HealthModifier` = 1.05 WHERE `Entry` = 237658 AND `DifficultyID` = 0;
UPDATE `creature_template_difficulty` SET `HealthModifier` = 0.3 WHERE `Entry` = 237681 AND `DifficultyID` = 0;
UPDATE `creature_template_difficulty` SET `HealthModifier` = 1.2 WHERE `Entry` = 237684 AND `DifficultyID` = 0;
UPDATE `creature_template_difficulty` SET `HealthModifier` = 0.03 WHERE `Entry` = 241639 AND `DifficultyID` = 0;

DELETE FROM `creature` WHERE `guid` BETWEEN 99910401 AND 99910415;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99910401, 237681, 2694, 15355, '0', -542.05, -1176.62, 695.977, 4.016, 300, 15, 1),
(99910402, 237681, 2694, 15355, '0', -441.092, -1191.77, 696.535, 4.016, 300, 15, 1),
(99910403, 237681, 2694, 15355, '0', -521.859, -1282.65, 695.739, 4.016, 300, 15, 1),
(99910404, 237681, 2694, 15355, '0', -531.955, -1282.65, 695.739, 4.016, 300, 15, 1),
(99910405, 237681, 2694, 15355, '0', -501.667, -1312.94, 696.499, 4.016, 300, 15, 1),
(99910406, 237681, 2694, 15355, '0', -602.626, -1328.08, 695.739, 4.016, 300, 15, 1),
(99910407, 237681, 2694, 15355, '0', -542.05, -1403.81, 705.299, 4.016, 300, 15, 1),
(99910408, 237681, 2694, 15355, '0', -643.009, -1434.1, 708.739, 4.016, 300, 15, 1),
(99910409, 237684, 2694, 15355, '0', -451.188, -1131.19, 695.739, 4.016, 300, 15, 1),
(99910410, 237684, 2694, 15355, '0', -471.38, -1222.06, 695.739, 4.016, 300, 15, 1),
(99910411, 237684, 2694, 15355, '0', -481.475, -1252.35, 695.852, 4.016, 300, 15, 1),
(99910412, 237684, 2694, 15355, '0', -632.913, -1328.08, 698.214, 4.016, 300, 15, 1),
(99910413, 237684, 2694, 15355, '0', -552.146, -1343.23, 695.739, 4.016, 300, 15, 1),
(99910414, 241639, 2694, 15355, '0', -441.092, -1176.62, 696.441, 4.016, 300, 0, 0),
(99910415, 237658, 2694, 15355, '0', -363.349, -1337.75, 671.076, 0.785443, 60, 0, 0);

-- The quest object lies on the floor of the cave under this map point, beside the creature, not on the ground above.
UPDATE `gameobject` SET `position_x` = -360.981, `position_y` = -1357.92, `position_z` = 670.985, `orientation` = 1.59676, `rotation0` = 0, `rotation1` = 0, `rotation2` = -0.716225, `rotation3` = -0.697869 WHERE `guid` = 99475537;

-- The quest item has two spells on use and a client's use casts the first: the first casts the second, the credit.
DELETE FROM `spell_linked_spell` WHERE `spell_trigger` = 1227652 AND `spell_effect` = 1237190;
INSERT INTO `spell_linked_spell` (`spell_trigger`, `spell_effect`, `type`, `comment`) VALUES
(1227652, 1237190, 0, 'Shadow Dispeller: kill credit for its caster');
