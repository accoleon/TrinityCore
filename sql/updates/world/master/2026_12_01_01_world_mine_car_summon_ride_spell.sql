-- Item 1321: Hide In Mine Car 52463 (Inconspicuous Mine Car 190767, quest 12701) force-casts 52462 with base points
-- 46598 (Ride Vehicle Hardcoded), the spell id Spell::EffectForceCast passes on for it. 52462 summons Mine Car 28817
-- with SummonProperties 493, the only spell that uses it. As SeatNumber (3) the value 46598 became seat int8(46598) = 6
-- on a vehicle (138) with seat 0 only: the car was summoned and nobody rode it. As RideSpell (4) the summoner casts
-- 46598 on the car and takes its free seat.
UPDATE `summon_properties_addon` SET `EffectValueType` = 4 WHERE `SummonPropertiesId` = 493;
