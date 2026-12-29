-- The Bastion of Might in Slayer's Rise: the Hatebound forces a Horde player empowers (94844) and an Alliance player slays (91598), the
-- wild void creatures that drop Spiteful Shadowgraft (94845), and Manus Deathwake (91599).
-- The Hatebound are of a Horde faction, so the same creature is friendly to one side and an enemy of the other. Empowering is the cast
-- of For the Horde (1277849) at one, by a click on it or with the Enigmatic Voidclarion; one creature counts again after 30 seconds.
-- Points: on the navmesh inside the quests' quest_poi area, 34 yards apart; Manus at his map point. Ground z: the navmesh floor.
-- Estimates: the number and places of the creatures but Manus, the facings, the respawns, the 30 seconds.

DELETE FROM `creature` WHERE `guid` BETWEEN 99988339 AND 99988379;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99988339, 247749, 2771, 3405, 347, -195.85, 0.4, 60, 0, 0),
(99988340, 259016, 2771, 3375, 317, -191.72, 2.1, 60, 0, 0),
(99988341, 247749, 2771, 3387, 377, -194.95, 3.8, 60, 0, 0),
(99988342, 259015, 2771, 3357, 359, -194.22, 5.5, 60, 0, 0),
(99988343, 247749, 2771, 3453, 293, -184.62, 0.92, 60, 0, 0),
(99988344, 247749, 2771, 3471, 353, -195.78, 2.62, 60, 0, 0),
(99988345, 259016, 2771, 3477, 317, -187.06, 4.32, 60, 0, 0),
(99988346, 247749, 2771, 3369, 407, -192.65, 6.02, 60, 0, 0),
(99988347, 259015, 2771, 3441, 407, -195.81, 1.44, 60, 0, 0),
(99988348, 247749, 2771, 3477, 389, -196.09, 3.14, 60, 0, 0),
(99988349, 247749, 2771, 3315, 293, -188.03, 4.84, 60, 0, 0),
(99988350, 259016, 2771, 3387, 437, -193.09, 0.26, 60, 0, 0),
(99988351, 247749, 2771, 3507, 305, -202.75, 1.96, 60, 0, 0),
(99988352, 259015, 2771, 3321, 251, -185.19, 3.66, 60, 0, 0),
(99988353, 247749, 2771, 3471, 425, -196.28, 5.36, 60, 0, 0),
(99988354, 247749, 2771, 3351, 227, -185.31, 0.78, 60, 0, 0),
(99988355, 259016, 2771, 3309, 413, -193.17, 2.48, 60, 0, 0),
(99988356, 247749, 2771, 3453, 455, -196.33, 4.18, 60, 0, 0),
(99988357, 259015, 2771, 3369, 467, -197.19, 5.88, 60, 0, 0),
(99988358, 247749, 2771, 3321, 455, -196.45, 1.3, 60, 0, 0),
(99988359, 247805, 2771, 3411, 311, -194.38, 0.4, 75, 5, 1),
(99988360, 247944, 2771, 3441, 329, -195.6, 2.1, 75, 5, 1),
(99988361, 247805, 2771, 3423, 377, -195.61, 3.8, 75, 5, 1),
(99988362, 259020, 2771, 3387, 275, -187.26, 5.5, 75, 5, 1),
(99988363, 247944, 2771, 3339, 317, -191.46, 0.92, 75, 5, 1),
(99988364, 247805, 2771, 3405, 407, -195.23, 2.62, 75, 5, 1),
(99988365, 247944, 2771, 3351, 269, -188.73, 4.32, 75, 5, 1),
(99988366, 247805, 2771, 3321, 347, -194.03, 6.02, 75, 5, 1),
(99988367, 259020, 2771, 3327, 383, -187.75, 1.44, 75, 5, 1),
(99988368, 247944, 2771, 3387, 239, -181.99, 3.14, 75, 5, 1),
(99988369, 247805, 2771, 3507, 341, -194.96, 4.84, 75, 5, 1),
(99988370, 247944, 2771, 3423, 437, -195.63, 0.26, 75, 5, 1),
(99988371, 247805, 2771, 3291, 323, -193.05, 1.96, 75, 5, 1),
(99988372, 259020, 2771, 3291, 365, -194.48, 3.66, 75, 5, 1),
(99988373, 247944, 2771, 3351, 437, -195.43, 5.36, 75, 5, 1),
(99988374, 247805, 2771, 3477, 245, -221.4, 0.78, 75, 5, 1),
(99988375, 247944, 2771, 3513, 395, -196.32, 2.48, 75, 5, 1),
(99988376, 247805, 2771, 3405, 467, -196.35, 4.18, 75, 5, 1),
(99988377, 259020, 2771, 3273, 395, -199.13, 5.88, 75, 5, 1),
(99988378, 247944, 2771, 3507, 437, -194.28, 1.3, 75, 5, 1),
(99988379, 247462, 2771, 3278, 564, -197.46, 0.8, 75, 0, 0);

