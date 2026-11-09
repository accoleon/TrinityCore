-- Never-spawned creature templates with an npc_spellclick_spells row, a click spell that is not a ride spell (aura 236,
-- control vehicle: 46598, 76649, 268221, 424882), VehicleId 0 and no ScriptName carry UNIT_NPC_FLAG_SPELLCLICK (16777216);
-- for a non-vehicle the template flag is the runtime flag.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 16777216 WHERE `entry` IN
(41776,48639,50409,52585,52884,52885,52886,52887,52888,52889,52890,53089,53131,53275,53493,53887,54247,57287,57288,57289,57328,57377,57378,57379,57443,100548,212777,215575);
