-- batch 6: clear the GOSSIP flag where it can only open the empty frame.
-- The class-B residual (ObjectMgr::CheckCreatureTemplateGossip, ObjectMgr.cpp:553) after the batch-6
-- check refinement is 1,559 live = 1,470 templates whose npcflag carries another bit (their
-- interaction is supplied by that bit, so the refined check stays silent - not this migration's
-- business) + 89 templates whose sole npcflag is UNIT_NPC_FLAG_GOSSIP (1). Every one of the 89 has no
-- loadable creature_template_gossip link, no creature_queststarter/creature_questender relation and
-- no gossip script:
-- * 86 name a MenuID the loader rejects (the store-unavailable header/text remainder);
-- * of the 3 with a ScriptName only npc_announcer_toc5 (35005) actually overrides a gossip hook
-- (OnGossipHello/OnGossipSelect, trial_of_the_champion.cpp:458/485) and keeps its flag;
-- * boss_kaelthas (19622) and boss_felblood_kaelthas (24664) override no gossip hook;
-- * SmartAI: 0 of the 89 has a smart_scripts event_type 64 (SMART_EVENT_GOSSIP_HELLO).
-- So 88 flags render nothing (an empty but well-formed SMSG_GOSSIP_MESSAGE, batch 2's proof) and are
-- cleared; 35005 is left alone.
-- Six more are caught only at load: entries 62415/62416/62421/62422/62423/62424 declare
-- npcflag 1048577 (GOSSIP | BATTLEMASTER) but have no `battlemaster_entry` row, and
-- BattlegroundMgr::CheckBattlegroundTemplateBattlemasters (BattlegroundMgr.cpp:667-670) strips
-- UNIT_NPC_FLAG_BATTLEMASTER from exactly those templates, leaving them GOSSIP-only. They are
-- de-flagged here too.
-- Witness per row: absence of (a) any other npcflag bit, (b) a gossip-hook ScriptName, (c) a
-- smart_scripts gossip event. The 88 entries are listed explicitly.
-- No `creature` spawn override with a non-zero npcflag exists for these entries (0 rows measured), but
-- the override is cleared too so a later spawn-level value cannot resurrect the dead flag.
-- smart_scripts gossip event. The 94 entries are listed explicitly.

UPDATE `creature_template` SET `npcflag`=0 WHERE `entry` IN (9983, 23534, 36404, 38510, 50502, 52335, 53446, 55556, 64939, 115967, 135308, 141077, 142839, 145227, 145377, 145417, 145418, 145524, 145657, 145658, 145719, 145721, 145723, 145727, 147638, 148142, 148496, 148993, 149171, 150670, 150671, 150672, 150673, 150674, 150675, 150679, 150680, 150682, 150683, 152429, 152510, 152688, 153252, 153595, 153782, 153842, 153852, 153853, 153854, 155372, 155382, 156127, 156344, 156392, 156975, 156977, 157200, 158198, 158214, 158215, 158216, 158217, 158218, 158266, 159462);
UPDATE `creature_template` SET `npcflag`=0, `flags_extra`=1 WHERE `entry`=19622;
UPDATE `creature_template` SET `npcflag`=0, `unit_flags2`=2048, `flags_extra`=0 WHERE `entry`=24664;
UPDATE `creature_template` SET `npcflag`=0, `unit_flags2`=2048 WHERE `entry` IN (34119, 38515, 38516, 48494, 48496, 153349);
UPDATE `creature_template` SET `npcflag`=1048576 WHERE `entry` IN (62415, 62416, 62421, 62422, 62423, 62424);
UPDATE `creature_template` SET `npcflag`=0, `unit_flags`=832 WHERE `entry`=82200;
UPDATE `creature_template` SET `npcflag`=0, `unit_flags3`=0 WHERE `entry` IN (133820, 146984, 152690, 158213);
UPDATE `creature_template` SET `npcflag`=0, `unit_flags`=768 WHERE `entry`=149972;
UPDATE `creature_template` SET `npcflag`=0, `unit_flags2`=2048, `unit_flags3`=524288 WHERE `entry`=153182;
