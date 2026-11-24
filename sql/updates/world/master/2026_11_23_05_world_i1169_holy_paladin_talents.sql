-- Item 1169: Holy Paladin talents with no handler (spell_paladin.cpp, Paladin1169 block).
DELETE FROM `spell_script_names` WHERE `spell_id` IN (1244878, 1245368, 19750, 82326, 433106, 26573, 469434, 275773, 414019)
    AND `ScriptName` IN ('spell_pal_beacon_of_the_savior', 'spell_pal_beacon_of_the_savior_absorb', 'spell_pal_holy_light_heals',
    'spell_pal_divine_guidance', 'spell_pal_divine_guidance_consecration', 'spell_pal_selfless_healer_holy', 'spell_pal_greater_judgment',
    'spell_pal_greater_judgment_shield');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1244878, 'spell_pal_beacon_of_the_savior'),
(1245368, 'spell_pal_beacon_of_the_savior_absorb'),
(19750, 'spell_pal_holy_light_heals'),
(82326, 'spell_pal_holy_light_heals'),
(433106, 'spell_pal_divine_guidance'),
(26573, 'spell_pal_divine_guidance_consecration'),
(469434, 'spell_pal_selfless_healer_holy'),
(275773, 'spell_pal_greater_judgment'),
(414019, 'spell_pal_greater_judgment_shield');

-- Divine Guidance: a Holy Power spender cast (the spell-cost proc of Selfless Healer 85804, same phase and hit masks)
DELETE FROM `spell_proc` WHERE `SpellId` = 433106;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(433106, 0, 10, 0, 0, 0, 0, 87312, 0, 7, 1, 1027, 4, 0, 0, 100, 0, 0);

-- Selfless Healer (Holy): a Flash of Light 19750 (SpellFamilyMask0 0x40000000) or Holy Light 82326 (SpellFamilyMask2 0x400) heal
-- the paladin deals (helpful spell, hit phase, heal type); spell_pal_selfless_healer_holy keeps the heals on an ally
DELETE FROM `spell_proc` WHERE `SpellId` = 469434;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(469434, 0, 10, 0x40000000, 0, 0x400, 0, 0x4000, 0, 2, 2, 0, 0, 0x1, 0, 100, 0, 0);