UPDATE `creature_template` SET `faction`=1494, `BaseAttackTime`=2000 WHERE `entry` IN (247749, 259015, 259016, 247462);
UPDATE `creature_template_difficulty` SET `ContentTuningID`=3321 WHERE `Entry` IN (247749, 259015, 259016, 247462) AND `DifficultyID`=0;
UPDATE `creature_template` SET `npcflag`=16777216 WHERE `entry` IN (247749, 259015, 259016);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (247749, 259015, 259016);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(247749, 1277849, 1),
(259015, 1277849, 1),
(259016, 1277849, 1);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup` IN (247749, 259015, 259016) AND `SourceEntry`=1277849 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(18, 247749, 1277849, 0, 0, 47, 0, 94844, 8, 0, 0, '', 'Hatebound Voidwalker - click while For My Horde is in progress'),
(18, 247749, 1277849, 0, 0, 48, 0, 469235, 0, 8, 1, '', 'Hatebound Voidwalker - click while its objective is open'),
(18, 247749, 1277849, 0, 0, 1, 1, 1277849, 0, 0, 1, '', 'Hatebound Voidwalker - click while it is not empowered'),
(18, 259015, 1277849, 0, 0, 47, 0, 94844, 8, 0, 0, '', 'Hatebound Voidwraith - click while For My Horde is in progress'),
(18, 259015, 1277849, 0, 0, 48, 0, 469235, 0, 8, 1, '', 'Hatebound Voidwraith - click while its objective is open'),
(18, 259015, 1277849, 0, 0, 1, 1, 1277849, 0, 0, 1, '', 'Hatebound Voidwraith - click while it is not empowered'),
(18, 259016, 1277849, 0, 0, 47, 0, 94844, 8, 0, 0, '', 'Hatebound Executor - click while For My Horde is in progress'),
(18, 259016, 1277849, 0, 0, 48, 0, 469235, 0, 8, 1, '', 'Hatebound Executor - click while its objective is open'),
(18, 259016, 1277849, 0, 0, 1, 1, 1277849, 0, 0, 1, '', 'Hatebound Executor - click while it is not empowered');

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (247749, 259015, 259016);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (247749, 259015, 259016);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(247749, 0, 0, 0, 11, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Hatebound Voidwalker - On respawn - Phase 1 (can be empowered)'),
(247749, 0, 1, 2, 8, 1, 1277849, 0, 0, 0, 0, 33, 256219, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Hatebound Voidwalker - Empowered (phase 1) - Credit'),
(247749, 0, 2, 3, 61, 0, 0, 0, 0, 0, 0, 22, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Hatebound Voidwalker - Linked - Phase 2'),
(247749, 0, 3, 0, 61, 0, 0, 0, 0, 0, 0, 67, 1, 30000, 30000, 0, 0, 1, 0, 0, 0, 0, 'Hatebound Voidwalker - Linked - Start the 30 seconds'),
(247749, 0, 4, 5, 59, 0, 1, 0, 0, 0, 0, 28, 1277849, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Hatebound Voidwalker - After 30 seconds - Remove the empowerment'),
(247749, 0, 5, 0, 61, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Hatebound Voidwalker - Linked - Phase 1'),
(259015, 0, 0, 0, 11, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Hatebound Voidwraith - On respawn - Phase 1 (can be empowered)'),
(259015, 0, 1, 2, 8, 1, 1277849, 0, 0, 0, 0, 33, 256219, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Hatebound Voidwraith - Empowered (phase 1) - Credit'),
(259015, 0, 2, 3, 61, 0, 0, 0, 0, 0, 0, 22, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Hatebound Voidwraith - Linked - Phase 2'),
(259015, 0, 3, 0, 61, 0, 0, 0, 0, 0, 0, 67, 1, 30000, 30000, 0, 0, 1, 0, 0, 0, 0, 'Hatebound Voidwraith - Linked - Start the 30 seconds'),
(259015, 0, 4, 5, 59, 0, 1, 0, 0, 0, 0, 28, 1277849, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Hatebound Voidwraith - After 30 seconds - Remove the empowerment'),
(259015, 0, 5, 0, 61, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Hatebound Voidwraith - Linked - Phase 1'),
(259016, 0, 0, 0, 11, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Hatebound Executor - On respawn - Phase 1 (can be empowered)'),
(259016, 0, 1, 2, 8, 1, 1277849, 0, 0, 0, 0, 33, 256219, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Hatebound Executor - Empowered (phase 1) - Credit'),
(259016, 0, 2, 3, 61, 0, 0, 0, 0, 0, 0, 22, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Hatebound Executor - Linked - Phase 2'),
(259016, 0, 3, 0, 61, 0, 0, 0, 0, 0, 0, 67, 1, 30000, 30000, 0, 0, 1, 0, 0, 0, 0, 'Hatebound Executor - Linked - Start the 30 seconds'),
(259016, 0, 4, 5, 59, 0, 1, 0, 0, 0, 0, 28, 1277849, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Hatebound Executor - After 30 seconds - Remove the empowerment'),
(259016, 0, 5, 0, 61, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Hatebound Executor - Linked - Phase 1');
