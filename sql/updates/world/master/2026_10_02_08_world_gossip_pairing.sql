-- Item 334 batch 1: the creature gossip pairing content (creature_template_gossip / npcflag).
--
-- Census (this slice, a clone of the live DB, boot of revision 36f9bfe1f4):
--   class A  "has assigned gossip menu, but npcflag does not include UNIT_NPC_FLAG_GOSSIP" = 224
--   class B  "has npcflag UNIT_NPC_FLAG_GOSSIP, but gossip menu is unassigned"             = 5577
-- Both are INFO on the sql.sql logger emitted by ObjectMgr::CheckCreatureTemplateGossip
-- (ObjectMgr.cpp:538), so they land in logs/worldserver/SqlDetail.log.
--
-- "loaded gossip menu" below is exactly the loader's rule (ObjectMgr::LoadGossipMenu ->
-- ObjectMgr::LoadNPCText): a gossip_menu row with TextID <> 0 whose npc_text row exists and
-- whose probability sum is > 0.  Only such menus enter _gossipMenusStore, and only they can
-- make a creature_template_gossip row survive ObjectMgr::LoadCreatureTemplateGossip.  The rule
-- is reproduced from the boot's own counters, which match it exactly on this DB:
--   ">> Loaded 15451 npc texts"       = npc_text rows with a positive probability sum
--   ">> Loaded 12299 gossip_menu IDs" = qualifying gossip_menu rows
-- which is why the class sizes the rule yields in SQL are 224 / 5577, the boot's numbers.
--
-- Only the subsets whose correct content is derivable from this TDB itself are changed, and
-- every changed row carries its witness.  The subsets left alone (with the reason) are in
-- trinitycore/docs/evidence/334-gossip-content/EVIDENCE.md.
--
-- The witnesses used below are all internal to TDB:
--   * a MenuID that another creature_template row already carries together with
--     UNIT_NPC_FLAG_GOSSIP (same creature_template_gossip table) -> the menu is a real gossip menu;
--   * a creature_template row with the same name AND subname that already carries both the flag
--     and a loaded menu -> the same NPC re-IDed;
--   * for class B, every such same-name+subname witness agreeing on one MenuID -> the menu that
--     NPC family uses (entries whose witnesses disagree are left alone).
--
-- A/B expectation (the two boot-census line counts): 224 -> 122 and 5577 -> 5197.  Statement B
-- runs after A, so A's newly flagged rows are among B's witnesses; 380 is the count of B's
-- inserts in that order, exactly, as measured in a rolled-back dry run of this file.

-- A) class A, 102 rows: the creature already has a loaded gossip menu assigned; add the flag,
--    the half the check reports missing.
--      A1 (53) the MenuID is also assigned to a creature that carries the flag;
--      A2 (58) an identically named (name + subname) creature carries both the flag and a
--              loaded menu;  102 = |A1 u A2|.
--    A2 entries keep their own assigned menu -- only the flag is added.
--    The witness sets are derived tables (materialised) because MySQL refuses to read the
--    UPDATE target in a WHERE subquery (error 1093).
UPDATE `creature_template` AS ct
JOIN `creature_template_gossip` AS ctg ON ctg.`CreatureID` = ct.`Entry`
LEFT JOIN (
    SELECT DISTINCT g2.`MenuID`
    FROM `creature_template_gossip` g2
    JOIN `creature_template` c2 ON c2.`Entry` = g2.`CreatureID`
    WHERE (c2.`npcflag` & 1) <> 0
      AND g2.`MenuID` IN (
          SELECT gm.`MenuID` FROM `gossip_menu` gm
          JOIN `npc_text` nt ON nt.`ID` = gm.`TextID`
          WHERE gm.`TextID` <> 0
            AND (nt.`Probability0`+nt.`Probability1`+nt.`Probability2`+nt.`Probability3`+nt.`Probability4`+nt.`Probability5`+nt.`Probability6`+nt.`Probability7`) > 0)
) wm ON wm.`MenuID` = ctg.`MenuID`
LEFT JOIN (
    SELECT DISTINCT c3.`name`, c3.`subname`
    FROM `creature_template` c3
    JOIN `creature_template_gossip` g3 ON g3.`CreatureID` = c3.`Entry`
    WHERE (c3.`npcflag` & 1) <> 0
      AND g3.`MenuID` IN (
          SELECT gm.`MenuID` FROM `gossip_menu` gm
          JOIN `npc_text` nt ON nt.`ID` = gm.`TextID`
          WHERE gm.`TextID` <> 0
            AND (nt.`Probability0`+nt.`Probability1`+nt.`Probability2`+nt.`Probability3`+nt.`Probability4`+nt.`Probability5`+nt.`Probability6`+nt.`Probability7`) > 0)
) wn ON wn.`name` = ct.`name` AND wn.`subname` <=> ct.`subname`
SET ct.`npcflag` = ct.`npcflag` | 1
WHERE (ct.`npcflag` & 1) = 0
  AND ctg.`MenuID` IN (
      SELECT gm.`MenuID` FROM `gossip_menu` gm
      JOIN `npc_text` nt ON nt.`ID` = gm.`TextID`
      WHERE gm.`TextID` <> 0
        AND (nt.`Probability0`+nt.`Probability1`+nt.`Probability2`+nt.`Probability3`+nt.`Probability4`+nt.`Probability5`+nt.`Probability6`+nt.`Probability7`) > 0)
  AND (wm.`MenuID` IS NOT NULL OR wn.`name` IS NOT NULL);

-- B) class B, 380 rows: the creature carries UNIT_NPC_FLAG_GOSSIP but has no
--    creature_template_gossip row at all (4805 of the 5577 are in that state; the other 772
--    carry a row whose menu is missing from gossip_menu and needs its content -- see the
--    evidence doc).  Assign the menu the creature's own NPC family uses: the witness is a
--    creature_template row with the same name AND subname that carries both the flag and a
--    loaded menu, and the row is inserted only when every such witness agrees on one MenuID.
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`)
SELECT `CreatureID`, `MenuID`, 0
FROM (
    SELECT ct.`Entry` AS `CreatureID`, MIN(w.`MenuID`) AS `MenuID`
    FROM `creature_template` ct
    JOIN (
        SELECT DISTINCT c2.`name`, c2.`subname`, g2.`MenuID`
        FROM `creature_template` c2
        JOIN `creature_template_gossip` g2 ON g2.`CreatureID` = c2.`Entry`
        WHERE (c2.`npcflag` & 1) <> 0
          AND g2.`MenuID` IN (
              SELECT gm.`MenuID` FROM `gossip_menu` gm
              JOIN `npc_text` nt ON nt.`ID` = gm.`TextID`
              WHERE gm.`TextID` <> 0
                AND (nt.`Probability0`+nt.`Probability1`+nt.`Probability2`+nt.`Probability3`+nt.`Probability4`+nt.`Probability5`+nt.`Probability6`+nt.`Probability7`) > 0)
    ) w ON w.`name` = ct.`name` AND w.`subname` <=> ct.`subname`
    LEFT JOIN (
        SELECT DISTINCT `CreatureID` FROM `creature_template_gossip`
    ) h ON h.`CreatureID` = ct.`Entry`
    WHERE (ct.`npcflag` & 1) <> 0
      AND h.`CreatureID` IS NULL
    GROUP BY ct.`Entry`
    HAVING COUNT(DISTINCT w.`MenuID`) = 1
) s;
