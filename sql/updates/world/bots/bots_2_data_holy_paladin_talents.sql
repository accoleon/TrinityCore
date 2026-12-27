-- Holy Paladin talents with no handler (spell_paladin.cpp, Paladin1169 block).
-- Divine Guidance: a Holy Power spender cast (the spell-cost proc of Selfless Healer 85804, same phase and hit masks)
-- Selfless Healer (Holy): a Flash of Light 19750 (SpellFamilyMask0 0x40000000) or Holy Light 82326 (SpellFamilyMask2 0x400) heal
-- the paladin deals (helpful spell, hit phase, heal type); spell_pal_selfless_healer_holy keeps the heals on an ally

DELETE FROM `spell_proc` WHERE `SpellId` IN (433106, 469434);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask2`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `Chance`) VALUES
(433106, 10, 0, 0, 87312, 7, 1, 1027, 0, 0, 100),
(469434, 10, 1073741824, 1024, 16384, 2, 2, 0, 0, 1, 100);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (19750, 82326, 414019, 433106, 469434, 1244878, 1245368, 1310389);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((26573, 'spell_pal_divine_guidance_consecration'), (275773, 'spell_pal_greater_judgment'), (1241413, 'spell_pal_greater_judgment'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(19750, 'spell_pal_holy_light_heals'),
(26573, 'spell_pal_divine_guidance_consecration'),
(82326, 'spell_pal_holy_light_heals'),
(275773, 'spell_pal_greater_judgment'),
(414019, 'spell_pal_greater_judgment_shield'),
(433106, 'spell_pal_divine_guidance'),
(469434, 'spell_pal_selfless_healer_holy'),
(1241413, 'spell_pal_greater_judgment'),
(1244878, 'spell_pal_beacon_of_the_savior'),
(1245368, 'spell_pal_beacon_of_the_savior_absorb'),
(1310389, 'spell_pal_divine_guidance_heal');
