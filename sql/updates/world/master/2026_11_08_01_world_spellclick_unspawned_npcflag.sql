-- Never-spawned creature templates with an npc_spellclick_spells row, a click spell other than 46598 (Ride Vehicle),
-- VehicleId 0 and no ScriptName carry UNIT_NPC_FLAG_SPELLCLICK (16777216); for a non-vehicle the template flag is the runtime flag.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 16777216 WHERE `entry` IN
(39128,41776,48639,50409,52585,52884,52885,52886,52887,52888,52889,52890,53089,53131,53275,53493,53887,54247,57287,57288,57289,57328,57377,57378,57379,57443,100548,211559,212777,215575,228881);
