-- Warrior, Colossus: Demolish 436358 and its strikes, Colossal Might 440989 and the talents around them.
-- Mortal Strike (class mask 0x02000000) and Shield Slam (0x200 of the second mask):
-- Colossal Might 429634 on every hit; Precise Might 431548 one stack more and Cut to the Bone 1270709 on a critical one;
-- Celeritous Conclusion's critical strike chance 1270846 is spent by the strike it raised.

DELETE FROM `spell_proc` WHERE `SpellId` IN (429634, 431548, 1270709, 1270846);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `Cooldown`, `Charges`) VALUES
(429634, 4, 33554432, 512, 1, 2, 0, 0, 0, 0),
(431548, 4, 33554432, 512, 1, 2, 2, 0, 0, 0),
(1270709, 4, 33554432, 512, 1, 2, 2, 0, 500, 0),
(1270846, 4, 33554432, 512, 1, 4, 0, 8, 0, 1);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (199658, 199850, 436358, 440884, 440886, 440888, 440989, 440993, 447513);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((845, 'spell_warr_colossal_might_cleave'), (845, 'spell_warr_one_against_many'), (6572, 'spell_warr_colossal_might_cleave'), (6572, 'spell_warr_one_against_many'), (46968, 'spell_warr_one_against_many'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(845, 'spell_warr_colossal_might_cleave'),
(845, 'spell_warr_one_against_many'),
(6572, 'spell_warr_colossal_might_cleave'),
(6572, 'spell_warr_one_against_many'),
(46968, 'spell_warr_one_against_many'),
(199658, 'spell_warr_one_against_many'),
(199850, 'spell_warr_one_against_many'),
(436358, 'spell_warr_demolish'),
(440884, 'spell_warr_demolish_strike'),
(440886, 'spell_warr_demolish_strike'),
(440888, 'spell_warr_demolish_strike'),
(440989, 'spell_warr_colossal_might'),
(440993, 'spell_warr_veteran_vitality'),
(447513, 'spell_warr_wrecked');
