-- SummonProperties 3242 (rune weapons: 49028, 1264353, 1237128): the effect value is the number of units summoned (EffectValueType 2 =
-- NumUnitsMin1). All its spells have base points 1; Everlasting Bond 377668 adds 1 to Dancing Rune Weapon 49028.
-- 273946 Hemostasis has no script: every enemy Blood Boil hits gives a stack of 273947, up to its five.

DELETE FROM `spell_script_names` WHERE `spell_id`=273946;

DELETE FROM `summon_properties_addon` WHERE `SummonPropertiesId`=3242;
INSERT INTO `summon_properties_addon` (`SummonPropertiesId`, `EffectValueType`) VALUES
(3242, 2);
