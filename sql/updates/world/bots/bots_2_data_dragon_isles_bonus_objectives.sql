-- Bonus objectives of the Dragon Isles (QuestType 3, auto-accept and auto-complete, no quest giver or ender):
-- their area gives the quest, and the creatures already spawned there complete it.
-- The area: 60 yd around the rare's spawn (75 yd around Cascade's two spawns, areas of 110 yd over the spawns of a progress bar,
-- because an area works only while its own part of the map is loaded), estimates.

DELETE FROM `areatrigger` WHERE `SpawnId` IN (99577001, 99577002, 99577003, 99577004, 99577005, 99577006, 99577007, 99577008, 99577009, 99577014, 99577015, 99577016, 99577017, 99577018, 99577019, 99577020, 99577021, 99577022, 99577023, 99577024, 99577025, 99577026, 99577027);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `ScriptName`, `Comment`) VALUES
(99577001, 99577001, 1, 2444, -1064, 3420.9, 457.7, 0, 1, 'at_task_quest_area', 'adds Skaara 70783'),
(99577002, 99577002, 1, 2444, -1959.3, 2283, 641.4, 0, 1, 'at_task_quest_area', 'adds Prozela Galeshot 69968'),
(99577003, 99577003, 1, 2444, -580, 4960, 14, 0, 1, 'at_task_quest_area', 'adds The Storm Scar 66421'),
(99577008, 99577003, 1, 2444, -580, 5140, 14, 0, 1, 'at_task_quest_area', 'adds The Storm Scar 66421'),
(99577009, 99577003, 1, 2444, -400, 4960, 10, 0, 1, 'at_task_quest_area', 'adds The Storm Scar 66421'),
(99577014, 99577003, 1, 2444, -400, 5140, 10, 0, 1, 'at_task_quest_area', 'adds The Storm Scar 66421'),
(99577015, 99577003, 1, 2444, -275, 5050, 10, 0, 1, 'at_task_quest_area', 'adds The Storm Scar 66421'),
(99577004, 99577004, 1, 2444, -5211.6, 1336.9, 822.3, 0, 1, 'at_task_quest_area', 'adds Forgotten Creation 69864'),
(99577005, 99577005, 1, 2444, -3915.5, 3647.2, 148.4, 0, 1, 'at_task_quest_area', 'adds Vakril, the Strongest Tuskarr 69872'),
(99577006, 99577006, 1, 2444, -3335.2, -2152.5, 998.5, 0, 1, 'at_task_quest_area', 'adds Summoned Destroyer 69895'),
(99577007, 99577007, 1, 2444, -3350.9, 2925.2, 281.9, 0, 1, 'at_task_quest_area', 'adds Cascade 72358'),
(99577016, 99577016, 1, 2444, 964.2, -179.8, 229, 0, 1, 'at_task_quest_area', 'adds Terillod the Devout 70751'),
(99577017, 99577017, 1, 2444, 3622.7, -465.5, 58.8, 0, 1, 'at_task_quest_area', 'adds Dragonhunter Igordan 66956'),
(99577018, 99577018, 1, 2444, 1009.8, 287.6, 78.4, 0, 1, 'at_task_quest_area', 'adds Klozicc the Ascended 66960'),
(99577019, 99577019, 1, 2444, 3354.3, -1819.9, 40.7, 0, 1, 'at_task_quest_area', 'adds Primal Scythid Queen 66074'),
(99577020, 99577020, 1, 2444, -1010.2, -2529.7, 1101.9, 0, 1, 'at_task_quest_area', 'adds Henlare 69873'),
(99577021, 99577021, 1, 2444, -1569.8, -606.9, 1185.6, 0, 1, 'at_task_quest_area', 'adds Lookout Mordren 69967'),
(99577022, 99577022, 1, 2444, 535, 2010, 360, 0, 1, 'at_task_quest_area', 'adds The Sundered Asunder 65892'),
(99577023, 99577022, 1, 2444, 645, 2005, 360, 0, 1, 'at_task_quest_area', 'adds The Sundered Asunder 65892'),
(99577024, 99577022, 1, 2444, 560, 2095, 368, 0, 1, 'at_task_quest_area', 'adds The Sundered Asunder 65892'),
(99577025, 99577023, 1, 2444, -3970, -790, 818, 0, 1, 'at_task_quest_area', 'adds Gnolls Must Die 66718'),
(99577026, 99577023, 1, 2444, -4130, -805, 808, 0, 1, 'at_task_quest_area', 'adds Gnolls Must Die 66718'),
(99577027, 99577023, 1, 2444, -4040, -880, 825, 0, 1, 'at_task_quest_area', 'adds Gnolls Must Die 66718');

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (99577001, 99577002, 99577003, 99577004, 99577005, 99577006, 99577007, 99577016, 99577017, 99577018, 99577019, 99577020, 99577021, 99577022, 99577023);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Shape`, `ShapeData0`, `ShapeData1`) VALUES
(99577001, 1, 99577001, 1, 0, 60, 60),
(99577002, 1, 99577002, 1, 0, 60, 60),
(99577003, 1, 99577003, 1, 0, 110, 110),
(99577004, 1, 99577004, 1, 0, 60, 60),
(99577005, 1, 99577005, 1, 0, 60, 60),
(99577006, 1, 99577006, 1, 0, 60, 60),
(99577007, 1, 99577007, 1, 0, 75, 75),
(99577016, 1, 99577016, 1, 0, 60, 60),
(99577017, 1, 99577017, 1, 0, 60, 60),
(99577018, 1, 99577018, 1, 0, 60, 60),
(99577019, 1, 99577019, 1, 0, 60, 60),
(99577020, 1, 99577020, 1, 0, 60, 60),
(99577021, 1, 99577021, 1, 0, 60, 60),
(99577022, 1, 99577022, 1, 0, 110, 110),
(99577023, 1, 99577023, 1, 0, 110, 110);

DELETE FROM `areatrigger_task_quest` WHERE `AreaTriggerId` IN (99577001, 99577002, 99577003, 99577004, 99577005, 99577006, 99577007, 99577016, 99577017, 99577018, 99577019, 99577020, 99577021, 99577022, 99577023);
INSERT INTO `areatrigger_task_quest` (`AreaTriggerId`, `IsCustom`, `QuestId`, `Comment`) VALUES
(99577001, 1, 70783, 'Skaara'),
(99577002, 1, 69968, 'Prozela Galeshot'),
(99577003, 1, 66421, 'The Storm Scar'),
(99577004, 1, 69864, 'Forgotten Creation'),
(99577005, 1, 69872, 'Vakril, the Strongest Tuskarr'),
(99577006, 1, 69895, 'Summoned Destroyer'),
(99577007, 1, 72358, 'Cascade'),
(99577016, 1, 70751, 'Terillod the Devout'),
(99577017, 1, 66956, 'Dragonhunter Igordan'),
(99577018, 1, 66960, 'Klozicc the Ascended'),
(99577019, 1, 66074, 'Primal Scythid Queen'),
(99577020, 1, 69873, 'Henlare'),
(99577021, 1, 69967, 'Lookout Mordren'),
(99577022, 1, 65892, 'The Sundered Asunder'),
(99577023, 1, 66718, 'Gnolls Must Die');

DELETE FROM `areatrigger_template` WHERE `Id` IN (99577001, 99577002, 99577003, 99577004, 99577005, 99577006, 99577007, 99577016, 99577017, 99577018, 99577019, 99577020, 99577021, 99577022, 99577023);
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetFlags`) VALUES
(99577001, 1, 1, 24),
(99577002, 1, 1, 24),
(99577003, 1, 1, 24),
(99577004, 1, 1, 24),
(99577005, 1, 1, 24),
(99577006, 1, 1, 24),
(99577007, 1, 1, 24),
(99577016, 1, 1, 24),
(99577017, 1, 1, 24),
(99577018, 1, 1, 24),
(99577019, 1, 1, 24),
(99577020, 1, 1, 24),
(99577021, 1, 1, 24),
(99577022, 1, 1, 24),
(99577023, 1, 1, 24);
