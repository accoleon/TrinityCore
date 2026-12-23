-- entrance-only map entrances.
-- 55 fork rows in `areatrigger_teleport` ('<Instance> - Entrance (world_safe_locs N)', from
-- 2026_09_30_02/03, 2026_10_03_05, 2026_10_04_01..03) existed only so ObjectMgr::GetMapEntranceTrigger
-- could resolve a map's entrance (LFG teleport coords, Player::GetInstanceEntrance, `.go instance`).
-- Each borrowed a client AreaTrigger id whose ContinentID is 0 - Eastern Kingdoms - so walking into it
-- (e.g. AreaTrigger 2746 in the Stormwind Trade District) teleported the player into the instance.
-- They move to an entrance-only table that the CMSG_AREA_TRIGGER handler never reads. The row is keyed
-- by the WorldSafeLocs id alone; the map it is the entrance of is that location's own map, so no client
-- AreaTrigger id is needed.

DELETE FROM `areatrigger_map_entrance` WHERE `PortLocID` IN (4698, 5022, 5098, 5100, 5102, 5105, 5194, 5293, 5334, 5337, 5338, 5352, 5355, 5432, 5533, 5775, 5818, 5849, 5889, 5891, 6048, 6161, 6552, 6936, 7005, 7042, 7467, 20153, 100040, 100042, 100044, 100046, 100048, 100050, 100052, 100054, 100056, 100058, 100060, 100067, 100076, 100078, 100080, 100082, 100084, 100086, 100088, 100090, 100094, 200071, 200072, 200073, 200074, 200075, 200076);
INSERT INTO `areatrigger_map_entrance` (`PortLocID`, `Name`) VALUES
(4698, 'Skyreach'),
(5022, 'Hellfire Citadel'),
(5098, 'Halls of Valor'),
(5100, 'Eye of Azshara'),
(5102, 'Maw of Souls'),
(5105, 'Vault of the Wardens'),
(5194, 'The Arcway'),
(5293, 'Assault on Violet Hold'),
(5334, 'Darkheart Thicket'),
(5337, 'The Violet Hold'),
(5338, 'The Nighthold'),
(5352, 'Black Rook Hold'),
(5355, 'Neltharion\'s Lair'),
(5432, 'Court of Stars'),
(5533, 'The Emerald Nightmare'),
(5775, 'Trial of Valor'),
(5818, 'Return to Karazhan'),
(5849, 'The Eye of Eternity - Mage Class Mount (Shorter Version)'),
(5889, 'Tomb of Sargeras'),
(5891, 'Cathedral of Eternal Night'),
(6048, 'Seat of the Triumvirate'),
(6161, 'Antorus, the Burning Throne'),
(6552, 'Uldir'),
(6936, 'Operation: Mechagon'),
(7005, 'Battle of Dazar\'alor'),
(7042, 'Crucible of Storms'),
(7467, 'The Eternal Palace'),
(20153, 'Amirdrassil, the Dream\'s Hope'),
(100040, 'Aberrus, the Shadowed Crucible'),
(100042, 'Siege of Boralus'),
(100044, 'Freehold'),
(100046, 'Tol Dagor'),
(100048, 'Waycrest Manor'),
(100050, 'Shrine of the Storm'),
(100052, 'The MOTHERLODE!!'),
(100054, 'Atal\'Dazar'),
(100056, 'Kings\' Rest'),
(100058, 'The Underrot'),
(100060, 'Temple of Sethraliss'),
(100067, 'The Rookery'),
(100076, 'Theater of Pain'),
(100078, 'Plaguefall'),
(100080, 'Spires of Ascension'),
(100082, 'The Necrotic Wake'),
(100084, 'Mists of Tirna Scithe'),
(100086, 'De Other Side'),
(100088, 'Halls of Atonement'),
(100090, 'Sanguine Depths'),
(100094, 'Tazavesh, the Veiled Market'),
(200071, 'Sepulcher of the First Ones'),
(200072, 'The Voidspire'),
(200073, 'March on Quel\'Danas'),
(200074, 'The Venomous Abyss'),
(200075, 'Vault of the Incarnates'),
(200076, 'Sporefall');
