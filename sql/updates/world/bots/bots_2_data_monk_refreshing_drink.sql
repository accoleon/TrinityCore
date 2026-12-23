-- Bring Me Another 1265141: Celestial Infusion, Celestial Brew and Fortifying Brew tap a Refreshing Drink 1265140 and an Empty
-- Barrel; the drink is consumed by the first damage taken (charge 1, fully absorbed hits included) into the heal 1265145.

DELETE FROM `spell_proc` WHERE `SpellId`=1265140;
INSERT INTO `spell_proc` (`SpellId`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `Chance`, `Charges`) VALUES
(1265140, 664232, 1, 2, 1027, 100, 1);

DELETE FROM `spell_script_names` WHERE `spell_id`=1265140;
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_monk_bring_me_another_drink' AND `spell_id` IN (115203, 322507, 1241059);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(115203, 'spell_monk_bring_me_another_drink'),
(322507, 'spell_monk_bring_me_another_drink'),
(1241059, 'spell_monk_bring_me_another_drink'),
(1265140, 'spell_monk_refreshing_drink');
