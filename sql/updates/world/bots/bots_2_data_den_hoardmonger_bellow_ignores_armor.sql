-- The Hoardmonger's Ravenous Bellow (1234681) and Hearty Bellow (1235125) ignore armor (their tooltips: "Ignores armor."); no
-- client attribute carries it, so the core reduced them by the victim's armor. SPELL_ATTR0_CU_IGNORE_ARMOR = 0x00008000.

DELETE FROM `spell_custom_attr` WHERE `entry` IN (1234681, 1235125);
INSERT INTO `spell_custom_attr` (`entry`, `attributes`) VALUES
(1234681, 32768),
(1235125, 32768);
