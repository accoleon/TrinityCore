-- Item 449: the Trading Post vendor (creature 249042) is served by the PerksProgramVendor gossip
-- option (Player::OnGossipSelect -> SendPerksProgramVendorList), not by creature AI. The
-- 2026_10_09_01_world_tradingpost_delves migration re-set ScriptName 'npc_perks_program_vendor',
-- which no C++ registers (only the go_perks_collectors_cache GameObjectAI exists), so the
-- ScriptMgr logged "referenced by the database, but does not exist in the core" per boot.
-- stefalwow's TradingPostNPCs.sql clears the same name.
UPDATE `creature_template` SET `ScriptName` = '' WHERE `ScriptName` = 'npc_perks_program_vendor';
