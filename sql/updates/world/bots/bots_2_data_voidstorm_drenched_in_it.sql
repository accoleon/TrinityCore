-- Drenched In It (90872): the Offworlder Refugees of Exiles' Hovel, splashed with Predator Blood by a click.
-- Points: on the navmesh inside the quest_poi area. Estimates: the number, the places, the respawn, the click's spell.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=241626 AND `SourceEntry`=1232135 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(18, 241626, 1232135, 0, 0, 47, 0, 90872, 8, 0, 0, '', '241626 click - quest 90872 in progress and the objective open'),
(18, 241626, 1232135, 0, 0, 48, 0, 461704, 0, 8, 1, '', '241626 click - quest 90872 in progress and the objective open');

DELETE FROM `creature` WHERE `guid` BETWEEN 99988195 AND 99988206;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99988195, 241626, 2771, 2392, 789, -335.26, 0.7, 30, 0, 0),
(99988196, 241626, 2771, 2403, 793, -336.08, 2.4, 30, 0, 0),
(99988197, 241626, 2771, 2412, 797, -336.46, 4.1, 30, 0, 0),
(99988198, 241626, 2771, 2412, 803, -336.61, 5.8, 30, 0, 0),
(99988199, 241626, 2771, 2400, 812, -336.16, 1.22, 30, 0, 0),
(99988200, 241626, 2771, 2378, 811, -334.16, 2.92, 30, 0, 0),
(99988201, 241626, 2771, 2372, 807, -333.14, 4.62, 30, 0, 0),
(99988202, 241626, 2771, 2419.3, 800.1, -335.99, 0.04, 30, 0, 0),
(99988203, 241626, 2771, 2379.7, 802.7, -334.2, 1.74, 30, 0, 0),
(99988204, 241626, 2771, 2387.3, 793.7, -335.11, 3.44, 30, 0, 0),
(99988205, 241626, 2771, 2419.1, 806.9, -335.69, 5.14, 30, 0, 0),
(99988206, 241626, 2771, 2386.7, 806.6, -335.33, 0.56, 30, 0, 0);

UPDATE `creature_template` SET `npcflag`=16777216 WHERE `entry`=241626;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=241626;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (241626);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(241626, 1232135, 1);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (241626);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(241626, 0, 0, 1, 8, 1232135, 0, 0, 0, 0, 33, 241626, 0, 7, 0, 0, 0, 0, 'Offworlder Refugee - Splashed - Credit'),
(241626, 0, 1, 0, 61, 0, 0, 0, 0, 0, 41, 1000, 30, 1, 0, 0, 0, 0, 'Linked - Despawn and respawn');
