-- Item 531 spellclick npcflag census. Run against `world`:
--   mysql world < census.sql   (final SELECT = one row per flagless spawned template)
-- Columns: entry, name, grp (1 toggled, 2 gated, 3 specific, 4 ride-only), reason ('' = flag it).
-- cpp_hits: entries named in src/server/scripts (rg '\b<entry>\b'); refresh with the rg line at the bottom.
WITH
cpp_hits(entry) AS (SELECT 0 /* none for the 2026-10-16 set: rg hit 26572 is a spell-id enum, not a creature */),
flagless AS (
  SELECT ct.entry, ct.name, ct.ScriptName, ct.KillCredit1, ct.KillCredit2
  FROM creature_template ct
  WHERE (ct.npcflag & 16777216) = 0
    AND EXISTS (SELECT 1 FROM npc_spellclick_spells s WHERE s.npc_entry = ct.entry)
    AND EXISTS (SELECT 1 FROM creature c WHERE c.id = ct.entry)),
sai_toggle AS (
  SELECT DISTINCT entryorguid AS entry FROM smart_scripts
  WHERE source_type = 0 AND action_type IN (81,82) AND (action_param1 & 16777216) <> 0),
gated AS (SELECT DISTINCT SourceGroup AS entry FROM conditions WHERE SourceTypeOrReferenceId = 18),
rideonly AS (
  SELECT f.entry FROM flagless f
  WHERE NOT EXISTS (SELECT 1 FROM npc_spellclick_spells s WHERE s.npc_entry = f.entry AND s.spell_id <> 46598)),
carrier AS (SELECT DISTINCT entry FROM vehicle_template_accessory),
questy AS (
  SELECT ObjectID AS entry FROM quest_objectives WHERE Type IN (0,2)
  UNION SELECT id FROM creature_questender
  UNION SELECT KillCredit1 FROM creature_template WHERE KillCredit1 <> 0
  UNION SELECT KillCredit2 FROM creature_template WHERE KillCredit2 <> 0),
sai_board AS (
  SELECT DISTINCT entryorguid AS entry FROM smart_scripts
  WHERE source_type = 0 AND action_type IN (85,86) AND action_param1 = 46598
  UNION SELECT DISTINCT target_param1 FROM smart_scripts
  WHERE target_type IN (1,9,10,19,20) AND action_type IN (85,86) AND action_param1 = 46598 AND target_param1 <> 0),
event_only AS (
  SELECT f.entry FROM flagless f
  WHERE NOT EXISTS (SELECT 1 FROM creature c WHERE c.id = f.entry AND c.map NOT IN (SELECT map FROM instance_template)
                    AND c.PhaseId = 0 AND c.PhaseGroup = 0))
SELECT f.entry, f.name,
  CASE WHEN f.ScriptName <> '' OR f.entry IN (SELECT entry FROM sai_toggle) THEN 1
       WHEN f.entry IN (SELECT entry FROM gated) THEN 2
       WHEN f.entry NOT IN (SELECT entry FROM rideonly) THEN 3 ELSE 4 END AS grp,
  CASE WHEN f.ScriptName <> '' THEN 'toggled:cpp'
       WHEN f.entry IN (SELECT entry FROM sai_toggle) THEN 'toggled:sai'
       WHEN f.entry IN (SELECT entry FROM gated) OR f.entry NOT IN (SELECT entry FROM rideonly) THEN ''
       WHEN f.entry IN (SELECT entry FROM carrier) THEN 'carrier'
       WHEN f.entry IN (SELECT entry FROM questy) THEN 'quest-ungated'
       WHEN f.entry IN (SELECT entry FROM sai_board) OR f.entry IN (SELECT entry FROM cpp_hits) THEN 'scripted'
       WHEN f.entry IN (SELECT entry FROM event_only) THEN 'event'
       ELSE '' END AS reason
FROM flagless f ORDER BY grp, f.entry;
-- rg line: rg -on '\b(<entry>|...)\b' src/server/scripts
