-- 36440 Drowning Watchman (14395 Gasping for Breath): bind npc_drowning_watchman (SpellHit 68735 -> rides the clicker,
-- credit 36450 once the carrier is out of the water).

UPDATE `creature_template` SET `npcflag`=16777216, `ScriptName`='npc_drowning_watchman' WHERE `entry`=36440;
