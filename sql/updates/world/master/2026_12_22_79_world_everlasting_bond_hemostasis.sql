-- SummonProperties 3242 (rune weapons: 49028, 1264353, 1237128): the effect value is the number of units summoned (EffectValueType 2 =
-- NumUnitsMin1). All its spells have base points 1; Everlasting Bond 377668 adds 1 to Dancing Rune Weapon 49028.
DELETE FROM `summon_properties_addon` WHERE `SummonPropertiesId`=3242;
INSERT INTO `summon_properties_addon` (`SummonPropertiesId`,`EffectValueType`) VALUES
(3242,2);

-- 273946 Hemostasis: the first two enemies of one Blood Boil give a stack each
DELETE FROM `spell_script_names` WHERE `spell_id`=273946 AND `ScriptName`='spell_dk_hemostasis';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(273946,'spell_dk_hemostasis');
