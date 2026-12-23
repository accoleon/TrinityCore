-- Brewmaster Monk Stagger 124255. Its periodic tick deals the pool's amount, which was already
-- mitigated (armor included) before it was staggered; armor must not reduce it a second time.
-- SPELL_ATTR0_CU_IGNORE_ARMOR

DELETE FROM `spell_custom_attr` WHERE `entry`=124255;
INSERT INTO `spell_custom_attr` (`entry`, `attributes`) VALUES
(124255, 32768);
