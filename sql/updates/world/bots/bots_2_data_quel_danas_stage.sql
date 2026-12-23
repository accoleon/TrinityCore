-- Quel danas stage.

DELETE FROM `areatrigger` WHERE `SpawnId`=99401100;
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseId`, `ScriptName`, `Comment`) VALUES
(99401100, 99401100, 1, 2858, 11124.66, -4509.65, 79.46, 0.7435, 26775, 'SmartAreaTriggerAI', 'Sunwell Ramparts landing - credit 239653 for 88719');

DELETE FROM `areatrigger_create_properties` WHERE `Id`=99401100;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`) VALUES
(99401100, 1, 99401100, 1, 12, 12);

DELETE FROM `areatrigger_template` WHERE `Id`=99401100;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`) VALUES
(99401100, 1, 1);

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`) IN ((15, 39008, 8), (15, 90610, 0), (15, 90611, 0), (15, 90612, 0), (15, 90613, 0), (15, 90613, 1), (15, 90614, 0), (15, 90615, 0), (15, 90616, 0), (15, 90617, 0), (15, 90618, 0), (15, 90619, 0), (15, 90620, 0), (15, 90621, 0), (19, 0, 86805), (19, 0, 89012), (26, 26775, 16182), (26, 26776, 16182), (26, 26777, 16182), (26, 26778, 16182), (26, 26782, 16182), (28, 99401100, 1));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 39008, 8, 0, 0, 17, 0, 42045, 0, 0, '', 'Skip the Midnight introduction: only with achievement 42045'),
(15, 90610, 0, 0, 0, 47, 0, 86770, 8, 0, '', 'Option shown while quest 86770 is in progress'),
(15, 90611, 0, 0, 0, 47, 0, 86770, 8, 0, '', 'Option shown while quest 86770 is in progress'),
(15, 90612, 0, 0, 0, 47, 0, 86770, 8, 0, '', 'Option shown while quest 86770 is in progress'),
(15, 90613, 0, 0, 0, 47, 0, 89271, 8, 0, '', 'Option shown while quest 89271 is in progress'),
(15, 90613, 1, 0, 0, 47, 0, 89271, 8, 0, '', 'Option shown while quest 89271 is in progress'),
(15, 90614, 0, 0, 0, 47, 0, 86780, 8, 0, '', 'Option shown while quest 86780 is in progress'),
(15, 90615, 0, 0, 0, 47, 0, 86805, 8, 0, '', 'Option shown while quest 86805 is in progress'),
(15, 90616, 0, 0, 0, 47, 0, 86805, 8, 0, '', 'Option shown while quest 86805 is in progress'),
(15, 90617, 0, 0, 0, 47, 0, 86805, 8, 0, '', 'Option shown while quest 86805 is in progress'),
(15, 90618, 0, 0, 0, 47, 0, 86805, 8, 0, '', 'Option shown while quest 86805 is in progress'),
(15, 90619, 0, 0, 0, 47, 0, 86805, 8, 0, '', 'Option shown while quest 86805 is in progress'),
(15, 90620, 0, 0, 0, 47, 0, 86805, 8, 0, '', 'Option shown while quest 86805 is in progress'),
(15, 90621, 0, 0, 0, 47, 0, 86805, 8, 0, '', 'Option shown while quest 86805 is in progress'),
(19, 0, 86805, 0, 0, 8, 0, 86770, 0, 0, '', 'The Hour of Need: Champions of Quel\'Danas rewarded'),
(19, 0, 86805, 0, 0, 8, 0, 86780, 0, 0, '', 'The Hour of Need: Where Heroes Hold rewarded'),
(19, 0, 86805, 0, 0, 8, 0, 89271, 0, 0, '', 'The Hour of Need: My Son rewarded'),
(19, 0, 89012, 0, 0, 9, 0, 86805, 0, 0, '', 'A Safe Path: The Hour of Need in progress'),
(19, 0, 89012, 0, 1, 8, 0, 86805, 0, 0, '', 'A Safe Path: The Hour of Need rewarded'),
(26, 26775, 16182, 0, 0, 47, 0, 86769, 1, 0, '', 'Apply Phase 26775 if quest 86769 state mask 1'),
(26, 26776, 16182, 0, 0, 47, 0, 86769, 74, 0, '', 'Apply Phase 26776 if quest 86769 state mask 74'),
(26, 26776, 16182, 0, 0, 47, 0, 86805, 1, 0, '', 'Apply Phase 26776 if quest 86805 state mask 1'),
(26, 26777, 16182, 0, 0, 47, 0, 86769, 64, 0, '', 'Apply Phase 26777 if quest 86769 state mask 64'),
(26, 26777, 16182, 0, 0, 47, 0, 86805, 1, 0, '', 'Apply Phase 26777 if quest 86805 state mask 1'),
(26, 26778, 16182, 0, 0, 47, 0, 86805, 10, 0, '', 'Apply Phase 26778 if quest 86805 state mask 10'),
(26, 26778, 16182, 0, 1, 47, 0, 89012, 10, 0, '', 'Apply Phase 26778 if quest 89012 state mask 10'),
(26, 26782, 16182, 0, 0, 47, 0, 86805, 10, 0, '', 'Apply Phase 26782 if quest 86805 state mask 10'),
(26, 26782, 16182, 0, 0, 47, 0, 89012, 1, 0, '', 'Apply Phase 26782 if quest 89012 state mask 1'),
(28, 99401100, 1, 0, 0, 47, 0, 88719, 8, 0, '', 'Only trigger areatrigger when quest 88719 is in progress');

