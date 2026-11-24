-- Item 1169: Holy Paladin talents with no handler (spell_paladin.cpp, Paladin1169 block).
DELETE FROM `spell_script_names` WHERE `spell_id` IN (1244878, 1245368, 19750, 82326, 275773, 414019, 433106, 26573, 1310389, 433808, 469435, 53652, 414448)
    AND `ScriptName` IN ('spell_pal_beacon_of_the_savior', 'spell_pal_beacon_of_the_savior_absorb', 'spell_pal_holy_light_heals', 'spell_pal_greater_judgment',
    'spell_pal_greater_judgment_shield', 'spell_pal_divine_guidance', 'spell_pal_divine_guidance_consecration', 'spell_pal_i1169_log_hit');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1244878, 'spell_pal_beacon_of_the_savior'),
(1245368, 'spell_pal_beacon_of_the_savior_absorb'),
(19750, 'spell_pal_holy_light_heals'),
(82326, 'spell_pal_holy_light_heals'),
(275773, 'spell_pal_greater_judgment'),
(414019, 'spell_pal_greater_judgment_shield'),
(433106, 'spell_pal_divine_guidance'),
(26573, 'spell_pal_divine_guidance_consecration'),
(1310389, 'spell_pal_i1169_log_hit'),
(433808, 'spell_pal_i1169_log_hit'),
(469435, 'spell_pal_i1169_log_hit'),
(53652, 'spell_pal_i1169_log_hit'),
(414448, 'spell_pal_i1169_log_hit');

-- Divine Guidance: a Holy Power spender cast (the spell-cost proc of Selfless Healer 85804, same phase and hit masks)
DELETE FROM `spell_proc` WHERE `SpellId` = 433106;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(433106, 0, 10, 0, 0, 0, 0, 87312, 0, 7, 1, 1027, 4, 0, 0, 100, 0, 0);
