-- Hostile Nokhud Fighter (8200004) gives kill credit for quest 66021 objective creature 187297.
UPDATE `creature_template` SET `KillCredit2` = 187297 WHERE `entry` = 8200004 AND `KillCredit2` <> 187297;
