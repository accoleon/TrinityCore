-- Gilneas: quest 14222 "Last Stand" and the Duskhaven hand-off to 14375 "Last Chance at Humanity".
-- Lord Darius Crowley 35566 (the 14222 ender) casts Last Stand Complete 72799 on the player at the
-- turn-in: 72788 teleports to Duskhaven (spell_target_position row present), binds there and teaches
-- the Worgen racials and Darkflight (RoleplayCore npc_lord_darius_crowley_35566::OnQuestReward).
-- Northgate Rebel 41015 (phase 179, 14222's area) fights the Frenzied Stalkers 35627 the quest asks
-- for (LoA-Pandaria v1.0.4 SmartAI 41015 id 0: Out of Combat every 2 s - Attack Frenzied Stalker).
-- The LoA row targets CREATURE_RANGE with max distance 0; this row uses CLOSEST_CREATURE within
-- 40 yd, the span of the rebels' and stalkers' spawns at the cathedral (derived).
-- King Genn Greymane 36332, giver and ender of 14375 in Duskhaven, has no spawn; LoA-Pandaria v1.0.4
-- spawns him at Duskhaven (creature 375757, map 654 zone 4714 area 4786, phaseMask 1|4096: always visible).

DELETE FROM `creature` WHERE `guid`=99275105;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `curHealthPct`) VALUES
(99275105, 36332, 654, 4714, 4786, -1820.89, 2292.93, 42.1128, 0.334925, 300, 100);

UPDATE `creature_template` SET `ScriptName`='npc_lord_darius_crowley_last_stand' WHERE `entry`=35566;
