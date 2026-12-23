-- Prey on the Coiled Isle: the questline from Anguish Island to A Ghostly Nightmare, the Curse of the Isle, the Ossified Relics, the
-- Haunted Braziers and Ral'kala. Positions are the route guides' map points at the server's ground height. A value marked
-- "estimate" has no source.
-- Quest order
-- Creatures: hostile ones, scripts, scaling to the isle's level (ContentTuning 5381, the quests')
-- 258928 takes the control immunities most bosses have (estimate); her Chain Lightning stays interruptible
-- Portals between Astalor's Sanctum and Tokka's Landing
-- Spawns: the portals, the Image of Astalor, the three braziers and, as an estimate, snakes beside every second relic
-- Gossip. Option 140339 is the retail id; the other options have no known id.
-- Gameobjects: the relics' display is a stand-in (their display id is unknown), and entry 9121378 stands for the rock, whose id is unknown
-- Loot. Estimates: every amount and chance but the Voidlight Marl and Remnant of Anguish amounts (a video lists 44 and 20)
-- Prey: Anguish Island, "Locate Astalor's servant": the area around Sanctum Attendant Ethrandil

DELETE FROM `areatrigger` WHERE `SpawnId`=99840001;
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `Comment`) VALUES
(99840001, 42857, 1, 0, 5949.4, -12074.9, 139.4, 0, 'Coiled Isle: Sanctum Attendant Ethrandil');

DELETE FROM `areatrigger_create_properties` WHERE `Id`=42857;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`) VALUES
(42857, 1, 42857, 0, 10, 10);

DELETE FROM `areatrigger_template` WHERE `Id`=42857;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(42857, 0);

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`) IN ((1, 261372, 274422), (1, 261375, 274422), (1, 261377, 274422), (15, 912137801, 0), (15, 912137801, 1), (15, 912137802, 0), (15, 912137802, 1), (15, 912137802, 2), (15, 912137802, 3), (18, 265506, 1295001), (32, 5, 265151), (32, 8, 652482), (32, 8, 653064), (32, 8, 673863));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(1, 261372, 274422, 0, 0, 1, 0, 1302988, 0, 0, '', 0, 'Ossified Relic drops while cursed'),
(1, 261375, 274422, 0, 0, 1, 0, 1302988, 0, 0, '', 0, 'Ossified Relic drops while cursed'),
(1, 261377, 274422, 0, 0, 1, 0, 1302988, 0, 0, '', 0, 'Ossified Relic drops while cursed'),
(15, 912137801, 0, 0, 0, 1, 0, 1302988, 0, 0, '', 1, 'Image of Astalor: accept the curse while not cursed'),
(15, 912137801, 0, 0, 0, 47, 0, 96503, 74, 0, '', 0, 'Image of Astalor: accept the curse with A Ghostly Nightmare in the log, complete or rewarded'),
(15, 912137801, 1, 0, 0, 1, 0, 1302988, 0, 0, '', 0, 'Image of Astalor: end the curse while cursed'),
(15, 912137802, 0, 0, 0, 2, 0, 274422, 1, 0, '', 0, 'Haunted Brazier: 1 Ossified Relic'),
(15, 912137802, 1, 0, 0, 2, 0, 274422, 5, 0, '', 0, 'Haunted Brazier: 5 Ossified Relics'),
(15, 912137802, 2, 0, 0, 2, 0, 274422, 10, 0, '', 0, 'Haunted Brazier: 10 Ossified Relics'),
(15, 912137802, 3, 0, 0, 2, 0, 274422, 50, 0, '', 0, 'Haunted Brazier: 50 Ossified Relics'),
(18, 265506, 1295001, 0, 0, 47, 0, 96466, 74, 0, '', 0, 'Portal to the Coiled Isle: Prey: Anguish Island in the log, complete or rewarded'),
(32, 5, 265151, 0, 0, 1, 0, 1302988, 0, 0, '', 0, 'Haunted Brazier: seen while cursed'),
(32, 8, 652482, 0, 0, 1, 0, 1302988, 0, 0, '', 0, 'Ossified Relic: seen while cursed'),
(32, 8, 653064, 0, 0, 1, 0, 1302988, 0, 0, '', 0, 'Ossified Relic: seen while cursed'),
(32, 8, 673863, 0, 0, 1, 0, 1302988, 0, 0, '', 0, 'Ossified Relic: seen while cursed');

