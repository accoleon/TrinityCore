-- Mirror Image (src/server/scripts/Spells/spell_mage.cpp).
-- 55342 summons its images through 321686; a direct hit on the mage makes one of them dissipate, at most one in 2 s (the aura's client
-- proc flags and recovery; without this row an aura of these types gets no proc).
-- 1309497 Refractive Images prevents a part of a hit and has Refraction 1309786 deal the same part of the rest over 8 s.

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_mage_mirror_image', 'spell_mage_mirror_image_aura', 'spell_mage_refractive_images', 'spell_mage_refraction');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(55342, 'spell_mage_mirror_image'),
(1309497, 'spell_mage_refractive_images'),
(1309786, 'spell_mage_refraction');

DELETE FROM `spell_proc` WHERE `SpellId`=55342;
INSERT INTO `spell_proc` (`SpellId`, `ProcFlags`, `SpellTypeMask`, `Cooldown`) VALUES
(55342, 139944, 1, 2000);
