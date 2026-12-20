-- Bring Me Another 1265141: Celestial Infusion, Celestial Brew and Fortifying Brew tap a Refreshing Drink 1265140 and an Empty
-- Barrel; the drink is consumed by the first damage taken (charge 1, fully absorbed hits included) into the heal 1265145.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_monk_bring_me_another_drink', 'spell_monk_refreshing_drink');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1241059, 'spell_monk_bring_me_another_drink'),
(322507, 'spell_monk_bring_me_another_drink'),
(115203, 'spell_monk_bring_me_another_drink'),
(1265140, 'spell_monk_refreshing_drink');

DELETE FROM `spell_proc` WHERE `SpellId` = 1265140;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(1265140, 0, 0, 0, 0, 0, 0, 664232, 0, 1, 2, 1027, 0, 0, 0, 100, 0, 1);
