-- Warrior, Colossus: Demolish 436358 and its strikes, Colossal Might 440989 and the talents around them.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_warr_demolish', 'spell_warr_demolish_strike', 'spell_warr_colossal_might',
    'spell_warr_colossal_might_cleave', 'spell_warr_one_against_many', 'spell_warr_veteran_vitality', 'spell_warr_wrecked');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(436358, 'spell_warr_demolish'),
(440884, 'spell_warr_demolish_strike'),
(440886, 'spell_warr_demolish_strike'),
(440888, 'spell_warr_demolish_strike'),
(440989, 'spell_warr_colossal_might'),
(447513, 'spell_warr_wrecked'),
(845, 'spell_warr_colossal_might_cleave'),
(6572, 'spell_warr_colossal_might_cleave'),
(845, 'spell_warr_one_against_many'),
(6572, 'spell_warr_one_against_many'),
(46968, 'spell_warr_one_against_many'),
(199658, 'spell_warr_one_against_many'),
(199850, 'spell_warr_one_against_many'),
(440993, 'spell_warr_veteran_vitality');

-- Mortal Strike (class mask 0x02000000) and Shield Slam (0x200 of the second mask):
-- Colossal Might 429634 on every hit; Precise Might 431548 one stack more and Cut to the Bone 1270709 on a critical one;
-- Celeritous Conclusion's critical strike chance 1270846 is spent by the strike it raised.
DELETE FROM `spell_proc` WHERE `SpellId` IN (429634, 431548, 1270709, 1270846);
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(429634,0x00,4,0x02000000,0x00000200,0x00000000,0x00000000,0x0,0x0,0x1,0x2,0x0,0x0,0x0,0,0,0,0),
(431548,0x00,4,0x02000000,0x00000200,0x00000000,0x00000000,0x0,0x0,0x1,0x2,0x2,0x0,0x0,0,0,0,0),
(1270709,0x00,4,0x02000000,0x00000200,0x00000000,0x00000000,0x0,0x0,0x1,0x2,0x2,0x0,0x0,0,0,500,0),
(1270846,0x00,4,0x02000000,0x00000200,0x00000000,0x00000000,0x0,0x0,0x1,0x4,0x0,0x8,0x0,0,0,0,1);
