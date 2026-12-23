-- The Soulcoilers (raid finder wing 1 of The Venomous Abyss, LFGDungeons 3316) starts at the instance entrance,
-- the map's entrance areatrigger destination (world_safe_locs 200074), facing the entry corridor. Retail raid finder
-- wing 1 fights the corridor trash before Nek'zali the Soulcoiler (Venomfang Juggernauts, Assassins and Seers, the
-- three packs between the entrance and the boss); the earlier row put the raid east of the boss room, so it came in
-- from the far side and left the corridor's last pack standing 34-46 yd from the boss.
-- Idempotent: an UPDATE of the one row to fixed values.

DELETE FROM `lfg_dungeon_template` WHERE `dungeonId`=3316;
INSERT INTO `lfg_dungeon_template` (`dungeonId`, `name`, `position_x`, `position_z`) VALUES
(3316, 'The Soulcoilers', -45, 557.83);
