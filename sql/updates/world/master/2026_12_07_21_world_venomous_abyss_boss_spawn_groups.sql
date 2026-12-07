-- The Venomous Abyss (map 3004): one spawn group per encounter holds its boss creatures. An instance map keeps no
-- respawn times across a restart (Map::LoadRespawnTimes and Map::SaveRespawnInfoDB skip instanceable maps), so a
-- defeated boss came back when the instance was loaded again from its lock. instance_spawn_groups activates each group
-- while its encounter is NOT_STARTED, IN_PROGRESS, FAIL or SPECIAL (bossStates 23) and leaves it inactive once DONE
-- (InstanceScript::UpdateSpawnGroups, after the saved lock loads and on every boss state change).
DELETE FROM `spawn_group_template` WHERE `groupId` BETWEEN 12230 AND 12237;
INSERT INTO `spawn_group_template` (`groupId`,`groupName`,`groupFlags`) VALUES
(12230,'The Venomous Abyss - Nek''zali the Soulcoiler',4),
(12231,'The Venomous Abyss - Entombed Sentinels',4),
(12232,'The Venomous Abyss - The Lost Explorers',4),
(12233,'The Venomous Abyss - Vashnik the Malignant',4),
(12234,'The Venomous Abyss - Sszorak',4),
(12235,'The Venomous Abyss - The Twin Fangs',4),
(12236,'The Venomous Abyss - The Coiled Altar',4),
(12237,'The Venomous Abyss - Ula''tek',4);

DELETE FROM `spawn_group` WHERE `spawnType`=0 AND `spawnId` IN (99401740,99401801,99401802,99401975,99401887,99401976,99401860,99401950,99401952,99401951,99401977,99401978,99401965,99401979);
INSERT INTO `spawn_group` (`groupId`,`spawnType`,`spawnId`) VALUES
(12230,0,99401740), -- Nek'zali the Soulcoiler 259927
(12231,0,99401801), -- Blood of Ula'tek 258558
(12231,0,99401802), -- Breath of Ula'tek 258557
(12232,0,99401975), -- First Mate Nama 261835
(12232,0,99401887), -- Scrollsage Iku 261843
(12232,0,99401976), -- Trader Gebbo 261848
(12233,0,99401860), -- Vashnik 259181
(12234,0,99401950), -- Sszorak 257347
(12235,0,99401952), -- Ithraz 257368
(12235,0,99401951), -- Vexhul 257361
(12236,0,99401977), -- Zul'jan 257911
(12236,0,99401978), -- Hex Lord Malacrass 259854
(12237,0,99401965), -- Ula'tek 268956
(12237,0,99401979); -- Gore Rattle 259555

DELETE FROM `instance_spawn_groups` WHERE `instanceMapId`=3004 AND `spawnGroupId` BETWEEN 12230 AND 12237;
INSERT INTO `instance_spawn_groups` (`instanceMapId`,`bossStateId`,`bossStates`,`spawnGroupId`,`flags`) VALUES
(3004,0,23,12230,1),
(3004,1,23,12231,1),
(3004,2,23,12232,1),
(3004,3,23,12233,1),
(3004,4,23,12234,1),
(3004,5,23,12235,1),
(3004,6,23,12236,1),
(3004,7,23,12237,1);
