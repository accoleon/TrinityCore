-- Holy Armaments (Lightsmith). The talent's passive 1289728 teaches Holy Bulwark 432459 and keeps the
-- armament override state; a Holy Bulwark cast turns the button into Sacred Weapon 432472 and back.

DELETE FROM `spell_script_names` WHERE `spell_id`=1289728;
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((432459, 'spell_pal_holy_bulwark_cast'), (432472, 'spell_pal_sacred_weapon_cast'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(432459, 'spell_pal_holy_bulwark_cast'),
(432472, 'spell_pal_sacred_weapon_cast'),
(1289728, 'spell_pal_holy_armaments_talent');
