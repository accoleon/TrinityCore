-- Wounded Demon Hunter 100543 (38819 "Injured Demon Hunter" rescue, spellclick 192262 in npc_spellclick_spells)
-- had npcflag 0, so its spellclick was never offered; its siblings 100545 and 100549 carry UNIT_NPC_FLAG_SPELLCLICK.

UPDATE `creature_template` SET `unit_flags`=0, `unit_flags2`=2048, `ScriptName`='npc_wounded_demon_hunter', `VerifiedBuild`=70575 WHERE `entry`=100543;
