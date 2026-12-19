-- Den of Nalorakk (map 2825): the map's entrance location, world_safe_locs 912190 (Den of Nalorakk - Entrance, Instance
-- Portal). ObjectMgr::GetMapEntranceTrigger falls back to it when no teleport areatrigger with a client AreaTrigger row
-- leads into the map: a staged `instance 2825` group enters there, and a keystone's start (InstanceMap::StartChallengeMode)
-- puts the party there, beside the Font of Power.
DELETE FROM `areatrigger_map_entrance` WHERE `PortLocID` = 912190;
INSERT INTO `areatrigger_map_entrance` (`PortLocID`, `Name`) VALUES
(912190, 'Den of Nalorakk');
