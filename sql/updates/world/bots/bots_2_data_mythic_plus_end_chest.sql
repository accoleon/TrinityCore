-- The chest that holds the end-of-run loot of a Mythic+ dungeon (MythicPlusMgr::GetEndChest)
-- Challenger's Cache has one gameobject per dungeon and season; the row names the dungeon's latest.
-- Templates of the caches no sniff has: the ids are Wowhead's and AllTheThings' (Challenger's Cache of each dungeon); the data is
-- that of the sniffed caches of the same series (526951) with the dungeon's final encounter and without the loot ids, which are not known.
-- Den of Nalorakk: retail videos show the cache on the stone border of Nalorakk's arena at its east wall, behind Nalorakk,
-- open towards the arena; the point is on that border in line with his spawn, z the navmesh floor there.
-- A row without a position puts the chest beside the final boss.

DELETE FROM `gameobject_template` WHERE `entry` IN (574407, 574408, 574409, 574410, 574411, 574412, 574413, 574414, 642076, 642080, 642083, 642087, 642090, 642094, 642113, 642115);
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `size`, `Data0`, `Data3`, `Data11`, `Data12`, `Data13`, `Data20`, `Data25`, `Data27`, `Data32`, `ContentTuningId`, `RequiredLevel`) VALUES
(574407, 3, 33268, 'Challenger\'s Cache', 2.5, 1634, 1, 1, 1, 1, 16925, 3074, 1, 5, 1279, 1), -- Magisters' Terrace
(574408, 3, 33268, 'Challenger\'s Cache', 2.5, 1634, 1, 1, 1, 1, 16925, 3059, 1, 5, 1279, 1), -- Windrunner Spire
(574409, 3, 33268, 'Challenger\'s Cache', 2.5, 1634, 1, 1, 1, 1, 16925, 3333, 1, 5, 1279, 1), -- Nexus-Point Xenas
(574410, 3, 33268, 'Challenger\'s Cache', 2.5, 1634, 1, 1, 1, 1, 16925, 3214, 1, 5, 1279, 1), -- Maisara Caverns
(574411, 3, 33268, 'Challenger\'s Cache', 2.5, 1634, 1, 1, 1, 1, 16925, 2000, 1, 5, 1279, 1), -- Pit of Saron
(574412, 3, 33268, 'Challenger\'s Cache', 2.5, 1634, 1, 1, 1, 1, 16925, 1701, 1, 5, 1279, 1), -- Skyreach
(574413, 3, 33268, 'Challenger\'s Cache', 2.5, 1634, 1, 1, 1, 1, 16925, 2068, 1, 5, 1279, 1), -- Seat of the Triumvirate
(574414, 3, 33268, 'Challenger\'s Cache', 2.5, 1634, 1, 1, 1, 1, 16925, 2565, 1, 5, 1279, 1), -- Algeth'ar Academy
(642076, 3, 33268, 'Challenger\'s Cache', 2.5, 1634, 1, 1, 1, 1, 16925, 3458, 1, 5, 1279, 1), -- Altar of Fangs
(642080, 3, 33268, 'Challenger\'s Cache', 2.5, 1634, 1, 1, 1, 1, 16925, 2623, 1, 5, 1279, 1), -- Ruby Life Pools
(642083, 3, 33268, 'Challenger\'s Cache', 2.5, 1634, 1, 1, 1, 1, 16925, 2143, 1, 5, 1279, 1), -- Kings' Rest
(642087, 3, 33268, 'Challenger\'s Cache', 2.5, 1634, 1, 1, 1, 1, 16925, 2127, 1, 5, 1279, 1), -- Temple of Sethraliss
(642090, 3, 33268, 'Challenger\'s Cache', 2.5, 1634, 1, 1, 1, 1, 16925, 3202, 1, 5, 1279, 1), -- The Blinding Vale
(642094, 3, 33268, 'Challenger\'s Cache', 2.5, 1634, 1, 1, 1, 1, 16925, 3287, 1, 5, 1279, 1), -- Voidscar Arena
(642113, 3, 33268, 'Challenger\'s Cache', 2.5, 1634, 1, 1, 1, 1, 16925, 3209, 1, 5, 1279, 1), -- Den of Nalorakk
(642115, 3, 33268, 'Challenger\'s Cache', 2.5, 1634, 1, 1, 1, 1, 16925, 3105, 1, 5, 1279, 1); -- Murder Row

