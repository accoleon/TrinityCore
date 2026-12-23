-- Help Is Our Way! (71094): the First-Aid Kit 381917 yields Salve-Soaked Bandages 200514 (chest loot id and its
-- quest-required loot row), the kit is spawned on the table at the Zygor point 45.72,25.85 of the tower's top room
-- (floor z 1262.05, table top 1263.05), and the injured Venderthvan 197113 lies on the balcony at the Zygor point
-- 46.43,25.68 (z 1259.11). Clicking him casts Bandaging 390798 (kill credit 197181 on the caster) for a clicker
-- that holds the quest, has collected the bandages and has not healed him yet. The bandages are a quest-bound item
-- (objective 431434 Flags2 1): they count on the objective and never enter the bags, so the click's condition reads
-- the objective's progress, not an item count.
-- Heleth the Wise 197100 and Venderthvan 197201 stand on the top room's floor (z ~1262), the only navmesh layer
-- the balcony connects to; the dome's outer roof (z ~1331) above them is a separate navmesh island.
-- A Claw in Need (71095), Is A Claw Indeed (71096) and A Helping Claw (71097) have no script for their gossip
-- credits, Dusty Jar or Shake Jar / rune objectives, so they are disabled.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=197113 AND `SourceEntry`=390798;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(18, 197113, 390798, 0, 0, 9, 0, 71094, 0, 0, '', 'Venderthvan - Bandaging spellclick requires Help Is Our Way! taken'),
(18, 197113, 390798, 0, 0, 48, 0, 431434, 0, 1, '', 'Venderthvan - Bandaging spellclick requires the Salve-Soaked Bandages objective done'),
(18, 197113, 390798, 0, 0, 48, 0, 431436, 0, 0, '', 'Venderthvan - Bandaging spellclick requires Venderthvan not yet healed');

DELETE FROM `creature` WHERE `guid` IN (99483108, 99483109, 99483120);
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99483108, 197100, 2444, -2812.8, 496.4, 1262.95, 0, 300),
(99483109, 197201, 2444, -2815, 502, 1262.05, 0, 300),
(99483120, 197113, 2444, -2791.02, 438.684, 1259.11, 1.9, 300);

UPDATE `creature_template` SET `faction`=35, `npcflag`=16777216 WHERE `entry`=197113;

DELETE FROM `disables` WHERE `sourceType`=1 AND `entry` IN (71095, 71096, 71097);
INSERT INTO `disables` (`sourceType`, `entry`, `flags`, `comment`) VALUES
(1, 71095, 0, 'A Claw in Need - objectives unscripted'),
(1, 71096, 0, 'Is A Claw Indeed - objectives unscripted'),
(1, 71097, 0, 'A Helping Claw - objectives unscripted');

DELETE FROM `gameobject` WHERE `guid`=99506020;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99506020, 381917, 2444, 13646, 13835, -2803.36, 515.985, 1263.05, 1, 30, 255, 1);

DELETE FROM `gameobject_loot_template` WHERE `Entry`=381917;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `QuestRequired`, `Comment`) VALUES
(381917, 0, 200514, 1, 'Salve-Soaked Bandages');

UPDATE `gameobject_template` SET `Data1`=381917 WHERE `entry`=381917;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=197113;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(197113, 390798, 1);
