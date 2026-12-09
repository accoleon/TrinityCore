-- The mine mobs give the belongings kill credit.
UPDATE `creature_template` SET `KillCredit1`=217966 WHERE `entry` IN (217963,218423) AND `KillCredit1` IN (0,217966);