DELETE FROM `mythic_plus_end_chest`;
INSERT INTO `mythic_plus_end_chest` (`MapChallengeModeID`, `GameObjectID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`) VALUES
(2, 381972, NULL, NULL, NULL, NULL), -- Temple of the Jade Serpent
(161, 574412, NULL, NULL, NULL, NULL), -- Skyreach
(165, 381971, NULL, NULL, NULL, NULL), -- Shadowmoon Burial Grounds
(169, 376895, NULL, NULL, NULL, NULL), -- Iron Docks
(197, 252665, NULL, NULL, NULL, NULL), -- Eye of Azshara
(198, 407487, NULL, NULL, NULL, NULL), -- Darkheart Thicket
(199, 407488, NULL, NULL, NULL, NULL), -- Black Rook Hold
(200, 381969, NULL, NULL, NULL, NULL), -- Halls of Valor
(206, 398818, NULL, NULL, NULL, NULL), -- Neltharion's Lair
(207, 252674, NULL, NULL, NULL, NULL), -- Vault of the Wardens
(208, 252680, NULL, NULL, NULL, NULL), -- Maw of Souls
(209, 252683, NULL, NULL, NULL, NULL), -- The Arcway
(210, 381970, NULL, NULL, NULL, NULL), -- Court of Stars
(227, 269852, NULL, NULL, NULL, NULL), -- Return to Karazhan: Lower
(233, 269843, NULL, NULL, NULL, NULL), -- Cathedral of Eternal Night
(234, 269871, NULL, NULL, NULL, NULL), -- Return to Karazhan: Upper
(239, 272689, NULL, NULL, NULL, NULL), -- Seat of the Triumvirate
(244, 282737, NULL, NULL, NULL, NULL), -- Atal'Dazar
(245, 398820, NULL, NULL, NULL, NULL), -- Freehold
(246, 282736, NULL, NULL, NULL, NULL), -- Tol Dagor
(247, 290544, NULL, NULL, NULL, NULL), -- The MOTHERLODE!!
(248, 290621, NULL, NULL, NULL, NULL), -- Waycrest Manor
(249, 642083, NULL, NULL, NULL, NULL), -- Kings' Rest
(250, 642087, NULL, NULL, NULL, NULL), -- Temple of Sethraliss
(251, 398819, NULL, NULL, NULL, NULL), -- The Underrot
(252, 290761, NULL, NULL, NULL, NULL), -- Shrine of the Storm
(353, 288644, NULL, NULL, NULL, NULL), -- Siege of Boralus
(369, 338193, NULL, NULL, NULL, NULL), -- Operation: Mechagon - Junkyard
(370, 338194, NULL, NULL, NULL, NULL), -- Operation: Mechagon - Workshop
(375, 354972, NULL, NULL, NULL, NULL), -- Mists of Tirna Scithe
(376, 354990, NULL, NULL, NULL, NULL), -- The Necrotic Wake
(377, 354985, NULL, NULL, NULL, NULL), -- De Other Side
(378, 526979, NULL, NULL, NULL, NULL), -- Halls of Atonement
(379, 354987, NULL, NULL, NULL, NULL), -- Plaguefall
(380, 354988, NULL, NULL, NULL, NULL), -- Sanguine Depths
(381, 354989, NULL, NULL, NULL, NULL), -- Spires of Ascension
(382, 354991, NULL, NULL, NULL, NULL), -- Theater of Pain
(391, 526972, NULL, NULL, NULL, NULL), -- Tazavesh: Streets of Wonder
(392, 526977, NULL, NULL, NULL, NULL), -- Tazavesh: So'leah's Gambit
(399, 642080, NULL, NULL, NULL, NULL), -- Ruby Life Pools
(400, 381966, NULL, NULL, NULL, NULL), -- The Nokhud Offensive
(401, 381946, NULL, NULL, NULL, NULL), -- The Azure Vault
(402, 574414, NULL, NULL, NULL, NULL), -- Algeth'ar Academy
(403, 390750, NULL, NULL, NULL, NULL), -- Uldaman: Legacy of Tyr
(404, 390748, NULL, NULL, NULL, NULL), -- Neltharus
(405, 390747, NULL, NULL, NULL, NULL), -- Brackenhide Hollow
(406, 390749, NULL, NULL, NULL, NULL), -- Halls of Infusion
(438, 389539, NULL, NULL, NULL, NULL), -- The Vortex Pinnacle
(499, 526959, NULL, NULL, NULL, NULL), -- Priory of the Sacred Flame
(503, 526963, NULL, NULL, NULL, NULL), -- Ara-Kara, City of Echoes
(505, 526962, NULL, NULL, NULL, NULL), -- The Dawnbreaker
(506, 499302, NULL, NULL, NULL, NULL), -- Cinderbrew Meadery
(525, 526951, NULL, NULL, NULL, NULL), -- Operation: Floodgate
(542, 526980, NULL, NULL, NULL, NULL), -- Eco-Dome Al'dani
(556, 574411, NULL, NULL, NULL, NULL), -- Pit of Saron
(557, 574408, NULL, NULL, NULL, NULL), -- Windrunner Spire
(558, 574407, NULL, NULL, NULL, NULL), -- Magisters' Terrace
(559, 574409, NULL, NULL, NULL, NULL), -- Nexus-Point Xenas
(560, 574410, NULL, NULL, NULL, NULL), -- Maisara Caverns
(583, 574413, NULL, NULL, NULL, NULL), -- Seat of the Triumvirate
(584, 642090, NULL, NULL, NULL, NULL), -- The Blinding Vale
(585, 642094, NULL, NULL, NULL, NULL), -- Voidscar Arena
(586, 642113, 5022.5, -4846, -23.41, 3.14159), -- Den of Nalorakk
(587, 642115, NULL, NULL, NULL, NULL), -- Murder Row
(588, 642076, NULL, NULL, NULL, NULL); -- Altar of Fangs
