-- Item 334 batch 2 -- creature gossip pairing, class B (UNIT_NPC_FLAG_GOSSIP set but no loadable
-- gossip_menu). Settles the subsets that are provable from the DB and the core's own rules; the
-- rest (role-needs-menu witnesses, missing texts) is left to the wowhead pass.
--
-- P2(b) -- spurious GOSSIP flag. For a creature with npcflag == 1, no creature_template_gossip row,
-- no creature_queststarter/creature_questender row and no script, right-clicking sends it to:
--   WorldSession::HandleGossipHelloOpcode (NPCHandler.cpp:158) -- accepted on the GOSSIP bit by
--     Player::GetNPCIfCanInteractWith (Player.cpp:1828, hasNpcFlags at Player.cpp:1845);
--   Player::GetGossipMenuForSource (Player.cpp:14268) -- no script menu id, no GossipMenuIds -> 0;
--   Player::PrepareGossipMenu (Player.cpp:13901) -- menu 0 yields no gossip item, and without
--     IsQuestGiver() no quest list either (Player.cpp:13910);
--   Player::SendPreparedGossip (Player.cpp:14020) -- sends SMSG_GOSSIP_MESSAGE with GossipID 0, no
--     options and no quest text, and GetGossipTextId(0, source) returns DEFAULT_GOSSIP_MESSAGE
--     (0xffffff, GossipDef.h:35), which is not an npc_text row, so BroadcastTextID stays 0
--     (GossipDef.cpp:230-232).
-- The client opens an empty gossip frame; the flag renders nothing. Clearing it is therefore inert.
-- ScriptName <> '' is excluded (a script may implement AI::OnGossipHello) and so is any entry with
-- a SMART_ACTION_SEND_GOSSIP_MENU (98) row -- none of these 2024 has one, and the only negative-guid
-- script in smart_scripts (guid 59434 -> entry 17056) is not in this set.
UPDATE creature_template
SET npcflag = npcflag & 0xFFFFFFFFFFFFFFFE
WHERE npcflag = 1
  AND ScriptName = ''
  AND NOT EXISTS (SELECT 1 FROM creature_template_gossip g WHERE g.CreatureID = creature_template.entry)
  AND NOT EXISTS (SELECT 1 FROM creature_queststarter q WHERE q.id = creature_template.entry)
  AND NOT EXISTS (SELECT 1 FROM creature_questender q WHERE q.id = creature_template.entry);

-- P2(c) -- npc_text rows that LoadNPCText skips for a zero probability sum (ObjectMgr.cpp:6338-6340)
-- while their own BroadcastText slots are already populated: 4118, 4119, 4133. Weight each used slot
-- with 1 (the table's own convention, e.g. npc_text 879 = 1,1,1,1) so the row loads and the
-- gossip_menu rows referencing it stop being rejected by LoadGossipMenu (ObjectMgr.cpp:9583).
-- npc_text 8332 and 13157 carry no BroadcastTextID at all -- there is no text to weight, so their
-- menus stay for the wowhead pass.
UPDATE npc_text SET Probability0 = 1, Probability1 = 1, Probability2 = 1, Probability3 = 1, Probability4 = 1
WHERE ID = 4118 AND Probability0 + Probability1 + Probability2 + Probability3 + Probability4 + Probability5 + Probability6 + Probability7 = 0;
UPDATE npc_text SET Probability0 = 1, Probability1 = 1, Probability2 = 1, Probability3 = 1, Probability4 = 1
WHERE ID = 4119 AND Probability0 + Probability1 + Probability2 + Probability3 + Probability4 + Probability5 + Probability6 + Probability7 = 0;
UPDATE npc_text SET Probability0 = 1, Probability1 = 1, Probability2 = 1, Probability3 = 1
WHERE ID = 4133 AND Probability0 + Probability1 + Probability2 + Probability3 + Probability4 + Probability5 + Probability6 + Probability7 = 0;

-- P2(d) -- header-only gap: menu ids that have gossip_menu_option rows but no gossip_menu row
-- (LoadCreatureTemplateGossip rejects the link as "menu doesn't exist", ObjectMgr.cpp:516). 51 menus
-- are in this state. Only these 5 have a witness: same-name + same-subname creatures whose own menu
-- is valid and which all agree on one TextID; VerifiedBuild is copied from the witness row.
-- The other 46 have no witness and stay for the wowhead pass.
INSERT INTO gossip_menu (MenuID, TextID, VerifiedBuild) VALUES
(10797, 15244, 30706), -- 36077 Assistant Greely  <- 38124 Assistant Greely / menu 10966
(10836, 5721,   0),    -- 36651, 38793 Sergeant Cleese <- 50500 Sergeant Cleese / menu 12513
(12716, 14841, 42010), -- 50499 Myriam Spellwaker <- 35872/36631/38465/38794/44465 Myriam Spellwaker / menus 10698+10837
(12833, 15971, 26972), -- 52444 Thisalee Crow     <- 41006/78187 Thisalee Crow / menu 11454
(13360, 18851, 27843); -- 54751 Nozdormu          <- 54476 Nozdormu / menu 13053
