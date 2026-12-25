-- Protection Paladin talents whose effects are dummies: Shining Light, Solace, Bulwark of Order, Blessed Word, Strength in Adversity,
-- Bulwark of Righteous Fury, Gift of the Golden Val'kyr and Seal of Reprisal.
-- Solace procs from Consecration's strikes, which count as periodic damage (ProcFlags 262144); it has no proc chance of its own in the client data.
-- AttributesMask 2: the triggered casts count (Divine Toll's Avenger's Shields, Consecration's ticks, Guided Prayer's Word of Glory).
-- 24: the free Word of Glory takes one stack, and only when it was made free. 386652 is taken at the end of the cast, after every target.

DELETE FROM `spell_proc` WHERE `SpellId` IN (209389, 321136, 327510, 386652, 1245891, 1301732);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `Chance`) VALUES
(209389, 10, 16384, 0, 0, 0, 0, 1, 2, 1027, 2, 100),
(321136, 10, 0, 1048576, 0, 16, 4, 7, 1, 0, 0, 100),
(327510, 10, 0, 0, 16384, 0, 0, 7, 1, 0, 24, 100),
(386652, 10, 0, 1048576, 0, 0, 0, 7, 4, 16383, 0, 100),
(1245891, 10, 32, 0, 0, 262144, 0, 1, 2, 1027, 2, 100),
(1301732, 10, 0, 0, 16384, 0, 0, 2, 2, 0, 2, 100);

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_pal_shining_light', 'spell_pal_solace', 'spell_pal_bulwark_of_order', 'spell_pal_blessed_word', 'spell_pal_avengers_shield_talents', 'spell_pal_seal_of_reprisal');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(321136, 'spell_pal_shining_light'),
(1245891, 'spell_pal_solace'),
(209389, 'spell_pal_bulwark_of_order'),
(1301732, 'spell_pal_blessed_word'),
(31935, 'spell_pal_avengers_shield_talents'),
(35395, 'spell_pal_seal_of_reprisal'),
(53595, 'spell_pal_seal_of_reprisal'),
(204301, 'spell_pal_seal_of_reprisal');
