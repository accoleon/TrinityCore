-- World data: Dungeon Finder entrances for the RAID entries this dataset locked out of the finder,
-- so an LFG teleport into one lands INSIDE the instance. The raid fifth of the entrance corpus:
-- * `2026_09_26_06_world_lfg_dragon_isles_entrances.sql` - the eight Dragon Isles 5-mans;
-- * `2026_09_29_98_world_khaz_algar_lfg_entrances.sql` - the eight modern (Khaz Algar) 5-mans;
-- * this file - Castle Nathria, Sanctum of Domination,
-- Manaforge Omega, The Dreamrift.
-- The 48 maps whose own `world_safe_locs` row carries the entrance are wired by the data-only slice
-- (an `areatrigger_teleport` row per map); this file is its sibling for the maps that carry none.
-- THE GAP, as measured in this slice's boot log (the `sql.sql` logger, i.e.
-- `logs/worldserver/DBErrors.log` - *not* `Server.log`):
-- Failed to load dungeon The Leeching Vaults (Id: 2090), cant find areatrigger for map 2296; it
-- has no usable teleport target and is locked out of the finder's queue.
-- 1210 such lines over 330 maps; intersected with the compiled dungeon corpus
-- (`SELECT DISTINCT instance_map FROM bot_dungeon_guide`) they leave 87 maps, and of those 39 carry no
-- `world_safe_locs` row of their own (the other 48 do - they are the data-only slice's). Filtering those
-- 39 by the *client's* own raid classification - `LFGDungeons.db2` `TypeID == 2` (LFG_TYPE_RAID) or a
-- raid seat layout (`2/5/18`, `0/0/25`, `0/0/10`) - leaves 12 raid maps and 105 locked-out ids:
-- map instance ids
-- 1592 Sporefall 4
-- 2296 Castle Nathria 15 <- this file
-- 2450 Sanctum of Domination 15 <- this file
-- 2481 Sepulcher of the First Ones 15 (unresolved, see below)
-- 2549 Amirdrassil, the Dream's Hope 12 (unresolved)
-- 2810 Manaforge Omega 8 <- this file
-- 2912 The Voidspire 7 (unresolved)
-- 2913 March on Quel'Danas 5 (unresolved)
-- 2939 The Dreamrift 4 <- this file
-- 2950 Vault of the Incarnates 1 (unresolved)
-- 3004 The Venomous Abyss 8 (unresolved)
-- (2266 "Blackwing Descent Scenario" is InstanceType 5 - a scenario, not a raid - and its single
-- entry 2021 reads TypeID 1 with `0/0/5` seats, so the discriminator above excludes it.)
-- The discriminator is therefore: **`TypeID == 2` OR seats in {2/5/18, 0/0/25, 0/0/10}**, over the ids
-- the lockout log names. Note what it is *not*: the wing *names* ("Darkbough", "Light's Breach") name
-- the wing, not the instance, so the id set can only come from the log + the client's per-id fields.
-- The 42 ids below are exactly the locked-out ids of the four maps that could be resolved: the LFR/
-- wing/normal variants of one instance carry *different* ids and each one needs its own row (a single
-- row per name would leave the other variants locked out).
-- THE MECHANISM (`LFGMgr::LoadLFGDungeons`): the row's x/y/z/o *are* `LFGDungeonData::x/y/z/o`, and
-- `LFGMgr::TeleportPlayer` hands exactly those to `Player::TeleportTo`. The `areatrigger_teleport`
-- fallback runs only for an id with no row (or the all-zero sentinel), and none of these maps has one
-- (`SELECT COUNT(*) FROM areatrigger_teleport t JOIN world_safe_locs w ON w.ID = t.PortLocID
-- WHERE w.MapID IN (2296,2450,2810,2939);` -> 0). With neither, the loader logs the line above and
-- inserts the id into `CachedDungeonMapStore[0]` only - the set the client draws locked from and the
-- one a specific-dungeon join is filtered by. The rows below are the whole fix for these four maps.
-- `Map.db2`'s `CorpseMapID`/`Corpse.X/Y` is deliberately NOT used: that is the *outside* position a
-- ghost leaves through (and for all of these maps it is -1/0 anyway).
-- WHERE EACH COORDINATE COMES FROM - measured in the game client of this slice, not derived:
-- a GM character (`.gm on`; without it the raid's own level gate refuses the map change - "You must be
-- at least level 90 to enter this raid") was teleported to the candidate point and the spot recorded
-- with `.gps`. The server's GM log keeps the command and the authoritative position
-- (`stacks/slice-entrance-raid/logs/worldserver/GM.log`, `Command: gps [Player: ... Map: 2296 ...]`),
-- and the arrival itself is in the reaped `stacks/slice-entrance-raid-logs-*/client-evidence/`
-- (`m<map>-*-arrival.png`). `.gps`'s own `GroundZ`/`FloorZ`/`MMap` is the check that the point is on
-- the ground and on the mesh, not floating in the map:
-- map instance source of the candidate x y z (authored) o .gps verdict
-- 2296 Castle Nathria `lfg_dungeon_template` of the stefalwow mine (see below) -1900.74 6836.41 4272.7495 4.66329 GroundZ 4272.749512 = Z, MMap 1, Area 13224 (Castle Nathria)
-- 2450 Sanctum of Domination same third-party row 61.7679 -661.554 178.405 5.48377 GroundZ 178.405 = Z, MMap 1, Area 13561; the client stands at the instance's portal arch
-- 2810 Manaforge Omega `game_tele` `ManaforgeOmegaRaid` (TDB's own in-instance row) 2362.9 2745.7 -290.6 3.15 GroundZ -290.6 = Z, MMap 1, Area 16178 (Manaforge Omega)
-- 2939 The Dreamrift `gameobject` 253128 "Instance Portal" (guid 11000007) -713.868 -1057.41 675.4718 0.175277 GroundZ 675.476379 vs Z 675.471802, MMap 1, Area 16531 (The Dreamrift)
-- * 2810 and 2939 have a real in-instance anchor in *this* database, and `gameobject` 253128 is
-- corroborated three ways as the arrival marker: on map 1712 it sits 14 yd from `game_tele`
-- `Antorus`, on 2769 14 yd from `LiberationOfUndermineRaid`, and on 1530 30 yd from
-- `NightHoldNightwell` - i.e. on three unrelated raids it coincides with TDB's own in-instance
-- teleport row. On 2939 the goblin/instance portal is the same object, and the `.gps` above is at
-- its exact position (the character fell the 1.5 yd from the GO's z to the floor).
-- * 2296 and 2450 have no anchor in this database at all - no `world_safe_locs` row on the map
-- (`world_safe_locs.MapID` has 476 distinct maps, none of them these), no `areatrigger_teleport`
-- pair, no client `AreaTrigger` row on the map (the client's trigger store covers legacy maps
-- only), and no in-map spawn (the instances' content is not in this dataset). The candidate came
-- from the third-party stefalwow tree's populated `lfg_dungeon_template`, whose *provenance is

DELETE FROM `lfg_dungeon_template` WHERE `dungeonId` IN (2090, 2091, 2092, 2093, 2094, 2095, 2096, 2221, 2222, 2223, 2224, 2226, 2227, 2228, 2337, 2338, 2339, 2340, 2341, 2342, 2343, 2344, 2411, 2412, 2413, 2414, 2415, 2416, 2417, 2418, 2799, 2800, 2801, 2805, 3048, 3072, 3073, 3074, 3126, 3165, 3166, 3167);
INSERT INTO `lfg_dungeon_template` (`dungeonId`, `name`, `position_x`, `position_y`, `position_z`, `orientation`) VALUES
(2090, 'The Leeching Vaults', -1900.74, 6836.41, 4272.7495, 4.66329),
(2091, 'Reliquary of Opulence', -1900.74, 6836.41, 4272.7495, 4.66329),
(2092, 'Blood from Stone', -1900.74, 6836.41, 4272.7495, 4.66329),
(2093, 'Castle Nathria', -1900.74, 6836.41, 4272.7495, 4.66329),
(2094, 'Castle Nathria', -1900.74, 6836.41, 4272.7495, 4.66329),
(2095, 'Castle Nathria', -1900.74, 6836.41, 4272.7495, 4.66329),
(2096, 'An Audience with Arrogance', -1900.74, 6836.41, 4272.7495, 4.66329),
(2221, 'The Jailer\'s Vanguard', 61.7679, -661.554, 178.405, 5.48377),
(2222, 'The Dark Bastille', 61.7679, -661.554, 178.405, 5.48377),
(2223, 'Shackles of Fate', 61.7679, -661.554, 178.405, 5.48377),
(2224, 'The Reckoning', 61.7679, -661.554, 178.405, 5.48377),
(2226, 'Sanctum of Domination', 61.7679, -661.554, 178.405, 5.48377),
(2227, 'Sanctum of Domination', 61.7679, -661.554, 178.405, 5.48377),
(2228, 'Sanctum of Domination', 61.7679, -661.554, 178.405, 5.48377),
(2337, 'The Leeching Vaults', -1900.74, 6836.41, 4272.7495, 4.66329),
(2338, 'Reliquary of Opulence', -1900.74, 6836.41, 4272.7495, 4.66329),
(2339, 'Blood from Stone', -1900.74, 6836.41, 4272.7495, 4.66329),
(2340, 'An Audience with Arrogance', -1900.74, 6836.41, 4272.7495, 4.66329),
(2341, 'The Jailer\'s Vanguard', 61.7679, -661.554, 178.405, 5.48377),
(2342, 'The Dark Bastille', 61.7679, -661.554, 178.405, 5.48377),
(2343, 'Shackles of Fate', 61.7679, -661.554, 178.405, 5.48377),
(2344, 'The Reckoning', 61.7679, -661.554, 178.405, 5.48377),
(2411, 'The Leeching Vaults', -1900.74, 6836.41, 4272.7495, 4.66329),
(2412, 'Reliquary of Opulence', -1900.74, 6836.41, 4272.7495, 4.66329),
(2413, 'Blood from Stone', -1900.74, 6836.41, 4272.7495, 4.66329),
(2414, 'An Audience with Arrogance', -1900.74, 6836.41, 4272.7495, 4.66329),
(2415, 'The Jailer\'s Vanguard', 61.7679, -661.554, 178.405, 5.48377),
(2416, 'The Dark Bastille', 61.7679, -661.554, 178.405, 5.48377),
(2417, 'Shackles of Fate', 61.7679, -661.554, 178.405, 5.48377),
(2418, 'The Reckoning', 61.7679, -661.554, 178.405, 5.48377),
(2799, 'Might of the Shadowguard', 2362.9, 2745.7, -290.6, 3.15),
(2800, 'Monsters of the Sands', 2362.9, 2745.7, -290.6, 3.15),
(2801, 'Heart of Darkness', 2362.9, 2745.7, -290.6, 3.15),
(2805, 'Manaforge Omega', 2362.9, 2745.7, -290.6, 3.15),
(3048, 'Dimensius, the All-Devouring', 2362.9, 2745.7, -290.6, 3.15),
(3072, 'Dimensius, the All-Devouring', 2362.9, 2745.7, -290.6, 3.15),
(3073, 'Manaforge Omega', 2362.9, 2745.7, -290.6, 3.15),
(3074, 'Manaforge Omega', 2362.9, 2745.7, -290.6, 3.15),
(3126, 'The Dreamrift', -713.868, -1057.41, 675.4718, 0.175277),
(3165, 'The Dreamrift', -713.868, -1057.41, 675.4718, 0.175277),
(3166, 'The Dreamrift', -713.868, -1057.41, 675.4718, 0.175277),
(3167, 'The Dreamrift', -713.868, -1057.41, 675.4718, 0.175277);
