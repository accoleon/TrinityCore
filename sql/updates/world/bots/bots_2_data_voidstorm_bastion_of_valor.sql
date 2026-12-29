-- The Bastion of Valor in Slayer's Rise: the Griefbound forces an Alliance player empowers (91597) and a Horde player slays (94848), the
-- wild void creatures that drop Spiteful Shadowgraft (91583), and Emrin Sparkpox (94849).
-- The Griefbound are of an Alliance faction, so the same creature is friendly to one side and an enemy of the other. Empowering is the
-- cast of For the Alliance (1267100) at one, by a click on it or with the Enigmatic Voidclarion; one creature counts again after 30 seconds.
-- Points: on the navmesh inside the quests' quest_poi area, 20 to 38 yards apart; Emrin at his map point. Ground z: the navmesh floor.
-- Estimates: the number and places of the creatures but Emrin, the facings, the respawns, the 30 seconds.

DELETE FROM `creature` WHERE `guid` BETWEEN 99988302 AND 99988338;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99988302, 259017, 2771, 3142, -839, -188.05, 0.4, 60, 0, 0),
(99988303, 259014, 2771, 3103, -837, -188.81, 2.1, 60, 0, 0),
(99988304, 259017, 2771, 3142, -779, -156.24, 3.8, 60, 0, 0),
(99988305, 247748, 2771, 3148, -887, -143.39, 5.5, 60, 0, 0),
(99988306, 259017, 2771, 3184, -791, -158.19, 0.92, 60, 0, 0),
(99988307, 259014, 2771, 3220, -821, -187.39, 2.62, 60, 0, 0),
(99988308, 259017, 2771, 3106, -917, -142.03, 4.32, 60, 0, 0),
(99988309, 259014, 2771, 3064, -899, -149.78, 6.02, 60, 0, 0),
(99988310, 259017, 2771, 3172, -749, -158.66, 1.44, 60, 0, 0),
(99988311, 247748, 2771, 3226, -875, -150.75, 3.14, 60, 0, 0),
(99988312, 259017, 2771, 3220, -773, -158.27, 4.84, 60, 0, 0),
(99988313, 259014, 2771, 3082, -725, -181.14, 0.26, 60, 0, 0),
(99988314, 259017, 2771, 3087, -857, -187.67, 1.96, 60, 0, 0),
(99988315, 259014, 2771, 3016, -893, -172.61, 3.66, 60, 0, 0),
(99988316, 259017, 2771, 3052, -935, -138.47, 5.36, 60, 0, 0),
(99988317, 247748, 2771, 3130, -971, -139.88, 0.78, 60, 0, 0),
(99988318, 259017, 2771, 3090, -818, -186.94, 2.48, 60, 0, 0),
(99988319, 259014, 2771, 3016, -947, -151.42, 4.18, 60, 0, 0),
(99988320, 247807, 2771, 3178, -821, -189.77, 0.4, 75, 5, 1),
(99988321, 247808, 2771, 3184, -851, -152.42, 2.1, 75, 5, 1),
(99988322, 247945, 2771, 3064, -833, -187.47, 3.8, 75, 5, 1),
(99988323, 247807, 2771, 3076, -797, -184.6, 5.5, 75, 5, 1),
(99988324, 247808, 2771, 3190, -893, -149.78, 0.92, 75, 5, 1),
(99988325, 247945, 2771, 3046, -869, -183.55, 2.62, 75, 5, 1),
(99988326, 247807, 2771, 3070, -779, -142.08, 4.32, 75, 5, 1),
(99988327, 247808, 2771, 3124, -743, -153.9, 6.02, 75, 5, 1),
(99988328, 247945, 2771, 3064, -761, -181.79, 1.44, 75, 5, 1),
(99988329, 247807, 2771, 3148, -935, -141.65, 3.14, 75, 5, 1),
(99988330, 247808, 2771, 3190, -935, -142.62, 4.84, 75, 5, 1),
(99988331, 247945, 2771, 3016, -821, -140.65, 0.26, 75, 5, 1),
(99988332, 247807, 2771, 3148, -713, -156.48, 1.96, 75, 5, 1),
(99988333, 247808, 2771, 3088, -953, -139.38, 3.66, 75, 5, 1),
(99988334, 247945, 2771, 3232, -923, -142.32, 5.36, 75, 5, 1),
(99988335, 247807, 2771, 3178, -971, -138.91, 0.78, 75, 5, 1),
(99988336, 247808, 2771, 2986, -791, -138.23, 2.48, 75, 5, 1),
(99988337, 247945, 2771, 3070, -989, -140.29, 4.18, 75, 5, 1),
(99988338, 247459, 2771, 2831, -818, -132.41, 0.8, 75, 0, 0);

