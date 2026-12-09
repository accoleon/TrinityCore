-- The Soulcoilers (raid finder wing 1 of The Venomous Abyss, LFGDungeons 3316) starts at the instance entrance,
-- the map's entrance areatrigger destination (world_safe_locs 200074), facing the entry corridor. Retail raid finder
-- wing 1 fights the corridor trash before Nek'zali the Soulcoiler (Venomfang Juggernauts, Assassins and Seers, the
-- three packs between the entrance and the boss); the earlier row put the raid east of the boss room, so it came in
-- from the far side and left the corridor's last pack standing 34-46 yd from the boss.
-- Idempotent: an UPDATE of the one row to fixed values.
UPDATE `lfg_dungeon_template` SET `position_x` = -45.0, `position_y` = 0.0, `position_z` = 557.83, `orientation` = 0.0
WHERE `dungeonId` = 3316;
