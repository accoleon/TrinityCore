-- Hungering Pyre (1289855, Echo of Jawae, Nek'zali the Soulcoiler): its damage is split evenly between the players
-- within 10 yd (the spell's own description); the DB2 carries no split flag, so the share is a custom attribute.
DELETE FROM `spell_custom_attr` WHERE `entry` = 1289855;
INSERT INTO `spell_custom_attr` (`entry`, `attributes`) VALUES (1289855, 0x00000008); -- SPELL_ATTR0_CU_SHARE_DAMAGE
