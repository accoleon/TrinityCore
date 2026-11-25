-- Den of Nalorakk (map 2825) checkpoints, docs/reference/den-of-nalorakk.md: map 2825 has no graveyard and no
-- areatrigger_teleport row, so a player who released stayed a ghost where it died. instance_den_of_nalorakk sets the
-- instance's entrance location (InstanceScript::SetEntranceLocation, read on release by Player::RepopAtGraveyard ->
-- Player::GetDungeonEntrance -> Player::GetInstanceEntrance) stage by stage:
--   912190 before anyone woke in the dream - the Instance Portal, where the party arrives (lfg_dungeon_template 3051)
--   912191 in the dream before The Hoardmonger is dead - Waystone 247012 beside the wing pyre (sniffed spawn 11000546)
--   912192 The Hoardmonger dead - the Waystone past his arena (video A 5:37 "Discovery: Waystone")
--   912194 Sentinel of Winter dead, nobody back at the hub yet - beside the snow Ethereal Pyre (the Cave Door is still
--          shut: the pyre is the way on)
--   912193 the first wake at the hub (the Cave Door opens) - the Waystone beside the hub pyre (video A 12:13
--          "Discovery: Waystone").
-- Ids: the project's 9<item> world_safe_locs form (90555, 91153), widened to 91219<n> for five rows.
-- world_safe_locs.Facing is in degrees. z: the ground at each point (heights2.test: .go xyz, saveall, the saved z; the snow
-- arena's 52.18 from heights.test).
DELETE FROM `world_safe_locs` WHERE `ID` BETWEEN 912190 AND 912194;
INSERT INTO `world_safe_locs` (`ID`,`MapID`,`LocX`,`LocY`,`LocZ`,`Facing`,`Comment`) VALUES
(912190,2825,4410.67,-4919.94,18.71,173.8,'Den of Nalorakk - Entrance, Instance Portal (item 1219)'),
(912191,2825,4341.5,-4937.5,104.02,197.7,'Den of Nalorakk - the dream, wing Waystone (item 1219)'),
(912192,2825,4252.0,-5284.0,109.52,0,'Den of Nalorakk - the dream, Waystone past The Hoardmonger, APPROXIMATE (item 1219)'),
(912193,2825,4486.4,-4908.5,13.4,4,'Den of Nalorakk - hub Waystone beside the Ethereal Pyre (item 1219)'),
(912194,2825,4588.0,-5181.0,52.18,180,'Den of Nalorakk - the dream, beside the snow Ethereal Pyre (item 1219)');

-- The two Waystones no data source has. Positions authored, APPROXIMATE:
--   past The Hoardmonger: video A 5:37 (the "Discovery: Waystone" toast as the party leaves the arena); the minimap
--   shows the Waystone icon ~0.18 of the minimap radius east and slightly north of the player standing at the arena
--   (The Hoardmonger's spawn 4242.4, -5250.7): about 14 yd +x, 40 yd -y. The checkpoint stands 7 yd short of it.
--   beside the hub pyre: video A 12:13, the icon just west (+y) of the player who woke at the hub pyre (4486.4, -4911.8).
-- The hub Waystone appears with the return from the dream (spawn group 12192 on Sentinel of Winter DONE); the one past
-- The Hoardmonger is always there, as the sniffed wing Waystone is.
SET @CGUID := 12190000;
DELETE FROM `creature` WHERE `guid` IN (@CGUID+3,@CGUID+4);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`MovementType`,`VerifiedBuild`) VALUES
(@CGUID+3,247012,2825,16368,16388,'1,2,8,23,205',0,0,0,-1,0,0,4256.0,-5290.0,110.31,2.25,7200,0,0,0,0),
(@CGUID+4,247012,2825,16368,16640,'1,2,8,23,205',0,0,0,-1,0,0,4486.0,-4905.5,13.22,4.71,7200,0,0,0,0);

DELETE FROM `spawn_group_template` WHERE `groupId`=12192;
INSERT INTO `spawn_group_template` (`groupId`,`groupName`,`groupFlags`) VALUES
(12192,'Den of Nalorakk - hub Waystone (Sentinel of Winter done)',4);
DELETE FROM `spawn_group` WHERE `groupId`=12192;
INSERT INTO `spawn_group` (`groupId`,`spawnType`,`spawnId`) VALUES
(12192,0,@CGUID+4);
DELETE FROM `instance_spawn_groups` WHERE `instanceMapId`=2825 AND `spawnGroupId`=12192;
INSERT INTO `instance_spawn_groups` (`instanceMapId`,`bossStateId`,`bossStates`,`spawnGroupId`,`flags`) VALUES
(2825,1,8,12192,1);
