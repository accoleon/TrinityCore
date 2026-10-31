-- Item 888: Wounded Demon Hunter 100543 (38819 "Injured Demon Hunter" rescue, spellclick 192262 in npc_spellclick_spells)
-- had npcflag 0, so its spellclick was never offered; its siblings 100545 and 100549 carry UNIT_NPC_FLAG_SPELLCLICK.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 0x1000000 WHERE `entry` = 100543;
