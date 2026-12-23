-- Run speeds of Den of Nalorakk trash on straight steady runs in stored Mythic Keystone logs:
-- Territorial Matriarch 241808 8.0 yd/s (12.0 with its 50% enrage), Frostfang 241874 and Glacial Revenant 241876 7.0 yd/s.

UPDATE `creature_template` SET `speed_run`=1.14286 WHERE `entry`=241808;
UPDATE `creature_template` SET `faction`=16, `speed_run`=1, `AIName`='SmartAI' WHERE `entry` IN (241874, 241876);
