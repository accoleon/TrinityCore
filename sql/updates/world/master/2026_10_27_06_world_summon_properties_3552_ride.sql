-- SummonProperties 3552 (Control 4, vehicle): the effect value of every spell summoning with it is a
-- control-vehicle spell. 68221 "Summon Greymane's Horse" (14293) carries 43671 Ride Vehicle; the other
-- 3552 users carry 167138, 167333, 168131 and 217102, each with aura 236 CONTROL_VEHICLE in SpellEffect.
-- Without a summon_properties_addon row Spell::EffectSummonType reads the value as nothing and the
-- summoner is never seated: the horse spawned empty beside King Genn Greymane.
DELETE FROM `summon_properties_addon` WHERE `SummonPropertiesId` = 3552;
INSERT INTO `summon_properties_addon` (`SummonPropertiesId`, `EffectValueType`) VALUES (3552, 4); -- RideSpell
