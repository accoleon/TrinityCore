-- Prey hunts of the Coiled Isle: Janoa the Fang, Kursak the Coiled, Batani the Scaled and Kadani the Claw, Nightmare only,
-- and the thirty Hard hunts on the isle.
-- The four hunts: the final fight stands where every Nightmare hunt of the zone ends; on the isle at 50.77, 67.75 of UiMap 2512.
-- The Envenomed Trap is paired by its theme, an estimate.
-- Hard hunts on the isle: the adventure map shows two places, near 6100, -10600 and 5900, -12150. The client data has no
-- crystal point for them, so the points are estimates: the nearest walkable places with a known spawn. Targets with an odd
-- index take the first place, the others the second.
-- Their rewards are those of the other Nightmare hunts.
-- Trap and ambushers are used by a spellclick of the hunter: 1242005 disarms, 1260432 is Riposte.
-- Abilities and first casts are read from the cast bars of one recorded fight per target. Repeat times seen once, and all
-- times of the ambushers, are estimates.
-- The line each target says when it appears, read from the recordings
-- Ground effects: Corrosive Venom lasts in the pool, Venom Dash strikes whom the charge passes, Poison Tide stays as wide as
-- its impact. The radii of the first two are estimates, 4 and 3 yd.
-- The spells that name "players" as their targets

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (42090, 42101, 42178);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `SpellForVisuals`, `ShapeData0`, `ShapeData1`) VALUES
(42090, 0, 42090, 0, 1287224, 4, 4),
(42101, 0, 42101, 0, 1287314, 3, 3),
(42178, 0, 42178, 0, 1288083, 4, 4);

DELETE FROM `areatrigger_template` WHERE `Id` IN (42090, 42101, 42178);
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(42090, 0),
(42101, 0),
(42178, 0);

DELETE FROM `areatrigger_template_actions` WHERE `AreaTriggerId` IN (42090, 42101, 42178);
INSERT INTO `areatrigger_template_actions` (`AreaTriggerId`, `IsCustom`, `ActionType`, `ActionParam`, `TargetType`) VALUES
(42090, 0, 1, 1287232, 2),
(42101, 0, 0, 1287315, 2),
(42178, 0, 1, 1288086, 2);

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`) IN ((13, 1, 1287004), (13, 1, 1287195), (13, 1, 1287224), (13, 1, 1287312), (26, 169, 16365));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(13, 1, 1287004, 0, 0, 31, 0, 4, 0, 0, '', 'Poison Bolt targets players'),
(13, 1, 1287195, 0, 0, 31, 0, 4, 0, 0, '', 'Noxious Spitfall targets players'),
(13, 1, 1287224, 0, 0, 31, 0, 4, 0, 0, '', 'Noxious Spitfall hits players'),
(13, 1, 1287312, 0, 0, 31, 0, 4, 0, 0, '', 'Venom Dash targets players'),
(26, 169, 16365, 0, 0, 1, 0, 1259096, 0, 0, '', 'Apply phase 169 if has aura 1259096 (Final Strike)');

UPDATE `creature_template` SET `faction`=16, `AIName`='SmartAI', `ScriptName`='npc_prey_target' WHERE `entry` IN (261346, 261349, 268430, 268431, 268756, 268757, 268758, 268759);
UPDATE `creature_template` SET `faction`=35, `npcflag`=16777216 WHERE `entry`=268072;

DELETE FROM `creature_template_difficulty` WHERE `Entry` IN (261346, 261349, 268430, 268431, 268756, 268757, 268758, 268759);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `CreatureDifficultyID`, `TypeFlags`) VALUES
(261346, 0, 5236, 11, 8, 344577, 2147483720),
(261349, 0, 5236, 11, 8, 344581, 2147483720),
(268430, 0, 5236, 11, 8, 352030, 2147483720),
(268431, 0, 5236, 11, 8, 352031, 2147483720),
(268756, 0, 5224, 11, 5, 352405, 0),
(268757, 0, 5224, 11, 5, 352406, 0),
(268758, 0, 5224, 11, 5, 352407, 0),
(268759, 0, 5224, 11, 5, 352408, 0);

DELETE FROM `creature_text` WHERE `CreatureID` IN (261346, 261349, 268430, 268431);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Probability`, `comment`) VALUES
(261346, 0, 0, 'You will die...', 12, 100, 'Janoa the Fang - appears'),
(261349, 0, 0, 'A single prick will do...', 12, 100, 'Batani the Scaled - appears'),
(268430, 0, 0, 'You are in my clutches!', 12, 100, 'Kursak the Coiled - appears'),
(268431, 0, 0, 'Cornered but not beaten...', 12, 100, 'Kadani the Claw - appears');

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (268072, 268756, 268757, 268758, 268759);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(268072, 1242005, 1),
(268756, 1260432, 1),
(268757, 1260432, 1),
(268758, 1260432, 1),
(268759, 1260432, 1);

