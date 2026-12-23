-- The Venomous Abyss (map 3004): one spawn group per encounter holds its boss creatures. An instance map keeps no
-- respawn times across a restart (Map::LoadRespawnTimes and Map::SaveRespawnInfoDB skip instanceable maps), so a
-- defeated boss came back when the instance was loaded again from its lock. instance_spawn_groups activates each group
-- while its encounter is NOT_STARTED, IN_PROGRESS, FAIL or SPECIAL (bossStates 23) and leaves it inactive once DONE
-- (InstanceScript::UpdateSpawnGroups, after the saved lock loads and on every boss state change).
-- Nek'zali the Soulcoiler 259927
-- Blood of Ula'tek 258558
-- Breath of Ula'tek 258557
-- First Mate Nama 261835
-- Scrollsage Iku 261843
-- Trader Gebbo 261848
-- Vashnik 259181
-- Sszorak 257347
-- Ithraz 257368
-- Vexhul 257361
-- Zul'jan 257911
-- Hex Lord Malacrass 259854
-- Ula'tek 268956
-- Gore Rattle 259555

DELETE FROM `instance_spawn_groups` WHERE `instanceMapId`=3004;
INSERT INTO `instance_spawn_groups` (`instanceMapId`, `bossStateId`, `bossStates`, `spawnGroupId`, `flags`) VALUES
(3004, 0, 23, 12230, 1),
(3004, 1, 23, 12231, 1),
(3004, 2, 23, 12232, 1),
(3004, 3, 23, 12233, 1),
(3004, 4, 23, 12234, 1),
(3004, 5, 23, 12235, 1),
(3004, 6, 23, 12236, 1),
(3004, 7, 23, 12237, 1);

DELETE FROM `spawn_group` WHERE `groupId` IN (12230, 12231, 12232, 12233, 12234, 12235, 12236, 12237);
INSERT INTO `spawn_group` (`groupId`, `spawnType`, `spawnId`) VALUES
(12230, 0, 99401740),
(12231, 0, 99401801),
(12231, 0, 99401802),
(12232, 0, 99401887),
(12232, 0, 99401975),
(12232, 0, 99401976),
(12233, 0, 99401860),
(12234, 0, 99401950),
(12235, 0, 99401951),
(12235, 0, 99401952),
(12236, 0, 99401977),
(12236, 0, 99401978),
(12237, 0, 99401965),
(12237, 0, 99401979);

DELETE FROM `spawn_group_template` WHERE `groupId` IN (12230, 12231, 12232, 12233, 12234, 12235, 12236, 12237);
INSERT INTO `spawn_group_template` (`groupId`, `groupName`, `groupFlags`) VALUES
(12230, 'The Venomous Abyss - Nek\'zali the Soulcoiler', 4),
(12231, 'The Venomous Abyss - Entombed Sentinels', 4),
(12232, 'The Venomous Abyss - The Lost Explorers', 4),
(12233, 'The Venomous Abyss - Vashnik the Malignant', 4),
(12234, 'The Venomous Abyss - Sszorak', 4),
(12235, 'The Venomous Abyss - The Twin Fangs', 4),
(12236, 'The Venomous Abyss - The Coiled Altar', 4),
(12237, 'The Venomous Abyss - Ula\'tek', 4);
