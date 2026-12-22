-- Den of Nalorakk (map 2825), every difficulty: the Keen-Eyed Striker 245752 on its perch (spawn 11000596) comes down to Berry Bush
-- 11000478 by itself when the party wakes in the dream, and casts Scavenge 1239394 there once, whether it is attacked or not
-- (Warcraft Logs: 21 of 24 keystone runs show the cast, 22-34 s after the key start, or 1.5-5.6 s after its Sap or Imprison ended). The script
-- casts it; the SmartAI row that cast it on aggro goes, Razor Dive (row 0) stays.
UPDATE `creature_template` SET `ScriptName`='npc_den_of_nalorakk_berry_striker' WHERE `entry`=245752;
DELETE FROM `smart_scripts` WHERE `entryorguid`=245752 AND `source_type`=0 AND `id`=1 AND `action_type`=11 AND `action_param1`=1239394;
