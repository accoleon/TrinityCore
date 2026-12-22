-- Vanish 1856 is a melee class ability and spends the one proc charge of its own stealth 11327, which ended the stealth as it began.
-- 64 = SPELL_ATTR0_CU_DONT_BREAK_STEALTH.
INSERT INTO `spell_custom_attr` (`entry`,`attributes`) VALUES (1856,64) ON DUPLICATE KEY UPDATE `attributes` = `attributes` | 64;
