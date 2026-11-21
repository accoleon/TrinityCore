-- Item 1148: Brewmaster Monk Stagger 124255. Its periodic tick deals the pool's amount, which was already
-- mitigated (armor included) before it was staggered; armor must not reduce it a second time.
DELETE FROM `spell_custom_attr` WHERE `entry` = 124255;
INSERT INTO `spell_custom_attr` (`entry`, `attributes`) VALUES (124255, 0x00008000); -- SPELL_ATTR0_CU_IGNORE_ARMOR
