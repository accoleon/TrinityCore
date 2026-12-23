-- Quest 70122 "Explorers in Peril": rib cage goober (Cogcatcher), spellclick Rellid and Lockeye, ender Toddy Whiskers.
-- cast_flags 3 = clicker is caster and target (the kill-credit effect targets its caster)

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND (`SourceGroup`, `SourceEntry`) IN ((189052, 383054), (189055, 383056));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(18, 189052, 383054, 0, 0, 9, 0, 70122, 0, 0, '', 'Required quest 70122 taken for spellclick'),
(18, 189055, 383056, 0, 0, 9, 0, 70122, 0, 0, '', 'Required quest 70122 taken for spellclick');

DELETE FROM `creature` WHERE `guid` IN (99307661, 99307662, 99307663);
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99307661, 189053, 2444, 3585.1, -2012.1, 10.2, 0, 300),
(99307662, 189055, 2444, 3495.91, -1994.78, 25.6242, 3.83499, 300),
(99307663, 189052, 2444, 3492.6, -1693.6, 12.81, 0, 300);

DELETE FROM `creature_questender` WHERE `id`=187251 AND `quest`=70122;
INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(187251, 70122);

UPDATE `creature_template` SET `faction`=35, `npcflag`=16777216 WHERE `entry` IN (189052, 189055);

DELETE FROM `gameobject` WHERE `guid`=99307660;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99307660, 379137, 2444, 3585.1, -2012.1, 10.2, 1, 60, 255, 1);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (189052, 189055);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(189052, 383054, 3),
(189055, 383056, 3);
