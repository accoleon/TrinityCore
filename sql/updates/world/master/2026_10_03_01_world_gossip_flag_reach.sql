-- Item 334 batch 5: make the reachable gossip menus reachable.
--
-- ObjectMgr::CheckCreatureTemplateGossip (ObjectMgr.cpp:538) reports class A
--   "Creature (Entry: N) has assigned gossip menu, but npcflag does not include UNIT_NPC_FLAG_GOSSIP."
-- (ObjectMgr.cpp:551-552) for every creature_template whose loaded gossip-menu list is non-empty and
-- whose npcflag lacks the GOSSIP bit (0x1).  The window can never open: the client has no way to send
-- CMSG_GOSSIP_HELLO for it.  This migration adds exactly that missing bit.
--
-- The set is defined by the loader, not by guesswork.  `GossipMenuIds` (what class A tests) is filled
-- by ObjectMgr::LoadCreatureTemplateGossip, which accepts a `creature_template_gossip` row only when
-- GetGossipMenusMapBounds(menuID) is non-empty (ObjectMgr.cpp:513-518).  `_gossipMenusStore` is filled
-- by ObjectMgr::LoadGossipMenu, which skips a `gossip_menu` row whose
-- GetNpcText(TextID) is null (ObjectMgr.cpp:9595), and GetNpcText (ObjectMgr.cpp:6285) is null unless
-- ObjectMgr::LoadNPCText put the id in `_npcTextStore`, i.e. the `npc_text` row exists, its TextID is
-- non-zero and its probability sum is > 0 (ObjectMgr.cpp:6355-6360).
--
-- Predicate (exactly the loader's accepted links):
--   entry IN (SELECT DISTINCT ctg.CreatureID FROM creature_template_gossip ctg
--             JOIN gossip_menu gm ON gm.MenuID = ctg.MenuID
--             JOIN npc_text   nt ON nt.ID    = gm.TextID
--             WHERE gm.TextID <> 0
--               AND (nt.Probability0+..+nt.Probability7) > 0)
--
-- Measured on this slice's clone of the live DB (boot of revision dfbad250f008, batches 1-4 applied):
--   class A count = 169  (the boot's own INFO count, logs/worldserver/SqlDetail.log)
--   predicate count = 169  -> exact match, nothing else is class A
--   `creature_template` rows with a `creature_template_gossip` link but no resolvable menu = 17
--     (16 link to a menu with no `gossip_menu` row at all; 1 links only to a `gossip_menu` row whose
--      TextID resolves to an `npc_text` row the loader zeroed) -> not class A, left alone: giving them
--      the flag would create exactly the empty gossip frame batch 2 removed.
--   `creature` rows that gain the bit = 0 (none of the 169 has a spawn row with a non-zero npcflag
--     override; a zero override means "inherit from the template", so nothing must be invented).
--
-- Only the flag is written; no npc_text or gossip_menu content is touched, so the loader counters and
-- the DBErrors families involved are unchanged by construction ({update} = {flag}).

-- creature_template: add UNIT_NPC_FLAG_GOSSIP (0x1) to the templates whose assigned menu actually
-- loaded and that lack the bit.
UPDATE `creature_template`
SET `npcflag` = `npcflag` | 1
WHERE (`npcflag` & 1) = 0
  AND `entry` IN (
      SELECT DISTINCT `ctg`.`CreatureID`
      FROM `creature_template_gossip` AS `ctg`
      JOIN `gossip_menu` AS `gm` ON `gm`.`MenuID` = `ctg`.`MenuID`
      JOIN `npc_text`   AS `nt` ON `nt`.`ID`    = `gm`.`TextID`
      WHERE `gm`.`TextID` <> 0
        AND (`nt`.`Probability0` + `nt`.`Probability1` + `nt`.`Probability2` + `nt`.`Probability3`
           + `nt`.`Probability4` + `nt`.`Probability5` + `nt`.`Probability6` + `nt`.`Probability7`) > 0
  );

-- creature (spawn rows): the same bit on a spawn's explicit override row, only where one already
-- exists (`npcflag <> 0`); a zero override inherits the template and must stay zero.
UPDATE `creature`
SET `npcflag` = `npcflag` | 1
WHERE `npcflag` IS NOT NULL
  AND `npcflag` <> 0
  AND (`npcflag` & 1) = 0
  AND `id` IN (
      SELECT DISTINCT `ctg`.`CreatureID`
      FROM `creature_template_gossip` AS `ctg`
      JOIN `gossip_menu` AS `gm` ON `gm`.`MenuID` = `ctg`.`MenuID`
      JOIN `npc_text`   AS `nt` ON `nt`.`ID`    = `gm`.`TextID`
      WHERE `gm`.`TextID` <> 0
        AND (`nt`.`Probability0` + `nt`.`Probability1` + `nt`.`Probability2` + `nt`.`Probability3`
           + `nt`.`Probability4` + `nt`.`Probability5` + `nt`.`Probability6` + `nt`.`Probability7`) > 0
  );
