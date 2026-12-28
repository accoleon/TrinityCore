-- Go Get Orweyna! (90533): Imhayo the toymaker sells the Handcrafted Plush, and a click on Nahuut offers it with the
-- plush's own spell 1231045, which gives the credit. The plush is a quest-bound item: the objective counts it.

DELETE FROM `creature` WHERE `guid` IN (99861000, 99861001);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99861000, 242596, 2694, 15355, -260.4, -502.6, 988.96, 5.4, 300, 0, 0),
(99861001, 242594, 2694, 15355, 213.1, 14.6, 1106.06, 5.38, 300, 0, 0);

UPDATE `creature_template` SET `npcflag`=128 WHERE `entry`=242596;
UPDATE `creature_template` SET `npcflag`=16777216 WHERE `entry`=242594;

DELETE FROM `npc_vendor` WHERE `entry`=242596;
INSERT INTO `npc_vendor` (`entry`, `item`, `ExtendedCost`, `type`) VALUES
(242596, 241125, 0, 1);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=242594;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(242594, 1231045, 1);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=242594;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(18, 242594, 1231045, 0, 0, 47, 0, 90533, 8, 0, 0, '', 'Nahuut spell click: quest taken and not complete'),
(18, 242594, 1231045, 0, 0, 48, 0, 460991, 0, 1, 0, '', 'Nahuut spell click: Handcrafted Plush acquired'),
(18, 242594, 1231045, 0, 0, 48, 0, 460992, 0, 0, 0, '', 'Nahuut spell click: plush not yet offered');