DELETE FROM `creature` WHERE `guid` IN (99840001, 99840002, 99840003, 99840004, 99840005, 99840006, 99840007, 99840008, 99840009, 99840010, 99840011, 99840012, 99840013, 99840014, 99840015, 99840016, 99840017, 99840018, 99840019, 99840020, 99840021, 99840022, 99840023, 99840024, 99840025, 99840026, 99840027);
INSERT INTO `creature` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99840001, 265506, 8510.67, -4931.33, 26.53, 1.57, 300, 0, 0),
(99840002, 265505, 5949.76, -12069.94, 139.53, 1.57, 300, 0, 0),
(99840003, 266481, 5937.19, -12073.22, 138.35, 3.1, 300, 0, 0),
(99840004, 265151, 6136.17, -12916.18, 0.17, 0, 60, 0, 0),
(99840005, 265151, 5051.59, -9721.46, 251.76, 0, 60, 0, 0),
(99840006, 265151, 6290.88, -11640.26, 75.34, 0, 60, 0, 0),
(99840007, 261372, 6732.03, -11985.48, 121.89, 0, 300, 4, 1),
(99840008, 261375, 5053.15, -11116.11, 191.78, 1.4, 300, 4, 1),
(99840009, 261377, 6569.5, -12839.55, 20.54, 2.8, 300, 4, 1),
(99840010, 261372, 4132.43, -12362.17, 115.89, 4.2, 300, 4, 1),
(99840011, 261375, 6954.83, -11173.17, 152.08, 5.6, 300, 4, 1),
(99840012, 261377, 6789.87, -11023.34, 121.99, 0.72, 300, 4, 1),
(99840013, 261372, 6757.51, -11685.28, 89.09, 2.12, 300, 4, 1),
(99840014, 261375, 6680.88, -11921.09, 115.39, 3.52, 300, 4, 1),
(99840015, 261377, 6690.42, -12030.65, 115.41, 4.92, 300, 4, 1),
(99840016, 261372, 6184.25, -12863.23, 0.92, 0.04, 300, 4, 1),
(99840017, 261375, 5959.3, -12851.92, 21.94, 1.44, 300, 4, 1),
(99840018, 261377, 5469.28, -12552.34, 48.68, 2.84, 300, 4, 1),
(99840019, 261372, 5194.79, -12517.69, 20.34, 4.24, 300, 4, 1),
(99840020, 261375, 5619.88, -13220.92, 32.92, 5.64, 300, 4, 1),
(99840021, 261377, 4603.08, -11909.22, 124.75, 0.76, 300, 4, 1),
(99840022, 261372, 4482.77, -11986.31, 113.34, 2.16, 300, 4, 1),
(99840023, 261375, 4433.85, -12378.23, 99.7, 3.56, 300, 4, 1),
(99840024, 261377, 5190.72, -11370.25, 174.08, 4.96, 300, 4, 1),
(99840025, 261372, 5390.34, -11149.48, 186.14, 0.08, 300, 4, 1),
(99840026, 261375, 5948.12, -11238.64, 133.22, 1.48, 300, 4, 1),
(99840027, 261377, 5807.11, -10936.49, 206.52, 2.88, 300, 4, 1);

