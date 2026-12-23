-- Never-spawned creature templates with an npc_spellclick_spells row, a click spell that is not a ride spell (aura 236,
-- control vehicle: 46598, 76649, 268221, 424882), VehicleId 0 and no ScriptName carry UNIT_NPC_FLAG_SPELLCLICK (16777216);
-- for a non-vehicle the template flag is the runtime flag.

UPDATE `creature_template` SET `npcflag`=16777216 WHERE `entry` IN (41776, 52585, 52884, 52885, 52886, 52887, 52888, 52889, 52890, 53089, 53131, 53275, 53493, 53887, 54247, 57287, 57288, 57289, 57328, 57377, 57378, 57379, 57443, 215575);
UPDATE `creature_template` SET `npcflag`=16777216, `unit_flags2`=2048 WHERE `entry`=48639;
UPDATE `creature_template` SET `npcflag`=16777216, `unit_flags`=512 WHERE `entry`=50409;
UPDATE `creature_template` SET `unit_flags2`=2048 WHERE `entry`=100548;
UPDATE `creature_template` SET `faction`=35, `npcflag`=16777216 WHERE `entry`=212777;
