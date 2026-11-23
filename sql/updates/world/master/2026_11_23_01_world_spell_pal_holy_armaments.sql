-- Item 1117: Holy Armaments (Lightsmith). The talent's passive 1289728 teaches Holy Bulwark 432459 and keeps the
-- armament override state; a Holy Bulwark cast turns the button into Sacred Weapon 432472 and back.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_pal_holy_armaments_talent','spell_pal_holy_bulwark_cast','spell_pal_sacred_weapon_cast');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1289728,'spell_pal_holy_armaments_talent'),
(432459,'spell_pal_holy_bulwark_cast'),
(432472,'spell_pal_sacred_weapon_cast');