DELETE FROM `creature_loot_template` WHERE `Entry` IN (258928, 261372, 261375, 261377);
INSERT INTO `creature_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `MinCount`, `MaxCount`, `Comment`) VALUES
(258928, 0, 263874, 5, 1, 1, 'Emerald-Encrusted Amani Ritual Skull'),
(258928, 0, 273000, 100, 1, 1, 'Corrosive Soul'),
(258928, 0, 275659, 1, 1, 1, 'Hexflame Reaver'),
(258928, 0, 276207, 5, 1, 1, 'Preyhunter\'s Masquerade'),
(258928, 0, 278154, 10, 1, 1, 'Hooked Net Trap'),
(258928, 0, 278572, 3, 1, 1, 'Pale Hexscale'),
(258928, 2, 3316, 100, 44, 44, 'Voidlight Marl'),
(258928, 2, 3392, 100, 20, 20, 'Remnant of Anguish'),
(258928, 2, 3448, 100, 100, 100, 'Corrosive Coin'),
(261372, 0, 274422, 10, 1, 1, 'Ossified Relic'),
(261375, 0, 274422, 10, 1, 1, 'Ossified Relic'),
(261377, 0, 274422, 10, 1, 1, 'Ossified Relic');

UPDATE `creature_template` SET `faction`=14, `Classification`=1, `CreatureImmunitiesId`=-173, `ScriptName`='npc_ralkala' WHERE `entry`=258928;
UPDATE `creature_template` SET `faction`=14 WHERE `entry` IN (261372, 261375, 261377);
UPDATE `creature_template` SET `faction`=14, `ScriptName`='npc_coiled_isle_toxic_snare' WHERE `entry`=261732;
UPDATE `creature_template` SET `faction`=14, `ScriptName`='npc_coiled_isle_ambusher' WHERE `entry` IN (261795, 261796, 262439);
UPDATE `creature_template` SET `faction`=14, `ScriptName`='npc_ralkala_earth_tomb' WHERE `entry`=262353;
UPDATE `creature_template` SET `faction`=35, `npcflag`=1, `ScriptName`='npc_haunted_brazier' WHERE `entry`=265151;
UPDATE `creature_template` SET `faction`=35, `npcflag`=16777216 WHERE `entry` IN (265505, 265506);
UPDATE `creature_template` SET `faction`=35, `npcflag`=1, `ScriptName`='npc_image_of_astalor_coiled_isle' WHERE `entry`=266481;

DELETE FROM `creature_template_difficulty` WHERE `Entry` IN (258928, 261372, 261375, 261377, 261732, 261795, 261796, 262353, 262439);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `CreatureDifficultyID`, `TypeFlags`, `TypeFlags2`, `LootID`) VALUES
(258928, 0, 5381, 11, 10, 342066, 72, 0, 258928),
(261372, 0, 5381, 11, 1, 344606, 1, 0, 261372),
(261375, 0, 5381, 11, 0.3, 344610, 1, 0, 261375),
(261377, 0, 5381, 11, 1, 344612, 1, 0, 261377),
(261732, 0, 5381, 11, 1, 344971, 1610612752, 117440518, 0),
(261795, 0, 5381, 11, 1, 345034, 0, 0, 0),
(261796, 0, 5381, 11, 2, 345035, 0, 0, 0),
(262353, 0, 5381, 11, 0.25, 345650, 2097224, 4, 0),
(262439, 0, 5381, 11, 1, 345736, 1, 0, 0);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (265151, 266481);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(265151, 912137802),
(266481, 912137801);

DELETE FROM `creature_text` WHERE `CreatureID`=258928;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Probability`, `comment`) VALUES
(258928, 0, 0, 'There are scarier things on dis island than snakes!', 12, 100, 'Ral\'kala appears');

