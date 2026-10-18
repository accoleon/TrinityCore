-- Item 613: Dracthyr Evoker login spell 369728 (playercreateinfo_cast_spell) has effect 0
-- TELEPORT_UNITS with ImplicitTarget2 TARGET_DEST_NEARBY_DB (radius 500), and 369744
-- (Awaken, quest abandon) TARGET_DEST_DB; with no spell_target_position row the cast
-- finished SPELL_FAILED_NO_VALID_TARGETS before spell_dracthyr_login::HandleTeleport,
-- so the login room teleport and the intro scene 3064 never ran. The rows are the four
-- login rooms of zone_the_forbidden_reach.cpp LoginRoomData (the script relocates to a
-- random room anyway).
DELETE FROM `spell_target_position` WHERE `ID` IN (369728, 369744);
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`, `VerifiedBuild`) VALUES
(369728, 0, 0, 2570, 5725.32, -3024.26, 251.047, 0.0174533, 0),
(369728, 0, 1, 2570, 5743.03, -3067.28, 251.047, 0.7984881, 0),
(369728, 0, 2, 2570, 5787.1597, -3083.3906, 251.04698, 1.5707964, 0),
(369728, 0, 3, 2570, 5829.32, -3064.49, 251.047, 2.3649559, 0),
(369744, 0, 0, 2570, 5725.32, -3024.26, 251.047, 0.0174533, 0);
