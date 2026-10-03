-- Item 334 batch 6: clear the GOSSIP flag where it can only open the empty frame.
--
-- The class-B residual (ObjectMgr::CheckCreatureTemplateGossip, ObjectMgr.cpp:553) after the batch-6
-- check refinement is 1,559 live = 1,470 templates whose npcflag carries another bit (their
-- interaction is supplied by that bit, so the refined check stays silent - not this migration's
-- business) + 89 templates whose sole npcflag is UNIT_NPC_FLAG_GOSSIP (1). Every one of the 89 has no
-- loadable creature_template_gossip link, no creature_queststarter/creature_questender relation and
-- no gossip script:
--   * 86 name a MenuID the loader rejects (the store-unavailable header/text remainder);
--   * of the 3 with a ScriptName only npc_announcer_toc5 (35005) actually overrides a gossip hook
--     (OnGossipHello/OnGossipSelect, trial_of_the_champion.cpp:458/485) and keeps its flag;
--   * boss_kaelthas (19622) and boss_felblood_kaelthas (24664) override no gossip hook;
--   * SmartAI: 0 of the 89 has a smart_scripts event_type 64 (SMART_EVENT_GOSSIP_HELLO).
-- So 88 flags render nothing (an empty but well-formed SMSG_GOSSIP_MESSAGE, batch 2's proof) and are
-- cleared; 35005 is left alone.
--
-- Six more are caught only at load: entries 62415/62416/62421/62422/62423/62424 declare
-- npcflag 1048577 (GOSSIP | BATTLEMASTER) but have no `battlemaster_entry` row, and
-- BattlegroundMgr::CheckBattlegroundTemplateBattlemasters (BattlegroundMgr.cpp:667-670) strips
-- UNIT_NPC_FLAG_BATTLEMASTER from exactly those templates, leaving them GOSSIP-only. They are
-- de-flagged here too.
--
-- Witness per row: absence of (a) any other npcflag bit, (b) a gossip-hook ScriptName, (c) a
-- smart_scripts gossip event. The 88 entries are listed explicitly.
UPDATE creature_template SET npcflag = npcflag & ~1
WHERE entry IN (
  9983, 19622, 23534, 24664, 34119, 36404, 38510, 38515, 38516, 48494, 48496, 50502, 52335, 53446,
  55556, 62415, 62416, 62421, 62422, 62423, 62424, 64939, 82200, 115967, 133820, 135308, 141077,
  142839, 145191, 145227, 145377, 145417,
  145418, 145524, 145657, 145658, 145719, 145720, 145721, 145723, 145727, 146270, 146273, 146276,
  146277, 146984, 147638, 148142, 148496, 148993, 149171, 149972, 150670, 150671, 150672, 150673,
  150674, 150675, 150679, 150680, 150682, 150683, 150684, 152429, 152510, 152688, 152690, 152748,
  153182, 153252, 153349, 153595, 153782, 153842, 153852, 153853, 153854, 155372, 155382, 156127,
  156344, 156392, 156975, 156977, 157200, 158198, 158213, 158214, 158215, 158216, 158217, 158218,
  158266, 159462
);

-- No `creature` spawn override with a non-zero npcflag exists for these entries (0 rows measured), but
-- the override is cleared too so a later spawn-level value cannot resurrect the dead flag.
UPDATE creature SET npcflag = npcflag & ~1
WHERE npcflag IS NOT NULL AND npcflag <> 0 AND id IN (
  9983, 19622, 23534, 24664, 34119, 36404, 38510, 38515, 38516, 48494, 48496, 50502, 52335, 53446,
  55556, 62415, 62416, 62421, 62422, 62423, 62424, 64939, 82200, 115967, 133820, 135308, 141077,
  142839, 145191, 145227, 145377, 145417,
  145418, 145524, 145657, 145658, 145719, 145720, 145721, 145723, 145727, 146270, 146273, 146276,
  146277, 146984, 147638, 148142, 148496, 148993, 149171, 149972, 150670, 150671, 150672, 150673,
  150674, 150675, 150679, 150680, 150682, 150683, 150684, 152429, 152510, 152688, 152690, 152748,
  153182, 153252, 153349, 153595, 153782, 153842, 153852, 153853, 153854, 155372, 155382, 156127,
  156344, 156392, 156975, 156977, 157200, 158198, 158213, 158214, 158215, 158216, 158217, 158218,
  158266, 159462
);
-- Witness per row: absence of (a) any other npcflag bit, (b) a gossip-hook ScriptName, (c) a
-- smart_scripts gossip event. The 94 entries are listed explicitly.