DELETE FROM `phase_area` WHERE `AreaId`=16365;
INSERT INTO `phase_area` (`AreaId`, `PhaseId`, `Comment`) VALUES
(16365, 169, 'The Coiled Isle - Prey hunt, final part');

DELETE FROM `prey_hunt_target` WHERE `QuestID` IN (95021, 95022, 95023, 95024);
DELETE FROM `prey_hunt_target` WHERE `Zone`=5 AND `QuestID` IN (91212, 91216, 91220, 91224, 91228, 91232, 91236, 91240, 91243, 91245, 91247, 91249, 91251, 91253, 91255);
INSERT INTO `prey_hunt_target` (`QuestID`, `Zone`, `Difficulty`, `TargetIndex`, `CrystalX`, `CrystalY`, `CrystalZ`, `CrystalEntry`, `TargetEntry`, `AmbusherEntry`, `TrapEntry`, `Comment`) VALUES
(91212, 5, 2, 2, 5815.43, -12165.2, 127.52, 249029, 246925, 247335, 247042, 'Magistrix Emberlash (Hard), The Coiled Isle'),
(91216, 5, 2, 4, 5815.43, -12165.2, 127.52, 249029, 246929, 247337, 247053, 'L-N-0R the Recycler (Hard), The Coiled Isle'),
(91220, 5, 2, 6, 5815.43, -12165.2, 127.52, 249029, 246934, 247339, 247070, 'Deliah Gloomsong (Hard), The Coiled Isle'),
(91224, 5, 2, 8, 5815.43, -12165.2, 127.52, 249029, 246938, 247341, 247080, 'Nexus-Edge Hadim (Hard), The Coiled Isle'),
(91228, 5, 2, 10, 5815.43, -12165.2, 127.52, 249029, 246942, 247343, 247073, 'Zadu, Fist of Nalorakk (Hard), The Coiled Isle'),
(91232, 5, 2, 12, 5815.43, -12165.2, 127.52, 249029, 246946, 247345, 247073, 'The Wing of Akil\'zon (Hard), The Coiled Isle'),
(91236, 5, 2, 14, 5815.43, -12165.2, 127.52, 249029, 246950, 247347, 247074, 'Lieutenant Blazewing (Hard), The Coiled Isle'),
(91240, 5, 2, 16, 5815.43, -12165.2, 127.52, 249029, 246954, 247349, 247072, 'Lamyne of the Undercroft (Hard), The Coiled Isle'),
(91243, 5, 2, 18, 5815.43, -12165.2, 127.52, 249029, 246958, 247351, 247076, 'Crusader Luxia Maxwell (Hard), The Coiled Isle'),
(91245, 5, 2, 20, 5815.43, -12165.2, 127.52, 249029, 246963, 247353, 247078, 'Consul Nebulor (Hard), The Coiled Isle'),
(91247, 5, 2, 22, 5815.43, -12165.2, 127.52, 249029, 246968, 247355, 247071, 'Imperator Enigmalia (Hard), The Coiled Isle'),
(91249, 5, 2, 24, 5815.43, -12165.2, 127.52, 249029, 246974, 247357, 247079, 'Vylenna the Defector (Hard), The Coiled Isle'),
(91251, 5, 2, 26, 5815.43, -12165.2, 127.52, 249029, 246978, 247359, 247077, 'Neydra the Starving (Hard), The Coiled Isle'),
(91253, 5, 2, 28, 5815.43, -12165.2, 127.52, 249029, 246982, 247361, 247081, 'Thorn-Witch Liset (Hard), The Coiled Isle'),
(91255, 5, 2, 30, 5815.43, -12165.2, 127.52, 249029, 246987, 247363, 247082, 'Dengzag, the Darkened Blaze (Hard), The Coiled Isle'),
(95021, 1, 3, 31, 4730, -4923, 99, 249029, 261346, 268756, 268072, 'Janoa the Fang (Nightmare), Eversong Woods'),
(95021, 2, 3, 31, 7328, -6481, 11, 249029, 261346, 268756, 268072, 'Janoa the Fang (Nightmare), Zul\'Aman'),
(95021, 3, 3, 31, -481, 1265, 1419, 249029, 261346, 268756, 268072, 'Janoa the Fang (Nightmare), Harandar'),
(95021, 4, 3, 31, 2770, -1301, -477, 249029, 261346, 268756, 268072, 'Janoa the Fang (Nightmare), Voidstorm'),
(95021, 5, 3, 31, 4896, -11462, 149.6, 249029, 261346, 268756, 268072, 'Janoa the Fang (Nightmare), The Coiled Isle'),
(95022, 1, 3, 32, 4730, -4923, 99, 249029, 268430, 268757, 268072, 'Kursak the Coiled (Nightmare), Eversong Woods'),
(95022, 2, 3, 32, 7328, -6481, 11, 249029, 268430, 268757, 268072, 'Kursak the Coiled (Nightmare), Zul\'Aman'),
(95022, 3, 3, 32, -481, 1265, 1419, 249029, 268430, 268757, 268072, 'Kursak the Coiled (Nightmare), Harandar'),
(95022, 4, 3, 32, 2770, -1301, -477, 249029, 268430, 268757, 268072, 'Kursak the Coiled (Nightmare), Voidstorm'),
(95022, 5, 3, 32, 4896, -11462, 149.6, 249029, 268430, 268757, 268072, 'Kursak the Coiled (Nightmare), The Coiled Isle'),
(95023, 1, 3, 33, 4730, -4923, 99, 249029, 261349, 268758, 268072, 'Batani the Scaled (Nightmare), Eversong Woods'),
(95023, 2, 3, 33, 7328, -6481, 11, 249029, 261349, 268758, 268072, 'Batani the Scaled (Nightmare), Zul\'Aman'),
(95023, 3, 3, 33, -481, 1265, 1419, 249029, 261349, 268758, 268072, 'Batani the Scaled (Nightmare), Harandar'),
(95023, 4, 3, 33, 2770, -1301, -477, 249029, 261349, 268758, 268072, 'Batani the Scaled (Nightmare), Voidstorm'),
(95023, 5, 3, 33, 4896, -11462, 149.6, 249029, 261349, 268758, 268072, 'Batani the Scaled (Nightmare), The Coiled Isle'),
(95024, 1, 3, 34, 4730, -4923, 99, 249029, 268431, 268759, 268072, 'Kadani the Claw (Nightmare), Eversong Woods'),
(95024, 2, 3, 34, 7328, -6481, 11, 249029, 268431, 268759, 268072, 'Kadani the Claw (Nightmare), Zul\'Aman'),
(95024, 3, 3, 34, -481, 1265, 1419, 249029, 268431, 268759, 268072, 'Kadani the Claw (Nightmare), Harandar'),
(95024, 4, 3, 34, 2770, -1301, -477, 249029, 268431, 268759, 268072, 'Kadani the Claw (Nightmare), Voidstorm'),
(95024, 5, 3, 34, 4896, -11462, 149.6, 249029, 268431, 268759, 268072, 'Kadani the Claw (Nightmare), The Coiled Isle');

