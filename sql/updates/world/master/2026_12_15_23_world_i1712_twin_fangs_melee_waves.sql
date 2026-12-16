-- The Twin Fangs (DungeonEncounter 3421): Ithraz (257368) and Vexhul (257361) swing on their attack time whatever their
-- tanks parry (CREATURE_FLAG_EXTRA_NO_PARRY_HASTEN 0x8): a parry does not shorten their next swing.
UPDATE `creature_template` SET `flags_extra` = `flags_extra` | 0x00000008 WHERE `entry` IN (257361, 257368);