DELETE FROM `gameobject` WHERE `guid` IN (99840001, 99840002, 99840003, 99840004, 99840005, 99840006, 99840007, 99840008, 99840009, 99840010, 99840011, 99840012, 99840013, 99840014, 99840015, 99840016, 99840017, 99840018, 99840019, 99840020, 99840021, 99840022, 99840023, 99840024, 99840025, 99840026, 99840027, 99840028, 99840029, 99840030, 99840031, 99840032, 99840033, 99840034, 99840035, 99840036, 99840037, 99840038, 99840039, 99840040, 99840041, 99840042);
INSERT INTO `gameobject` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99840001, 9121378, 5934.45, -12074.04, 138.21, 1, 60, 255, 1),
(99840002, 652482, 6726.03, -11985.48, 121.39, 1, 300, 255, 1),
(99840003, 653064, 5853.55, -10930.14, 181.08, 1, 300, 255, 1),
(99840004, 673863, 5052.13, -11122.02, 191.28, 1, 300, 255, 1),
(99840005, 652482, 5051.59, -9682.92, 252.96, 1, 300, 255, 1),
(99840006, 653064, 6575.15, -12841.56, 20.04, 1, 300, 255, 1),
(99840007, 673863, 5175.68, -12624.26, 30.08, 1, 300, 255, 1),
(99840008, 652482, 4135.37, -12356.94, 115.39, 1, 300, 255, 1),
(99840009, 653064, 6878.75, -10999.42, 149.4, 1, 300, 255, 1),
(99840010, 673863, 6950.18, -11169.38, 151.58, 1, 300, 255, 1),
(99840011, 652482, 6925.45, -11222.32, 129.42, 1, 300, 255, 1),
(99840012, 653064, 6785.35, -11027.28, 121.49, 1, 300, 255, 1),
(99840013, 673863, 6832.05, -11651.41, 76.34, 1, 300, 255, 1),
(99840014, 652482, 6760.63, -11690.41, 88.59, 1, 300, 255, 1),
(99840015, 653064, 6749.64, -11952.32, 126.45, 1, 300, 255, 1),
(99840016, 673863, 6686.46, -11918.89, 114.89, 1, 300, 255, 1),
(99840017, 652482, 6697.45, -11960.68, 116.6, 1, 300, 255, 1),
(99840018, 653064, 6689.2, -12024.77, 114.91, 1, 300, 255, 1),
(99840019, 673863, 6527.13, -12699.04, 20.64, 1, 300, 255, 1),
(99840020, 652482, 6178.25, -12863.43, 0.42, 1, 300, 255, 1),
(99840021, 653064, 6186.49, -13027.82, 1.12, 1, 300, 255, 1),
(99840022, 673863, 5958.48, -12857.86, 21.44, 1, 300, 255, 1),
(99840023, 652482, 5686.52, -12456.64, 61.79, 1, 300, 255, 1),
(99840024, 653064, 5475, -12554.16, 48.18, 1, 300, 255, 1),
(99840025, 673863, 5329.41, -12545.8, 24.2, 1, 300, 255, 1),
(99840026, 652482, 5197.55, -12512.36, 19.84, 1, 300, 255, 1),
(99840027, 653064, 5719.49, -13144.85, 38.85, 1, 300, 255, 1),
(99840028, 673863, 5615.1, -13217.29, 32.42, 1, 300, 255, 1),
(99840029, 652482, 4620.66, -11807.44, 24.51, 1, 300, 255, 1),
(99840030, 653064, 4598.69, -11913.31, 124.25, 1, 300, 255, 1),
(99840031, 673863, 4535.5, -11927.25, 128.34, 1, 300, 255, 1),
(99840032, 652482, 4486.06, -11991.33, 112.84, 1, 300, 255, 1),
(99840033, 653064, 4403.64, -12152.93, 125.03, 1, 300, 255, 1),
(99840034, 673863, 4439.36, -12375.84, 99.2, 1, 300, 255, 1),
(99840035, 652482, 4384.41, -12490.07, 75.95, 1, 300, 255, 1),
(99840036, 653064, 5189.31, -11364.42, 173.58, 1, 300, 255, 1),
(99840037, 673863, 5161.83, -11439.65, 123.26, 1, 300, 255, 1),
(99840038, 652482, 5384.35, -11149.88, 185.64, 1, 300, 255, 1),
(99840039, 653064, 5793.66, -11141.52, 166.87, 1, 300, 255, 1),
(99840040, 673863, 5947.5, -11244.61, 132.72, 1, 300, 255, 1),
(99840041, 652482, 5996.94, -10943.69, 174.17, 1, 300, 255, 1),
(99840042, 653064, 5812.89, -10938.12, 206.02, 1, 300, 255, 1);

DELETE FROM `gameobject_loot_template` WHERE `Entry`=653064;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `MinCount`, `MaxCount`, `Comment`) VALUES
(653064, 0, 274422, 2, 4, 'Ossified Relic');

DELETE FROM `gossip_menu` WHERE `MenuID` IN (912137801, 912137802);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(912137801, 1),
(912137802, 1);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (912137801, 912137802);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(912137801, 140339, 0, 'Let me do your bidding.  (Toggle the Island\'s Curse)'),
(912137801, -91213781, 1, 'I no longer wish to be cursed.  (Toggle the Island\'s Curse)'),
(912137802, -91213782, 0, '<Single offering.> (1 Ossified Relic)'),
(912137802, -91213783, 1, '<Large offering.> (5 Ossified Relics)'),
(912137802, -91213784, 2, '<Huge offering.> (10 Ossified Relics)'),
(912137802, -91213785, 3, '<Stupendous offering.> (50 Ossified Relics)');

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (265505, 265506);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(265505, 1294999, 3),
(265506, 1295001, 3);

DELETE FROM `quest_template_addon` WHERE `ID` IN (96466, 96474, 96503, 96525, 96532);
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`) VALUES
(96466, 96004),
(96474, 96466),
(96503, 96525),
(96525, 96474),
(96532, 96525);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1287737, 1287746, 1287866, 1297146, 1297148, 1297304, 1297618);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1287737, 'spell_ralkala_earth_tomb'),
(1287746, 'spell_ralkala_earth_tomb_summon'),
(1287866, 'spell_ralkala_call_snakes'),
(1297146, 'spell_coiled_isle_torment_heartbeat'),
(1297148, 'spell_coiled_isle_torment_heartbeat'),
(1297304, 'spell_coiled_isle_corpse_snake_heartbeat'),
(1297618, 'spell_ralkala_delayed_demise');

DELETE FROM `spell_target_position` WHERE `ID` IN (1294999, 1295001);
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `PositionX`, `PositionY`, `PositionZ`) VALUES
(1294999, 0, 0, 8514.5, -4929.5, 26.6),
(1295001, 0, 0, 5945, -12071.5, 139.2);
