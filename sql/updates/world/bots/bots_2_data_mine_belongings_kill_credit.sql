-- The mine mobs give the belongings kill credit.

UPDATE `creature_template` SET `KillCredit1`=217966, `faction`=14, `BaseAttackTime`=2000, `unit_flags2`=2048 WHERE `entry` IN (217963, 218423);
