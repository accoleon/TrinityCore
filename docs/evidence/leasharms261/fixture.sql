-- ---------------------------------------------------------------------------
-- leasharms261 fixture (characters DB): a Dungeon Finder run of Stormwind
-- Stockade (LFG dungeon 12, map 34, difficulty 1) with the human 'Amelia'
-- (guid 2, account 1#1) as the party leader - crafted directly, because the
-- Dungeon Finder panel of this client build will not tick a specific dungeon
-- from pixel clicks (docs/evidence/leashanchor/EVIDENCE.md sec.6).
--
-- The core resurrects it exactly as it resurrects any run a restart left
-- behind: GroupMgr::LoadGroups -> Group::LoadGroupFromDB sees GROUP_FLAG_LFG
-- in groups.groupType and calls LFGMgr::_LoadFromDB with the JOINed lfg_data
-- row (dungeon + state), then Group::LoadMemberFromDB ->
-- LFGMgr::SetupGroupMember gives every member the group's state and dungeon.
-- With all five character rows standing on map 34 the run's own map, the
-- manager drives it (BotDungeonMgr::IsDrivingRun) as soon as a bot ticks.
--
-- Applied while the four bots are parked (.bots logout) so nothing overwrites
-- the positions on the next shutdown-save.
-- ---------------------------------------------------------------------------
DELETE FROM `groups`;
DELETE FROM group_member;
DELETE FROM lfg_data;

INSERT INTO `groups`
  (guid, leaderGuid, lootMethod, looterGuid, lootThreshold,
   icon1, icon2, icon3, icon4, icon5, icon6, icon7, icon8,
   groupType, difficulty, raidDifficulty, legacyRaidDifficulty, masterLooterGuid, pingRestriction)
VALUES
  (1, 2, 5, 0, 2,
   UNHEX(REPEAT('00',16)), UNHEX(REPEAT('00',16)), UNHEX(REPEAT('00',16)), UNHEX(REPEAT('00',16)),
   UNHEX(REPEAT('00',16)), UNHEX(REPEAT('00',16)), UNHEX(REPEAT('00',16)), UNHEX(REPEAT('00',16)),
   12, 1, 14, 3, 0, 0);
--  12 = GROUP_FLAG_LFG | GROUP_FLAG_LFG_RESTRICTED (what Group::ConvertToLFG writes)
--   5 = PERSONAL_LOOT (ConvertToLFG's own loot method)
--   1 = the LFG dungeon 12's DifficultyID (LFGDungeons.db2), 14/3 = the schema defaults

-- the party: Amelia (the human, group leader, LFG role leader|healer = 5),
-- Haiden, Conjurus (Protection-spec warrior -> the run's puller, see
-- BotLfgMgr::IsPartyTank's spec fallback), Nolen, Hadrian
INSERT INTO group_member (guid, memberGuid, memberFlags, subgroup, roles) VALUES
  (1,  2, 0, 0, 5),
  (1, 22, 0, 0, 2),
  (1, 23, 0, 0, 0),
  (1, 12, 0, 0, 8),
  (1, 11, 0, 0, 8);

-- the finder's own record of the run: dungeon 12 in state 5 = LFG_STATE_DUNGEON
-- (LFG.h: LFG_STATE_NONE 0, ROLECHECK 1, QUEUED 2, PROPOSAL 3, DUNGEON = 5 - the
-- 4 is taken by the commented-out LFG_STATE_BOOT - FINISHED_DUNGEON 6,
-- RAIDBROWSER 7; LFGMgr::_LoadFromDB honours 5 and 6 and ignores everything else)
INSERT INTO lfg_data (guid, dungeon, state) VALUES (1, 12, 5);

-- all five inside the run's map, at the finder's own landing point for map 34
-- (lfg_dungeon_template has no row for dungeon 12, so the worldserver falls
-- back to the map's entrance areatrigger: 66.8395, 0.820416, -22.9799, the
-- coordinate LFGMgr::TeleportPlayer used for this exact run in slice
-- leashverify2/leashanchor).  orientation 0 faces +x, the direction of the
-- guide's first step at (145.5, 0.7).
UPDATE characters SET map=34, position_x=66.8395, position_y=0.820416, position_z=-22.9799,
       orientation=0, instance_id=0, online=0, taxi_path='', transguid=0
 WHERE guid IN (2, 11, 12, 22, 23);