DELETE FROM `creature` WHERE `guid` IN (99400700, 99400701, 99400702, 99400703, 99400704, 99400705, 99400706, 99400707, 99400708, 99400709, 99400710, 99400711, 99400712, 99400713, 99400715, 99400716, 99400717, 99400718, 99400719, 99400720, 99400721, 99400722, 99400723, 99400724, 99400725, 99400726, 99400727, 99400728, 99400729, 99400730);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `PhaseId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99400700, 236692, 2858, 16182, 26775, 11151.11, -4485.33, 80.05, 3.8851, 300),
(99400701, 236896, 2858, 16182, 26775, 11154.11, -4483.33, 79.72, 3.8851, 300),
(99400702, 236906, 2858, 16182, 26775, 11153.11, -4488.33, 79.97, 3.8851, 300),
(99400703, 236693, 2858, 16182, 26776, 11020.34, -4405.33, 79.79, 0, 300),
(99400704, 236906, 2858, 16182, 26776, 11014.15, -4404.37, 79.78, 0, 300),
(99400705, 236657, 2858, 16182, 26776, 11018.52, -4267.44, 66.9, 0, 300),
(99400706, 237211, 2858, 16182, 26776, 11149.56, -4382.46, 55.98, 0, 300),
(99400707, 236959, 2858, 16182, 26776, 10868, -4352.7, 53.66, 0, 300),
(99400708, 236789, 2858, 16182, 26776, 10882.36, -4285.5, 71.25, 0, 300),
(99400709, 236954, 2858, 16182, 26777, 11032.5, -4064.21, 66.64, 0, 300),
(99400710, 236896, 2858, 16182, 26777, 11026.95, -4065.49, 66.63, 0, 300),
(99400711, 237222, 2858, 16182, 26782, 11024.95, -4063.49, 66.63, 0, 300),
(99400712, 236961, 2858, 16182, 26778, 10754.73, -4255.57, 17.69, 0, 300),
(99400713, 240573, 2858, 16182, 26778, 10851.8, -4250.13, 17.76, 0, 300),
(99400715, 238856, 2858, 16182, 26776, 10910, -4142, 54.3, 0, 120),
(99400716, 238855, 2858, 16182, 26776, 10886, -4142, 54.8, 0.73, 120),
(99400717, 238788, 2858, 16182, 26776, 10934, -4142, 55.4, 1.46, 120),
(99400718, 238872, 2858, 16182, 26776, 10910, -4118, 54.5, 2.19, 120),
(99400719, 238874, 2858, 16182, 26776, 10886, -4166, 54.8, 2.92, 120),
(99400720, 239390, 2858, 16182, 26776, 10886, -4118, 56.2, 3.65, 120),
(99400721, 252487, 2858, 16182, 26776, 10934, -4118, 54.7, 4.38, 120),
(99400722, 238856, 2858, 16182, 26776, 10862, -4150, 54.1, 5.11, 120),
(99400723, 238790, 2858, 16182, 26776, 10910, -4094, 55.3, 5.84, 120),
(99400724, 238855, 2858, 16182, 26776, 10862, -4126, 54.6, 0.29, 120),
(99400725, 238872, 2858, 16182, 26776, 10886, -4094, 54.6, 1.02, 120),
(99400726, 239864, 2858, 16182, 26776, 10934, -4094, 54.7, 1.75, 120),
(99400727, 238874, 2858, 16182, 26776, 10894, -4190, 59.5, 2.48, 120),
(99400728, 249655, 2858, 16182, 26776, 10958, -4102, 59.1, 3.21, 120),
(99400729, 252487, 2858, 16182, 26776, 10910, -4070, 59.1, 3.94, 120),
(99400730, 239390, 2858, 16182, 26776, 10870, -4206, 58.3, 4.67, 120);

UPDATE `creature_questender` SET `VerifiedBuild`=0 WHERE `id`=236961 AND `quest`=86805;

DELETE FROM `creature_queststarter` WHERE `id` IN (236692, 236896, 236906, 236959, 237222);
DELETE FROM `creature_queststarter` WHERE `id`=236693 AND `quest`=86770;
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(236692, 86769),
(236693, 86770),
(236896, 86805),
(236906, 86780),
(236906, 89271),
(236959, 89012),
(237222, 89012);

UPDATE `creature_template` SET `faction`=35, `npcflag`=2, `AIName`='SmartAI' WHERE `entry` IN (236692, 236896);
UPDATE `creature_template` SET `faction`=35, `npcflag`=2 WHERE `entry` IN (236693, 236906, 236954, 237222);
UPDATE `creature_template` SET `faction`=35, `npcflag`=1, `AIName`='SmartAI' WHERE `entry` IN (236789, 237211, 240068, 240073, 240075, 240125, 240152, 240156);
UPDATE `creature_template` SET `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=236959;
UPDATE `creature_template` SET `faction`=14 WHERE `entry` IN (238788, 238790, 238855, 238856, 238872, 238874, 239390, 239864, 240478, 249655, 252487);
UPDATE `creature_template` SET `faction`=35, `npcflag`=16777216, `AIName`='SmartAI' WHERE `entry` IN (239455, 240543);
UPDATE `creature_template` SET `faction`=35, `unit_flags`=33554944, `AIName`='SmartAI', `flags_extra`=128 WHERE `entry`=240573;

