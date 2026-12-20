# item 1901: Den of Nalorakk Mythic (DifficultyID 23) walk-in, Mythic 0 clears

## Mechanism
- Stage-file party property `travel <mapId> <normal|heroic|mythic|ID>` (BotStageFile.cpp, BotStageMgr.cpp) calls
  `BotDungeonMgr::StartWalkIn`: the leader's session runs `HandleSetDungeonDifficultyOpcode` with a built
  CMSG_SET_DUNGEON_DIFFICULTY packet (Group::SetDungeonDifficultyID through the handler's checks), the group is
  registered as a staged group with `Travel` (BotLfgMgr), each member's AI calls `UpdateWalkIn` each tick.
- `UpdateWalkIn`: members route with `BotQuestMgr::TravelToMap` to the instance's landing point; the router's entrance
  edge comes from the world DB's server-side teleport areatrigger spawns (BotRouter::LoadAreaTriggerEntrances, kind 10,
  RefType 6); members gather within 60 yd of the entrance (max 180 s) and walk into the areatrigger, which teleports
  them through its TELEPORT action.
- Den of Nalorakk entrance: areatrigger 524013 at map 0 (3257.57, -6307.87, 370.04) -> world_safe_locs 912190
  (SQL 2026_12_19_01_world_den_of_nalorakk_entrance.sql), position from Zygor LibRover data_dungeons.lua:547.

## Between runs
- `den-of-nalorakk-reset.stage` places the party at the Torntusk Overlook flight point; `.bots unbind <bot> 2825`
  resets the leader's instances through CMSG_RESET_INSTANCES, expires an empty loaded instance, and resets each lock.

## Gaps
- From each member's homebind (map 530 Eversong, map 1 Orgrimmar/Thunder Bluff/Durotar, map 0 Tirisfal) the router
  finds no route to map 2825 (bot_stopped no_route rows of 17:11:15 PST); the runs start at Torntusk Overlook.
- A walk-in member holding an earlier route stop kept `Halted` set: TravelToMap reported Failed every 30 s while its
  trip still moved one leg per retry (17:11-17:15 PST, Tuflashor entered 2.4 min after the others). StartWalkIn now
  releases a member's route stop (ResumeStopped "walk_in").
- Mythic mechanics absent in the pulls (none killed the party): The Hoardmonger Hearty Bellow, Spoiled Supplies,
  Toxic Spores, Bonespiked; Nalorakk Overwhelming Onslaught, Forceful Slam, Echoing Fury (reference: a +24 run).
