-- The Harandar campaign from "Consequences of Our Duty" to "The Greater They Aln": the wounded, the dust and the wards a player
-- clicks, On'hiea who yields, the abilities of the rift's creatures, the companions, the dialogue and the order of the quests.
-- A clicked creature offers its client spell. The spells that hit their caster only have the spell script
-- spell_harandar_click_object, which hands the cast to the clicked creature. The spells of the rift's wards hit the ward themselves.
-- The clicked creature's SmartAI does the rest.
-- Estimates, because no source holds the retail value: ability timers, respawn times, orientations, the defenders' points other than
-- the quest map points and the guides' points, which of the three rift wards stands at which map point, the 5 percent at which On'hiea
-- yields, the wounded pose, the ghost aura of an unplaced ward, the companions' faction and the jump of Aln-Touched Frenzy.

-- The order of the quests. A negative exclusive group makes the next quest wait for every quest of the group.
-- The rows of 86855 and 86860 belong to bots_2_data_dberrors_residual_families.sql.
DELETE FROM `quest_template_addon` WHERE `ID` IN (86851, 86856, 86857, 86858, 86859, 86861, 86862, 86865);
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`, `ExclusiveGroup`) VALUES
(86851, 86836, -86851),
(86856, 86851, 0),
(86857, 86856, 0),
(86858, 86857, 0),
(86859, 86858, -86859),
(86861, 86858, -86859),
(86862, 86859, 0),
(86865, 86862, 0);

UPDATE `creature_template` SET `faction` = 35, `npcflag` = 16777216, `AIName` = 'SmartAI' WHERE `entry` IN (240469, 241214, 241220, 241280, 241315, 241317, 241648, 241652, 241653);
UPDATE `creature_template` SET `faction` = 35, `npcflag` = 2, `AIName` = 'SmartAI' WHERE `entry` IN (237236, 237284);
UPDATE `creature_template` SET `faction` = 35, `AIName` = 'SmartAI' WHERE `entry` IN (241327, 241524, 241525, 245168);
UPDATE `creature_template` SET `AIName` = 'SmartAI', `faction` = 14 WHERE `entry` = 237668;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 4283, `DamageModifier` = 0.1 WHERE `Entry` IN (237668, 241524, 241525) AND `DifficultyID` = 0;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 4283 WHERE `Entry` IN (240469, 241214, 241220, 245703) AND `DifficultyID` = 0;

DELETE FROM `creature_template_addon` WHERE `entry` IN (240469, 241214, 241220, 237668, 241648, 241652, 241653);
INSERT INTO `creature_template_addon` (`entry`, `emote`, `auras`) VALUES
(240469, 64, ''),
(241214, 64, ''),
(241220, 64, ''),
(237668, 0, '1217709'),
(241648, 0, '310091'),
(241652, 0, '310091'),
(241653, 0, '310091');

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (240469, 241214, 241220, 241280, 241315, 241317, 241648, 241652, 241653);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(240469, 1226636, 1, 0),
(241214, 1226636, 1, 0),
(241220, 1226636, 1, 0),
(241280, 1226916, 1, 0),
(241315, 1226993, 1, 0),
(241317, 1226996, 1, 0),
(241648, 1227658, 1, 0),
(241652, 1239460, 1, 0),
(241653, 1239461, 1, 0);

DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_harandar_click_object';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1226916, 'spell_harandar_click_object'),
(1226993, 'spell_harandar_click_object'),
(1226996, 'spell_harandar_click_object');

-- The leap of Aln-Touched Frenzy ends in its claws.
DELETE FROM `jump_charge_params` WHERE `id` = 1604;
INSERT INTO `jump_charge_params` (`id`, `speed`, `treatSpeedAsMoveTimeSeconds`, `unlimitedSpeed`, `minHeight`, `triggerSpellId`) VALUES
(1604, 0.8, 1, 0, 3, 1259819);

DELETE FROM `creature_text` WHERE `CreatureID` IN (237284, 237668, 240469, 241214, 241220);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(240469, 0, 0, 'The quiet. I need the quiet.', 12, 0, 100, 0, 0, 0, 298689, 0, 'Wounded Defender'),
(240469, 0, 1, 'Argh--it''s too much! She sings to me!', 12, 0, 100, 0, 0, 0, 298686, 0, 'Wounded Defender'),
(240469, 0, 2, 'I still hear it... I still hear it.', 12, 0, 100, 0, 0, 0, 298691, 0, 'Wounded Defender'),
(241214, 0, 0, 'The quiet. I need the quiet.', 12, 0, 100, 0, 0, 0, 298689, 0, 'Wounded Defender'),
(241214, 0, 1, 'Argh--it''s too much! She sings to me!', 12, 0, 100, 0, 0, 0, 298686, 0, 'Wounded Defender'),
(241214, 0, 2, 'I still hear it... I still hear it.', 12, 0, 100, 0, 0, 0, 298691, 0, 'Wounded Defender'),
(241220, 0, 0, 'The quiet. I need the quiet.', 12, 0, 100, 0, 0, 0, 298689, 0, 'Wounded Defender'),
(241220, 0, 1, 'Argh--it''s too much! She sings to me!', 12, 0, 100, 0, 0, 0, 298686, 0, 'Wounded Defender'),
(241220, 0, 2, 'I still hear it... I still hear it.', 12, 0, 100, 0, 0, 0, 298691, 0, 'Wounded Defender'),
(237668, 0, 0, 'YOU! You took her. Stole her away! I''ll kill you all!!', 14, 0, 100, 0, 0, 0, 291571, 0, 'On''hiea'),
(237284, 0, 0, 'Alndust''s power is of the goddess herself. If it can help your cause, Orweyna, then I will help you gather it.', 12, 0, 100, 0, 0, 0, 291572, 0, 'Amarakk');

DELETE FROM `creature` WHERE `guid` BETWEEN 99910501 AND 99910520;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99910501, 241220, 2694, 15355, '0', -121, -1164, 825.14, 2.2, 30, 0, 0),
(99910502, 240469, 2694, 15355, '0', -166, -1022, 825.01, 1.0, 30, 0, 0),
(99910503, 241214, 2694, 15355, '0', -215, -808, 825.25, 4.4, 30, 0, 0),
(99910504, 241220, 2694, 15355, '0', -340, -932, 823.88, 0.6, 30, 0, 0),
(99910505, 240469, 2694, 15355, '0', -226.6, -972.9, 873.06, 5.2, 30, 0, 0),
(99910506, 241214, 2694, 15355, '0', -209.2, -976, 861.03, 3.6, 30, 0, 0),
(99910507, 241220, 2694, 15355, '0', -236.6, -984.6, 873.51, 0.9, 30, 0, 0),
(99910508, 240469, 2694, 15355, '0', -150, -1050, 823.84, 2.9, 30, 0, 0),
(99910509, 241214, 2694, 15355, '0', -200, -860, 828.08, 4.9, 30, 0, 0),
(99910510, 241220, 2694, 15355, '0', -280, -860, 823.85, 5.8, 30, 0, 0),
(99910511, 240469, 2694, 15355, '0', -230, -830, 825.43, 1.7, 30, 0, 0),
(99910512, 241214, 2694, 15355, '0', -130, -1100, 823.99, 3.3, 30, 0, 0),
(99910513, 241280, 2694, 15355, '0', -224.0, -1113.0, 832.37, 3.1, 30, 0, 0),
(99910514, 241315, 2694, 15355, '0', -318, -1272, 793.6, 1.0, 30, 0, 0),
(99910515, 241317, 2694, 15355, '0', -422, -1266, 701.49, 0.8, 30, 0, 0),
(99910516, 241327, 2694, 15355, '0', -307, -1088, 704.95, 4.0, 30, 0, 0),
(99910517, 237668, 2694, 15355, '0', -374, -954, 714.91, 4.8, 20, 0, 0),
(99910518, 241648, 2694, 15355, '0', -457, -1226, 695.58, 0.6, 5, 0, 0),
(99910519, 241652, 2694, 15355, '0', -400, -1164, 697.99, 3.6, 5, 0, 0),
(99910520, 241653, 2694, 15355, '0', -463, -1156, 696.41, 5.5, 5, 0, 0);

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (241070, -99482445, 237236, 237284, 240469, 241214, 241220, 241280, 241315, 241317, 241327, 237668, 241648, 241652, 241653, 245168, 237605, 237606, 241646, 237681, 237684, 237658, 241524, 241525);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(241070, 0, 0, 0, '', 19, 0, 100, 0, 86857, 0, 0, 0, 0, '', 143, 979935, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Orweyna - On quest 86857 accepted - conversation'),
(-99482445, 0, 0, 0, '', 19, 0, 100, 0, 86857, 0, 0, 0, 0, '', 143, 979935, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Orweyna - On quest 86857 accepted - conversation'),
(-99482445, 0, 1, 0, '', 10, 0, 100, 0, 1, 25, 60000, 60000, 1, '', 143, 985615, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Orweyna - A player with the three rift quests complete within 25 yd - conversation'),
(237236, 0, 0, 0, '', 19, 0, 100, 0, 86855, 0, 0, 0, 0, '', 143, 982020, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Amarakk - On quest 86855 accepted - conversation'),
(237284, 0, 0, 0, '', 19, 0, 100, 0, 86858, 0, 0, 0, 0, '', 143, 979960, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Amarakk - On quest 86858 accepted - conversation'),
(237284, 0, 1, 0, '', 19, 0, 100, 0, 86861, 0, 0, 0, 0, '', 143, 979961, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Amarakk - On quest 86861 accepted - conversation'),
(237284, 0, 2, 0, '', 19, 0, 100, 0, 86862, 0, 0, 0, 0, '', 143, 980739, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Amarakk - On quest 86862 accepted - conversation'),
(237284, 0, 3, 0, '', 20, 0, 100, 0, 86862, 0, 0, 0, 0, '', 143, 985636, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Amarakk - On quest 86862 rewarded - conversation'),
(237284, 0, 4, 0, '', 10, 0, 100, 0, 1, 20, 60000, 60000, 1, '', 1, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Amarakk - A player with quest 86858 complete within 20 yd - say line 0'),
(240469, 0, 0, 1, '', 8, 0, 100, 1, 1226636, 0, 0, 0, 0, '', 33, 241210, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Wounded Defender - On Applying Salve hit - credit to the invoker, once per spawn'),
(240469, 0, 1, 2, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 83, 16777216, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Wounded Defender - Linked - no further spell click'),
(240469, 0, 2, 3, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 17, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Wounded Defender - Linked - stands up straight'),
(240469, 0, 3, 4, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 1, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Wounded Defender - Linked - say one line of group 0'),
(240469, 0, 4, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 41, 8000, 30, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Wounded Defender - Linked - despawn and respawn'),
(241214, 0, 0, 1, '', 8, 0, 100, 1, 1226636, 0, 0, 0, 0, '', 33, 241210, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Wounded Defender - On Applying Salve hit - credit to the invoker, once per spawn'),
(241214, 0, 1, 2, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 83, 16777216, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Wounded Defender - Linked - no further spell click'),
(241214, 0, 2, 3, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 17, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Wounded Defender - Linked - stands up straight'),
(241214, 0, 3, 4, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 1, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Wounded Defender - Linked - say one line of group 0'),
(241214, 0, 4, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 41, 8000, 30, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Wounded Defender - Linked - despawn and respawn'),
(241220, 0, 0, 1, '', 8, 0, 100, 1, 1226636, 0, 0, 0, 0, '', 33, 241210, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Wounded Defender - On Applying Salve hit - credit to the invoker, once per spawn'),
(241220, 0, 1, 2, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 83, 16777216, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Wounded Defender - Linked - no further spell click'),
(241220, 0, 2, 3, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 17, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Wounded Defender - Linked - stands up straight'),
(241220, 0, 3, 4, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 1, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Wounded Defender - Linked - say one line of group 0'),
(241220, 0, 4, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 41, 8000, 30, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Wounded Defender - Linked - despawn and respawn'),
(241280, 0, 0, 0, '', 8, 0, 100, 0, 1226916, 0, 0, 0, 0, '', 11, 1226939, 2, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Diminished Alndust - On Placing - cast Alndust Reacts'),
(241315, 0, 0, 0, '', 8, 0, 100, 0, 1226993, 0, 0, 0, 0, '', 12, 241524, 3, 20000, 0, 3, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 3, 2, 0.3, 0, 'Ward of the Shul''ka - On Syncing - Orweyna appears for the invoker'),
(241317, 0, 0, 0, '', 8, 0, 100, 0, 1226996, 0, 0, 0, 0, '', 12, 241524, 3, 20000, 0, 3, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 3, 2, 0.3, 0, 'Ward of the Shul''ka - On Syncing - Orweyna appears for the invoker'),
(241327, 0, 0, 1, '', 10, 0, 100, 0, 1, 40, 1000, 1000, 1, '', 12, 241524, 3, 30000, 0, 3, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 4, 3, 0.3, 0, 'Ward of the Shul''ka - A player on this ward''s objective within 40 yd - Orweyna appears for the invoker'),
(241327, 0, 1, 2, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 134, 1227037, 2, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Ward of the Shul''ka - Linked - the invoker casts Syncing at once: arrival credit'),
(241327, 0, 2, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 33, 245574, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Ward of the Shul''ka - Linked - hidden credit'),
(237668, 0, 0, 0, '', 37, 0, 100, 0, 0, 0, 0, 0, 0, '', 42, 1, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'On''hiea - On AI init - his health stays at 1 or above'),
(237668, 0, 1, 0, '', 4, 0, 100, 0, 0, 0, 0, 0, 0, '', 1, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'On''hiea - On aggro - yell line 0'),
(237668, 0, 2, 0, '', 0, 0, 100, 0, 4000, 6000, 9000, 12000, 0, '', 11, 1259830, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'On''hiea - In combat - cast Lash Out'),
(237668, 0, 3, 0, '', 0, 0, 100, 0, 10000, 14000, 18000, 24000, 0, '', 11, 1259814, 0, 0, 0, 0, 0, 0, NULL, 2, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'On''hiea - In combat - cast Aln-Touched Frenzy'),
(237668, 0, 4, 5, '', 2, 0, 100, 1, 0, 5, 1000, 1000, 0, '', 33, 237668, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'On''hiea - At 5% health - he yields: credit to every player who fought him, once per spawn'),
(237668, 0, 5, 6, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 12, 245703, 3, 12000, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'On''hiea - Linked - the subdued On''hiea takes his place'),
(237668, 0, 6, 7, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 12, 241525, 3, 12000, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 3, -2, 0.3, 2.5, 'On''hiea - Linked - Amarakk arrives'),
(237668, 0, 7, 8, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 12, 241524, 3, 12000, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 3, 2, 0.3, 3.7, 'On''hiea - Linked - Orweyna arrives'),
(237668, 0, 8, 9, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 12, 245625, 3, 12000, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 6, 0, 0.3, 3.1, 'On''hiea - Linked - Amarakk''s Steed arrives'),
(237668, 0, 9, 10, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 143, 982591, 0, 0, 0, 0, 0, 0, NULL, 27, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'On''hiea - Linked - conversation for every player who fought him'),
(237668, 0, 10, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 41, 0, 20, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'On''hiea - Linked - despawn and respawn'),
(241648, 0, 0, 1, '', 8, 0, 100, 0, 1227658, 0, 0, 0, 0, '', 33, 240899, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Ward of the Shul''ka - On Placing - credit to the invoker'),
(241648, 0, 1, 2, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 12, 245168, 3, 300000, 0, 3, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Ward of the Shul''ka - Linked - the placed ward stands for the invoker'),
(241648, 0, 2, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 41, 0, 5, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Ward of the Shul''ka - Linked - despawn and respawn for the next player'),
(241652, 0, 0, 1, '', 8, 0, 100, 0, 1239460, 0, 0, 0, 0, '', 33, 240899, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Ward of the Shul''ka - On Placing - credit to the invoker'),
(241652, 0, 1, 2, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 12, 245168, 3, 300000, 0, 3, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Ward of the Shul''ka - Linked - the placed ward stands for the invoker'),
(241652, 0, 2, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 41, 0, 5, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Ward of the Shul''ka - Linked - despawn and respawn for the next player'),
(241653, 0, 0, 1, '', 8, 0, 100, 0, 1239461, 0, 0, 0, 0, '', 33, 240899, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Ward of the Shul''ka - On Placing - credit to the invoker'),
(241653, 0, 1, 2, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 12, 245168, 3, 300000, 0, 3, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Ward of the Shul''ka - Linked - the placed ward stands for the invoker'),
(241653, 0, 2, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 41, 0, 5, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Ward of the Shul''ka - Linked - despawn and respawn for the next player'),
(245168, 0, 0, 0, '', 54, 0, 100, 0, 0, 0, 0, 0, 0, '', 11, 1227664, 2, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Shul''ka Ward - On summon - cast Cosmetic - Ward'),
(237605, 0, 0, 0, '', 0, 0, 100, 0, 4000, 7000, 14000, 18000, 0, '', 11, 1240586, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Blighted Rift Spirit - In combat - cast Infest'),
(237606, 0, 0, 0, '', 0, 0, 100, 0, 3000, 6000, 12000, 16000, 0, '', 11, 1241155, 0, 0, 0, 0, 0, 0, NULL, 2, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Rift Shade - In combat - cast Rancid Rush'),
(241646, 0, 0, 0, '', 0, 0, 100, 0, 3000, 6000, 12000, 16000, 0, '', 11, 1241155, 0, 0, 0, 0, 0, 0, NULL, 2, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Rift Shade - In combat - cast Rancid Rush'),
(237681, 0, 0, 0, '', 0, 0, 100, 0, 3000, 6000, 12000, 16000, 0, '', 11, 1240637, 0, 0, 0, 0, 0, 0, NULL, 2, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Decaying Essence - In combat - cast Absorb Essence'),
(237684, 0, 0, 0, '', 0, 0, 100, 0, 3000, 5000, 11000, 14000, 0, '', 11, 1240373, 0, 0, 0, 0, 0, 0, NULL, 2, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Coalesced Spirit - In combat - cast Tainted Touch'),
(237684, 0, 1, 0, '', 0, 0, 100, 0, 8000, 11000, 16000, 20000, 0, '', 11, 1240352, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Coalesced Spirit - In combat - cast Abyssal Crash'),
(237658, 0, 0, 0, '', 0, 0, 100, 0, 3000, 5000, 10000, 13000, 0, '', 11, 1240436, 0, 0, 0, 0, 0, 0, NULL, 2, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Lured Manifestation - In combat - cast Rip and Tear'),
(237658, 0, 1, 0, '', 0, 0, 100, 0, 8000, 11000, 16000, 20000, 0, '', 11, 1240395, 0, 0, 0, 0, 0, 0, NULL, 2, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Lured Manifestation - In combat - cast Befouling Breath'),
(237658, 0, 2, 3, '', 4, 0, 100, 0, 0, 0, 0, 0, 0, '', 12, 241525, 1, 60000, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 3, -3, 0.3, 2.4, 'Lured Manifestation - On aggro - Amarakk joins the fight'),
(237658, 0, 3, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 12, 241524, 1, 60000, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, -3, 3, 0.3, 5.5, 'Lured Manifestation - Linked - Orweyna joins the fight'),
(237658, 0, 4, 0, '', 6, 0, 100, 0, 0, 0, 0, 0, 0, '', 143, 980270, 0, 0, 0, 0, 0, 0, NULL, 27, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Lured Manifestation - On death - conversation for every player who fought it'),
(241524, 0, 0, 1, '', 54, 0, 100, 0, 0, 0, 0, 0, 0, '', 2, 250, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Orweyna - On summon beside the Lured Manifestation - faction that fights monsters'),
(241524, 0, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 49, 0, 0, 0, 0, 0, 0, 0, NULL, 19, 237658, 40, 0, 0, NULL, 0, 0, 0, 0, 'Orweyna - Linked - attack the Lured Manifestation'),
(241525, 0, 0, 1, '', 54, 0, 100, 0, 0, 0, 0, 0, 0, '', 2, 250, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Amarakk - On summon beside the Lured Manifestation - faction that fights monsters'),
(241525, 0, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 49, 0, 0, 0, 0, 0, 0, 0, NULL, 19, 237658, 40, 0, 0, NULL, 0, 0, 0, 0, 'Amarakk - Linked - attack the Lured Manifestation');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceId` = 0 AND `SourceEntry` IN (241070, -99482445, 237236, 237284, 240469, 241214, 241220, 241280, 241315, 241317, 241327, 237668, 241648, 241652, 241653, 245168, 237605, 237606, 241646, 237681, 237684, 237658, 241524, 241525);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` IN (240469, 241214, 241220, 241280, 241315, 241317, 241648, 241652, 241653);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 32 AND `SourceGroup` = 5 AND `SourceEntry` IN (237668, 245703, 241648, 241652, 241653);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(22, 2, -99482445, 0, 0, 47, 0, 86859, 2, 0, '', 0, 0, 0, '', 'Orweyna - only with quest 86859 complete'),
(22, 2, -99482445, 0, 0, 47, 0, 86860, 2, 0, '', 0, 0, 0, '', 'Orweyna - only with quest 86860 complete'),
(22, 2, -99482445, 0, 0, 47, 0, 86861, 2, 0, '', 0, 0, 0, '', 'Orweyna - only with quest 86861 complete'),
(22, 5, 237284, 0, 0, 47, 0, 86858, 2, 0, '', 0, 0, 0, '', 'Amarakk - only with quest 86858 complete'),
(18, 240469, 1226636, 0, 0, 47, 0, 86855, 8, 0, '', 0, 0, 0, '', 'Wounded Defender spell click: quest 86855 taken and not complete'),
(18, 241214, 1226636, 0, 0, 47, 0, 86855, 8, 0, '', 0, 0, 0, '', 'Wounded Defender spell click: quest 86855 taken and not complete'),
(18, 241220, 1226636, 0, 0, 47, 0, 86855, 8, 0, '', 0, 0, 0, '', 'Wounded Defender spell click: quest 86855 taken and not complete'),
(18, 241280, 1226916, 0, 0, 47, 0, 86856, 8, 0, '', 0, 0, 0, '', 'Diminished Alndust spell click: quest 86856 taken and not complete'),
(18, 241315, 1226993, 0, 0, 48, 0, 457619, 0, 0, '', 0, 0, 0, '', 'Ward of the Shul''ka spell click: objective 457619 open'),
(18, 241317, 1226996, 0, 0, 48, 0, 459517, 0, 0, '', 0, 0, 0, '', 'Ward of the Shul''ka spell click: objective 459517 open'),
(18, 241317, 1226996, 0, 0, 48, 0, 457619, 0, 1, '', 0, 0, 0, '', 'Ward of the Shul''ka spell click: objective 457619 done'),
(22, 1, 241327, 0, 0, 48, 0, 459517, 0, 1, '', 0, 0, 0, '', 'Ward of the Shul''ka - only after the second ward'),
(22, 1, 241327, 0, 0, 48, 0, 459518, 0, 0, '', 0, 0, 0, '', 'Ward of the Shul''ka - only while this ward is open'),
(32, 5, 237668, 0, 0, 47, 0, 86858, 8, 0, '', 0, 0, 0, '', 'On''hiea is seen by a player whose quest 86858 is not complete'),
(32, 5, 245703, 0, 0, 47, 0, 86858, 10, 0, '', 0, 0, 0, '', 'The subdued On''hiea is seen by a player on quest 86858'),
(18, 241648, 1227658, 0, 0, 48, 0, 460202, 0, 0, '', 0, 0, 0, '', 'Ward of the Shul''ka spell click: objective 460202 open'),
(32, 5, 241648, 0, 0, 48, 0, 460202, 0, 0, '', 0, 0, 0, '', 'The unplaced ward is seen while objective 460202 is open'),
(18, 241652, 1239460, 0, 0, 48, 0, 460203, 0, 0, '', 0, 0, 0, '', 'Ward of the Shul''ka spell click: objective 460203 open'),
(32, 5, 241652, 0, 0, 48, 0, 460203, 0, 0, '', 0, 0, 0, '', 'The unplaced ward is seen while objective 460203 is open'),
(18, 241653, 1239461, 0, 0, 48, 0, 460204, 0, 0, '', 0, 0, 0, '', 'Ward of the Shul''ka spell click: objective 460204 open'),
(32, 5, 241653, 0, 0, 48, 0, 460204, 0, 0, '', 0, 0, 0, '', 'The unplaced ward is seen while objective 460204 is open'),
(22, 1, 241524, 0, 0, 29, 1, 237658, 40, 0, '', 0, 0, 0, '', 'Orweyna - only beside the Lured Manifestation'),
(22, 1, 241525, 0, 0, 29, 1, 237658, 40, 0, '', 0, 0, 0, '', 'Amarakk - only beside the Lured Manifestation');

-- The dialogue. The texts and their chains are the client's ConversationLine rows; a conversation id is the id of its first line +
-- 900000: the client data holds no conversation ids for these lines. The script lets the creature in the world speak.
DELETE FROM `conversation_template` WHERE `Id` IN (982020, 982096, 979855, 979935, 979870, 979871, 979942, 979960, 982591, 979961, 985615, 980739, 980270, 985636);
DELETE FROM `conversation_actors` WHERE `ConversationId` IN (982020, 982096, 979855, 979935, 979870, 979871, 979942, 979960, 982591, 979961, 985615, 980739, 980270, 985636);
DELETE FROM `conversation_line_template` WHERE `Id` IN (82020, 85603, 82096, 79855, 79935, 79869, 79870, 79959, 79871, 79877, 79942, 85607, 79881, 79883, 79882, 79960, 79893, 82591, 79961, 79897, 79898, 85615, 80739, 79962, 85619, 85620, 80270, 85636);
INSERT INTO `conversation_template` (`Id`, `FirstLineId`, `TextureKitId`, `Flags`, `ScriptName`, `VerifiedBuild`) VALUES
(982020, 82020, 0, 0, 'conversation_harandar_foundation_of_aln', 0),
(982096, 82096, 0, 0, 'conversation_harandar_foundation_of_aln', 0),
(979855, 79855, 0, 0, 'conversation_harandar_foundation_of_aln', 0),
(979935, 79935, 0, 0, 'conversation_harandar_foundation_of_aln', 0),
(979870, 79870, 0, 0, 'conversation_harandar_foundation_of_aln', 0),
(979871, 79871, 0, 0, 'conversation_harandar_foundation_of_aln', 0),
(979942, 79942, 0, 0, 'conversation_harandar_foundation_of_aln', 0),
(979960, 79960, 0, 0, 'conversation_harandar_foundation_of_aln', 0),
(982591, 82591, 0, 0, 'conversation_harandar_foundation_of_aln', 0),
(979961, 79961, 0, 0, 'conversation_harandar_foundation_of_aln', 0),
(985615, 85615, 0, 0, 'conversation_harandar_foundation_of_aln', 0),
(980739, 80739, 0, 0, 'conversation_harandar_foundation_of_aln', 0),
(980270, 80270, 0, 0, 'conversation_harandar_foundation_of_aln', 0),
(985636, 85636, 0, 0, 'conversation_harandar_foundation_of_aln', 0);
INSERT INTO `conversation_line_template` (`Id`, `UiCameraID`, `ActorIdx`, `Flags`, `ChatType`, `VerifiedBuild`) VALUES
(82020, 0, 0, 0, 0, 0),
(85603, 0, 0, 0, 0, 0),
(82096, 0, 0, 0, 0, 0),
(79855, 0, 0, 0, 0, 0),
(79935, 0, 0, 0, 0, 0),
(79869, 0, 0, 0, 0, 0),
(79870, 0, 0, 0, 0, 0),
(79959, 0, 0, 0, 0, 0),
(79871, 0, 0, 0, 0, 0),
(79877, 0, 0, 0, 2, 0),
(79942, 0, 0, 0, 0, 0),
(85607, 0, 0, 0, 0, 0),
(79881, 0, 1, 0, 0, 0),
(79883, 0, 0, 0, 0, 0),
(79882, 0, 1, 0, 0, 0),
(79960, 0, 0, 0, 1, 0),
(79893, 0, 1, 0, 0, 0),
(82591, 0, 0, 0, 0, 0),
(79961, 0, 0, 0, 0, 0),
(79897, 0, 0, 0, 0, 0),
(79898, 0, 0, 0, 0, 0),
(85615, 0, 0, 0, 0, 0),
(80739, 0, 0, 0, 0, 0),
(79962, 0, 0, 0, 0, 0),
(85619, 0, 1, 0, 0, 0),
(85620, 0, 0, 0, 0, 0),
(80270, 0, 0, 0, 0, 0),
(85636, 0, 0, 0, 0, 0);
INSERT INTO `conversation_actors` (`ConversationId`, `ConversationActorId`, `ConversationActorGuid`, `Idx`, `CreatureId`, `CreatureDisplayInfoId`, `NoActorObject`, `ActivePlayerObject`, `VerifiedBuild`) VALUES
(982020, 0, 0, 0, 237284, 137497, 0, 0, 0),
(982096, 0, 0, 0, 241070, 117116, 0, 0, 0),
(979855, 0, 0, 0, 241070, 117116, 0, 0, 0),
(979935, 0, 0, 0, 241070, 117116, 0, 0, 0),
(979870, 0, 0, 0, 241070, 117116, 0, 0, 0),
(979871, 0, 0, 0, 241070, 117116, 0, 0, 0),
(979942, 0, 0, 0, 241070, 117116, 0, 0, 0),
(979942, 0, 0, 1, 237284, 137497, 0, 0, 0),
(979960, 0, 0, 0, 237668, 141674, 0, 0, 0),
(979960, 0, 0, 1, 241070, 117116, 0, 0, 0),
(982591, 0, 0, 0, 237284, 137497, 0, 0, 0),
(979961, 0, 0, 0, 237284, 137497, 0, 0, 0),
(985615, 0, 0, 0, 241070, 117116, 0, 0, 0),
(980739, 0, 0, 0, 237284, 137497, 0, 0, 0),
(980739, 0, 0, 1, 241070, 117116, 0, 0, 0),
(980270, 0, 0, 0, 237284, 137497, 0, 0, 0),
(985636, 0, 0, 0, 237284, 137497, 0, 0, 0);

DELETE FROM `quest_objectives_completion_effect` WHERE `ObjectiveID` IN (459462, 457619, 459517, 459518);
INSERT INTO `quest_objectives_completion_effect` (`ObjectiveID`, `ConversationID`) VALUES
(459462, 979855),
(457619, 979870),
(459517, 979871),
(459518, 979942);
