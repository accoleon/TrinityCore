-- Item 317 residual: DBErrors boot-flood, orphan-row families.
--
-- Each family is already skipped or masked in memory by the loader at boot, so
-- removing it from the DB is a runtime no-op and only removes log noise:
--
--  1. quest_poi / quest_poi_points rows whose QuestID has no quest_template row.
--     ObjectMgr.cpp:8390 logs "`quest_poi` quest id (N) Idx1 (N) does not exist
--     in `quest_template`" and skips; quest_poi_points is deleted alongside it
--     (the points table is not logged separately).
--  2. creature_quest_currency rows whose CurrencyId is not a client CurrencyTypes
--     record. ObjectMgr.cpp:10841 logs "nonexistent currency" and skips.
--     Bad ids = distinct creature_quest_currency.CurrencyId MINUS DB2 CurrencyTypes
--     ids (dev-tools/wowdb2, CurrencyTypes: 1472 ids) = {3252}; 4995 table rows.
--  3. creature_addon rows whose guid has no creature row. ObjectMgr.cpp:1195
--     logs "Creature (GUID: N) does not exist but has a record in `creature_addon`".
--  4. creature_template.npcflag UNIT_NPC_FLAG_SPELLCLICK (0x01000000) on templates
--     with no npc_spellclick_spells row. ObjectMgr.cpp:8468 does
--     `npcflag &= ~UNIT_NPC_FLAG_SPELLCLICK` in memory, so persisting the cleared
--     value is a no-op.
--
--  4b. Loader skip fallout for family 4: a template whose only npc_spellclick_spells
--     row(s) reference a spell the client cannot resolve is treated as having no
--     spellclick data, so the same loop clears the flag at boot. This is the exact
--     6-line gap between the DB predicate in 4 (1554 rows) and the A-arm log class
--     (1560 lines): templates 31883, 31893, 31894, 31895, 31896, 31897 each have a
--     row for spell 60123, absent from the client DB2 Spell/SpellName stores, so
--     npc_spellclick_spells skips it (ObjectMgr.cpp:8439) and the flag is then
--     removed (ObjectMgr.cpp:8468). Persisting that removal is the same no-op.

DELETE qp FROM quest_poi qp LEFT JOIN quest_template qt ON qt.ID = qp.QuestID WHERE qt.ID IS NULL;

DELETE qpp FROM quest_poi_points qpp LEFT JOIN quest_template qt ON qt.ID = qpp.QuestID WHERE qt.ID IS NULL;

DELETE FROM creature_quest_currency WHERE CurrencyId IN (3252);

DELETE a FROM creature_addon a LEFT JOIN creature c ON c.guid = a.guid WHERE c.guid IS NULL;

UPDATE creature_template ct
LEFT JOIN (SELECT DISTINCT npc_entry FROM npc_spellclick_spells) s ON s.npc_entry = ct.entry
SET ct.npcflag = ct.npcflag & ~0x01000000
WHERE (ct.npcflag & 0x01000000) <> 0 AND s.npc_entry IS NULL;

UPDATE creature_template
SET npcflag = npcflag & ~0x01000000
WHERE entry IN (31883, 31893, 31894, 31895, 31896, 31897) AND (npcflag & 0x01000000) <> 0;