UPDATE `creature_template` SET `faction`=1055, `BaseAttackTime`=2000 WHERE `entry` IN (259017, 247748, 259014, 247459);
UPDATE `creature_template_difficulty` SET `ContentTuningID`=3321 WHERE `Entry` IN (259017, 247748, 259014, 247459) AND `DifficultyID`=0;
UPDATE `creature_template` SET `npcflag`=16777216 WHERE `entry` IN (259017, 247748, 259014);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (259017, 247748, 259014);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(259017, 1267100, 1),
(247748, 1267100, 1),
(259014, 1267100, 1);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup` IN (259017, 247748, 259014) AND `SourceEntry`=1267100 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(18, 259017, 1267100, 0, 0, 47, 0, 91597, 8, 0, 0, '', 'Griefbound Sicarius - click while For My Alliance is in progress'),
(18, 259017, 1267100, 0, 0, 48, 0, 467290, 0, 8, 1, '', 'Griefbound Sicarius - click while its objective is open'),
(18, 259017, 1267100, 0, 0, 1, 1, 1267100, 0, 0, 1, '', 'Griefbound Sicarius - click while it is not empowered'),
(18, 247748, 1267100, 0, 0, 47, 0, 91597, 8, 0, 0, '', 'Griefbound Voidwalker - click while For My Alliance is in progress'),
(18, 247748, 1267100, 0, 0, 48, 0, 467290, 0, 8, 1, '', 'Griefbound Voidwalker - click while its objective is open'),
(18, 247748, 1267100, 0, 0, 1, 1, 1267100, 0, 0, 1, '', 'Griefbound Voidwalker - click while it is not empowered'),
(18, 259014, 1267100, 0, 0, 47, 0, 91597, 8, 0, 0, '', 'Griefbound Voidwraith - click while For My Alliance is in progress'),
(18, 259014, 1267100, 0, 0, 48, 0, 467290, 0, 8, 1, '', 'Griefbound Voidwraith - click while its objective is open'),
(18, 259014, 1267100, 0, 0, 1, 1, 1267100, 0, 0, 1, '', 'Griefbound Voidwraith - click while it is not empowered');

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (259017, 247748, 259014);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (259017, 247748, 259014);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(259017, 0, 0, 0, 11, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Griefbound Sicarius - On respawn - Phase 1 (can be empowered)'),
(259017, 0, 1, 2, 8, 1, 1267100, 0, 0, 0, 0, 33, 256219, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Griefbound Sicarius - Empowered (phase 1) - Credit'),
(259017, 0, 2, 3, 61, 0, 0, 0, 0, 0, 0, 22, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Griefbound Sicarius - Linked - Phase 2'),
(259017, 0, 3, 0, 61, 0, 0, 0, 0, 0, 0, 67, 1, 30000, 30000, 0, 0, 1, 0, 0, 0, 0, 'Griefbound Sicarius - Linked - Start the 30 seconds'),
(259017, 0, 4, 5, 59, 0, 1, 0, 0, 0, 0, 28, 1267100, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Griefbound Sicarius - After 30 seconds - Remove the empowerment'),
(259017, 0, 5, 0, 61, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Griefbound Sicarius - Linked - Phase 1'),
(247748, 0, 0, 0, 11, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Griefbound Voidwalker - On respawn - Phase 1 (can be empowered)'),
(247748, 0, 1, 2, 8, 1, 1267100, 0, 0, 0, 0, 33, 256219, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Griefbound Voidwalker - Empowered (phase 1) - Credit'),
(247748, 0, 2, 3, 61, 0, 0, 0, 0, 0, 0, 22, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Griefbound Voidwalker - Linked - Phase 2'),
(247748, 0, 3, 0, 61, 0, 0, 0, 0, 0, 0, 67, 1, 30000, 30000, 0, 0, 1, 0, 0, 0, 0, 'Griefbound Voidwalker - Linked - Start the 30 seconds'),
(247748, 0, 4, 5, 59, 0, 1, 0, 0, 0, 0, 28, 1267100, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Griefbound Voidwalker - After 30 seconds - Remove the empowerment'),
(247748, 0, 5, 0, 61, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Griefbound Voidwalker - Linked - Phase 1'),
(259014, 0, 0, 0, 11, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Griefbound Voidwraith - On respawn - Phase 1 (can be empowered)'),
(259014, 0, 1, 2, 8, 1, 1267100, 0, 0, 0, 0, 33, 256219, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Griefbound Voidwraith - Empowered (phase 1) - Credit'),
(259014, 0, 2, 3, 61, 0, 0, 0, 0, 0, 0, 22, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Griefbound Voidwraith - Linked - Phase 2'),
(259014, 0, 3, 0, 61, 0, 0, 0, 0, 0, 0, 67, 1, 30000, 30000, 0, 0, 1, 0, 0, 0, 0, 'Griefbound Voidwraith - Linked - Start the 30 seconds'),
(259014, 0, 4, 5, 59, 0, 1, 0, 0, 0, 0, 28, 1267100, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Griefbound Voidwraith - After 30 seconds - Remove the empowerment'),
(259014, 0, 5, 0, 61, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Griefbound Voidwraith - Linked - Phase 1');
