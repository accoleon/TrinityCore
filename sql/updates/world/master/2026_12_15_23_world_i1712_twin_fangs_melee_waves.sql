-- The Twin Fangs (DungeonEncounter 3421).
-- Ithraz (257368) and Vexhul (257361) swing on their attack time whatever their tanks parry
-- (CREATURE_FLAG_EXTRA_NO_PARRY_HASTEN 0x8): a parry does not shorten their next swing.
UPDATE `creature_template` SET `flags_extra` = `flags_extra` | 0x00000008 WHERE `entry` IN (257361, 257368);
-- Stir the Depths' wave of venom (areatrigger 42316): a sphere of 5.5 yd, as long as the 2 s between two waves of a lane at
-- 5.5 yd/s, so a player standing in a lane stays inside the stream of waves.
UPDATE `areatrigger_create_properties` SET `ShapeData0` = 5.5, `ShapeData1` = 5.5 WHERE `Id` = 42316 AND `IsCustom` = 0;