DELETE FROM `prey_reward_hunt` WHERE `QuestID` IN (95021, 95022, 95023, 95024);
INSERT INTO `prey_reward_hunt` (`QuestID`, `Difficulty`) VALUES
(95021, 3),
(95022, 3),
(95023, 3),
(95024, 3);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (261346, 261349, 268430, 268431, 268756, 268757, 268758, 268759);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(261346, 0, 0, 0, 4, 0, 0, 0, 0, 1, 0, 7, 'Janoa the Fang - On Aggro - Say Line 0'),
(261346, 0, 1, 0, 0, 4000, 5000, 8000, 9000, 11, 1287295, 2, 'Janoa the Fang - In Combat - Cast \'Viperlash Blade\''),
(261346, 0, 2, 0, 0, 16000, 17000, 25000, 30000, 11, 1287195, 1, 'Janoa the Fang - In Combat - Cast \'Noxious Spitfall\''),
(261346, 0, 3, 0, 0, 20000, 21000, 25000, 30000, 11, 1287316, 1, 'Janoa the Fang - In Combat - Cast \'Venom Dash\''),
(261349, 0, 0, 0, 4, 0, 0, 0, 0, 1, 0, 7, 'Batani the Scaled - On Aggro - Say Line 0'),
(261349, 0, 1, 0, 0, 5500, 6500, 10000, 16000, 11, 1287004, 1, 'Batani the Scaled - In Combat - Cast \'Poison Bolt\''),
(261349, 0, 2, 0, 0, 13500, 14500, 22000, 24000, 11, 1288076, 1, 'Batani the Scaled - In Combat - Cast \'Poison Tide\''),
(261349, 0, 3, 0, 0, 25000, 27000, 30000, 35000, 11, 1287675, 1, 'Batani the Scaled - In Combat - Cast \'Loa\'s Thirst\''),
(268430, 0, 0, 0, 4, 0, 0, 0, 0, 1, 0, 7, 'Kursak the Coiled - On Aggro - Say Line 0'),
(268430, 0, 1, 0, 0, 4000, 5000, 8000, 9000, 11, 1287295, 2, 'Kursak the Coiled - In Combat - Cast \'Viperlash Blade\''),
(268430, 0, 2, 0, 0, 21000, 23000, 25000, 30000, 11, 1287316, 1, 'Kursak the Coiled - In Combat - Cast \'Venom Dash\''),
(268430, 0, 3, 0, 0, 29000, 31000, 25000, 30000, 11, 1287195, 1, 'Kursak the Coiled - In Combat - Cast \'Noxious Spitfall\''),
(268431, 0, 0, 0, 4, 0, 0, 0, 0, 1, 0, 7, 'Kadani the Claw - On Aggro - Say Line 0'),
(268431, 0, 1, 0, 0, 4000, 5000, 10000, 16000, 11, 1287004, 1, 'Kadani the Claw - In Combat - Cast \'Poison Bolt\''),
(268431, 0, 2, 0, 0, 7000, 8000, 22000, 24000, 11, 1288076, 1, 'Kadani the Claw - In Combat - Cast \'Poison Tide\''),
(268431, 0, 3, 0, 0, 21500, 22500, 30000, 35000, 11, 1287675, 1, 'Kadani the Claw - In Combat - Cast \'Loa\'s Thirst\''),
(268756, 0, 0, 0, 0, 4000, 5000, 8000, 9000, 11, 1287295, 2, 'Janoa the Fang (ambush) - In Combat - Cast \'Viperlash Blade\''),
(268757, 0, 0, 0, 0, 4000, 5000, 8000, 9000, 11, 1287295, 2, 'Kursak the Coiled (ambush) - In Combat - Cast \'Viperlash Blade\''),
(268758, 0, 0, 0, 0, 4000, 5000, 8000, 10000, 11, 1287004, 1, 'Batani the Scaled (ambush) - In Combat - Cast \'Poison Bolt\''),
(268759, 0, 0, 0, 0, 4000, 5000, 8000, 10000, 11, 1287004, 1, 'Kadani the Claw (ambush) - In Combat - Cast \'Poison Bolt\'');

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1287004, 1287195, 1287312, 1287316, 1288076, 1288078);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1287004, 'spell_prey_poison_bolt'),
(1287195, 'spell_prey_noxious_spitfall'),
(1287312, 'spell_prey_venom_dash'),
(1287316, 'spell_prey_venom_dash_cast'),
(1288076, 'spell_prey_poison_tide_cast'),
(1288078, 'spell_prey_poison_tide');