DELETE FROM `creature_template_difficulty` WHERE `Entry` IN (238788, 238790, 238855, 238856, 238872, 238874, 239390, 239864, 240478, 249655, 252487);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `CreatureDifficultyID`, `TypeFlags`, `TypeFlags2`) VALUES
(238788, 0, 2718, 11, 1.2, 317858, 0, 512),
(238790, 0, 2718, 11, 2, 317860, 0, 512),
(238855, 0, 2718, 11, 1, 317927, 0, 0),
(238856, 0, 2718, 11, 1.2, 317928, 0, 0),
(238872, 0, 2718, 11, 6, 317944, 0, 0),
(238874, 0, 2718, 11, 1.5, 317946, 0, 0),
(239390, 0, 2718, 11, 12, 318532, 2097256, 0),
(239864, 0, 2718, 11, 6, 319019, 72, 65536),
(240478, 0, 2718, 11, 6, 319676, 2147483720, 0),
(249655, 0, 2718, 11, 2, 329241, 0, 0),
(252487, 0, 2718, 11, 1, 333327, 0, 0);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (236657, 236789, 236959, 237211, 238756, 240068, 240073, 240074, 240075, 240125, 240152, 240156);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(236657, 90610),
(236789, 90612),
(236959, 90613),
(237211, 90611),
(238756, 90614),
(240068, 90615),
(240073, 90616),
(240074, 90621),
(240075, 90618),
(240125, 90620),
(240152, 90617),
(240156, 90619);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (90610, 90611, 90612, 90613, 90614, 90615, 90616, 90617, 90618, 90619, 90620, 90621);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(90610, 906101),
(90611, 906103),
(90612, 906102),
(90613, 906104),
(90614, 906105),
(90615, 906105),
(90616, 906105),
(90617, 906105),
(90618, 906105),
(90619, 906105),
(90620, 906105),
(90621, 906105);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (90610, 90611, 90612, 90613, 90614, 90615, 90616, 90617, 90618, 90619, 90620, 90621);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(90610, 132514, 0, 'The Vanguard rallies at Sunstrider Rise.'),
(90611, 132513, 0, 'The Vanguard rallies at Sunstrider Rise.'),
(90612, 132515, 0, 'The Vanguard rallies at Sunstrider Rise.'),
(90613, 132388, 0, 'Your father sent me to find you.'),
(90613, 132387, 1, 'We must rally the Vanguard.'),
(90613, 132389, 2, 'What happened to you?'),
(90614, 132365, 0, 'Join me in battle!'),
(90615, 132653, 0, 'Arator and I will see you safely to the boats.'),
(90616, 132656, 0, 'Arator and I will see you safely to the boats.'),
(90617, 132685, 0, 'Arator and I will see you safely to the boats.'),
(90618, 132654, 0, 'Arator and I will see you safely to the boats.'),
(90619, 132686, 0, 'Arator and I will see you safely to the boats.'),
(90620, 132670, 0, 'Arator and I will see you safely to the boats.'),
(90621, 132655, 0, 'Arator and I will see you safely to the boats.');

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (239455, 240543);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(239455, 1246659, 1),
(240543, 1246659, 1);

