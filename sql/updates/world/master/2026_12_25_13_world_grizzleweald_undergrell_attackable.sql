-- The grell that a slay quest counts and a collect quest loots takes attacks: no uninteractible or combat immunity flags.
UPDATE `creature_template` SET `unit_flags` = `unit_flags` & ~(0x02000000 | 0x00000100 | 0x00000200) WHERE `entry` = 109045;
