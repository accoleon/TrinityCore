-- The grell that a slay quest counts and a collect quest loots takes attacks: no uninteractible or combat immunity flags.

UPDATE `creature_template` SET `unit_flags`=0, `unit_flags2`=2048, `AIName`='SmartAI' WHERE `entry`=109045;