DELETE FROM `npc_text` WHERE `ID` IN (906101, 906102, 906103, 906104, 906105);
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`) VALUES
(906101, 1, 283169),
(906102, 1, 283177),
(906103, 1, 283179),
(906104, 1, 282408),
(906105, 1, 285656);

DELETE FROM `phase_area` WHERE `AreaId`=16182 AND `PhaseId` IN (26775, 26776, 26777, 26778, 26782);
INSERT INTO `phase_area` (`AreaId`, `PhaseId`, `Comment`) VALUES
(16182, 26775, 'Sunwell Ramparts (Liadrin 236692): Last Bastion of the Light 86769 not yet taken'),
(16182, 26776, 'Parhelion Plaza and the 86780 kill zone: 86769 taken or rewarded, The Hour of Need 86805 not yet taken'),
(16182, 26777, 'Sunstrider Rise: 86769 rewarded, The Hour of Need 86805 not yet taken'),
(16182, 26778, 'Silver Landing: The Hour of Need 86805 or A Safe Path 89012 in progress or complete'),
(16182, 26782, 'Arator next to the player: 86805 in progress or complete, A Safe Path 89012 not yet taken');

UPDATE `quest_template` SET `RewardSpell`=0 WHERE `ID` IN (86770, 86780, 89271);

DELETE FROM `smart_scripts` WHERE (`entryorguid`, `source_type`) IN ((236657, 0), (236789, 0), (236896, 0), (236959, 0), (237211, 0), (238756, 0), (239455, 0), (99401100, 12));
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND (`entryorguid`, `id`, `link`) IN ((240068, 0, 1), (240068, 1, 2), (240068, 2, 3), (240068, 3, 4), (240073, 0, 1), (240073, 1, 2), (240073, 2, 3), (240073, 3, 4), (240074, 0, 1), (240074, 1, 2), (240074, 2, 3), (240074, 3, 4), (240075, 0, 1), (240075, 1, 2), (240075, 2, 3), (240075, 3, 4), (240125, 0, 1), (240125, 1, 2), (240125, 2, 3), (240125, 3, 4), (240152, 0, 1), (240152, 1, 2), (240152, 2, 3), (240152, 3, 4), (240156, 0, 1), (240156, 1, 2), (240156, 2, 3), (240156, 3, 4), (240543, 0, 1), (240543, 1, 2), (241677, 2, 3), (241677, 3, 0));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(236657, 0, 0, 1, 62, 90610, 0, 72, 0, 0, 7, 'On gossip 0 from menu 90610 selected - Close gossip, recruit credit 236657'),
(236657, 0, 1, 0, 61, 0, 0, 33, 236657, 0, 7, 'Linked - On gossip 0 from menu 90610 selected - Close gossip, recruit credit 236657'),
(236789, 0, 0, 1, 62, 90612, 0, 72, 0, 0, 7, 'On gossip 0 from menu 90612 selected - Close gossip, recruit credit 236789'),
(236789, 0, 1, 0, 61, 0, 0, 33, 236789, 0, 7, 'Linked - On gossip 0 from menu 90612 selected - Close gossip, recruit credit 236789'),
(236896, 0, 0, 0, 19, 86805, 0, 33, 242748, 0, 7, 'On quest 86805 accepted - Give kill credit 242748 (Agree to help Lorthemar)'),
(236959, 0, 0, 1, 62, 90613, 0, 72, 0, 0, 7, 'On gossip 0 from menu 90613 selected - Close gossip, Arator assists credit'),
(236959, 0, 1, 0, 61, 0, 0, 33, 236959, 0, 7, 'Linked - On gossip 0 from menu 90613 selected - Close gossip, Arator assists credit'),
(236959, 0, 2, 3, 62, 90613, 1, 72, 0, 0, 7, 'On gossip 1 from menu 90613 selected - Close gossip, Arator assists credit'),
(236959, 0, 3, 0, 61, 0, 0, 33, 236959, 0, 7, 'Linked - On gossip 1 from menu 90613 selected - Close gossip, Arator assists credit'),
(236959, 0, 4, 0, 62, 90613, 2, 72, 0, 0, 7, 'On gossip 2 from menu 90613 selected - Close gossip'),
(237211, 0, 0, 1, 62, 90611, 0, 72, 0, 0, 7, 'On gossip 0 from menu 90611 selected - Close gossip, recruit credit 237211'),
(237211, 0, 1, 0, 61, 0, 0, 33, 237211, 0, 7, 'Linked - On gossip 0 from menu 90611 selected - Close gossip, recruit credit 237211'),
(238756, 0, 0, 1, 62, 90614, 0, 72, 0, 0, 7, 'On gossip 0 from menu 90614 selected - Close gossip, recruit credit 238756, despawn'),
(238756, 0, 1, 2, 61, 0, 0, 33, 238756, 0, 7, 'Linked - On gossip 0 from menu 90614 selected - Close gossip, recruit credit 238756, despawn'),
(238756, 0, 2, 0, 61, 0, 0, 41, 2500, 120, 1, 'Linked - On gossip 0 from menu 90614 selected - Close gossip, recruit credit 238756, despawn'),
(239455, 0, 0, 1, 73, 0, 0, 33, 239455, 0, 7, 'On spellclick - Give kill credit 239455 (Injured Defender healed), despawn'),
(239455, 0, 1, 0, 61, 0, 0, 41, 2500, 300, 1, 'Linked - On spellclick - Give kill credit 239455 (Injured Defender healed), despawn'),
(240068, 0, 0, 1, 62, 90615, 0, 72, 0, 0, 7, 'On gossip 0 from menu 90615 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240068 and 240576, ran off'),
(240068, 0, 1, 2, 61, 0, 0, 85, 1224587, 2, 7, 'Linked - On gossip 0 from menu 90615 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240068 and 240576, ran off'),
(240068, 0, 2, 3, 61, 0, 0, 33, 240068, 0, 7, 'Linked - On gossip 0 from menu 90615 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240068 and 240576, ran off'),
(240068, 0, 3, 4, 61, 0, 0, 33, 240576, 0, 7, 'Linked - On gossip 0 from menu 90615 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240068 and 240576, ran off'),
(240073, 0, 0, 1, 62, 90616, 0, 72, 0, 0, 7, 'On gossip 0 from menu 90616 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240073 and 240576, ran off'),
(240073, 0, 1, 2, 61, 0, 0, 85, 1224587, 2, 7, 'Linked - On gossip 0 from menu 90616 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240073 and 240576, ran off'),
(240073, 0, 2, 3, 61, 0, 0, 33, 240073, 0, 7, 'Linked - On gossip 0 from menu 90616 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240073 and 240576, ran off'),
(240073, 0, 3, 4, 61, 0, 0, 33, 240576, 0, 7, 'Linked - On gossip 0 from menu 90616 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240073 and 240576, ran off'),
(240074, 0, 0, 1, 62, 90621, 0, 72, 0, 0, 7, 'On gossip 0 from menu 90621 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240074 and 240576, ran off'),
(240074, 0, 1, 2, 61, 0, 0, 85, 1224587, 2, 7, 'Linked - On gossip 0 from menu 90621 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240074 and 240576, ran off'),
(240074, 0, 2, 3, 61, 0, 0, 33, 240074, 0, 7, 'Linked - On gossip 0 from menu 90621 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240074 and 240576, ran off'),
(240074, 0, 3, 4, 61, 0, 0, 33, 240576, 0, 7, 'Linked - On gossip 0 from menu 90621 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240074 and 240576, ran off'),
(240075, 0, 0, 1, 62, 90618, 0, 72, 0, 0, 7, 'On gossip 0 from menu 90618 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240075 and 240576, ran off'),
(240075, 0, 1, 2, 61, 0, 0, 85, 1224587, 2, 7, 'Linked - On gossip 0 from menu 90618 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240075 and 240576, ran off'),
(240075, 0, 2, 3, 61, 0, 0, 33, 240075, 0, 7, 'Linked - On gossip 0 from menu 90618 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240075 and 240576, ran off'),
(240075, 0, 3, 4, 61, 0, 0, 33, 240576, 0, 7, 'Linked - On gossip 0 from menu 90618 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240075 and 240576, ran off'),
(240125, 0, 0, 1, 62, 90620, 0, 72, 0, 0, 7, 'On gossip 0 from menu 90620 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240125 and 240576, ran off'),
(240125, 0, 1, 2, 61, 0, 0, 85, 1224587, 2, 7, 'Linked - On gossip 0 from menu 90620 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240125 and 240576, ran off'),
(240125, 0, 2, 3, 61, 0, 0, 33, 240125, 0, 7, 'Linked - On gossip 0 from menu 90620 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240125 and 240576, ran off'),
(240125, 0, 3, 4, 61, 0, 0, 33, 240576, 0, 7, 'Linked - On gossip 0 from menu 90620 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240125 and 240576, ran off'),
(240152, 0, 0, 1, 62, 90617, 0, 72, 0, 0, 7, 'On gossip 0 from menu 90617 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240152 and 240576, ran off'),
(240152, 0, 1, 2, 61, 0, 0, 85, 1224587, 2, 7, 'Linked - On gossip 0 from menu 90617 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240152 and 240576, ran off'),
(240152, 0, 2, 3, 61, 0, 0, 33, 240152, 0, 7, 'Linked - On gossip 0 from menu 90617 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240152 and 240576, ran off'),
(240152, 0, 3, 4, 61, 0, 0, 33, 240576, 0, 7, 'Linked - On gossip 0 from menu 90617 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240152 and 240576, ran off'),
(240156, 0, 0, 1, 62, 90619, 0, 72, 0, 0, 7, 'On gossip 0 from menu 90619 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240156 and 240576, ran off'),
(240156, 0, 1, 2, 61, 0, 0, 85, 1224587, 2, 7, 'Linked - On gossip 0 from menu 90619 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240156 and 240576, ran off'),
(240156, 0, 2, 3, 61, 0, 0, 33, 240156, 0, 7, 'Linked - On gossip 0 from menu 90619 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240156 and 240576, ran off'),
(240156, 0, 3, 4, 61, 0, 0, 33, 240576, 0, 7, 'Linked - On gossip 0 from menu 90619 selected - Close gossip, civilian rescued (spell 1224587 credits 240050), credits 240156 and 240576, ran off'),
(240543, 0, 0, 1, 73, 0, 0, 85, 1224587, 2, 7, 'On spellclick - Cast spell 1224587 (credit 240050, Civilian Rescued), credit 240543 (Heal Targets), despawn'),
(240543, 0, 1, 2, 61, 0, 0, 33, 240543, 0, 7, 'Linked - On spellclick - Cast spell 1224587 (credit 240050, Civilian Rescued), credit 240543 (Heal Targets), despawn'),
(241677, 0, 2, 3, 62, 39008, 3, 85, 1260848, 2, 7, 'On gossip action 3 from menu 39008 selected - Gossip player: Cast Light\'s Summons (credit 241691, teleport to Quel\'Danas)'),
(241677, 0, 3, 0, 61, 0, 0, 72, 0, 0, 7, 'Linked - On gossip action 3 from menu 39008 selected - Gossip player: Cast Light\'s Summons (credit 241691, teleport to Quel\'Danas)'),
(99401100, 12, 0, 0, 46, 0, 0, 33, 239653, 0, 7, 'On AreaTrigger enter - reward Credit 239653 (Travel to Quel\'Danas) to Invoker');

DELETE FROM `spell_linked_spell` WHERE `spell_trigger`=1227749;
INSERT INTO `spell_linked_spell` (`spell_trigger`, `spell_effect`, `type`, `comment`) VALUES
(1227749, 1260848, 0, 'Light\'s Summon item: cast Light\'s Summons (credit 241691 and teleport to the Sunwell Ramparts)');

DELETE FROM `spell_target_position` WHERE `ID`=1260848;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`) VALUES
(1260848, 2, 0, 2858, 11124.66, -4509.65, 79.46, 0.7435);
