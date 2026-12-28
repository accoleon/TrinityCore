-- To the Dragon Isles! 65444 (Horde), the crossing from Orgrimmar to the Dragonscale Basecamp landing.
-- * The zeppelin "The Defiant Dragonscale" 375041 has its template and its client path (TaxiPath 8658, Orgrimmar tower
--   to the Waking Shores); the transports row makes it sail.
-- * The portal beside the zeppelin casts the client's 464117 "Portal to Dragon Isles" (teleport, credit 184805
--   "Take the portal or the zeppelin"), as object 466766 does with 464137 in Stormwind. No capture has the Horde object:
--   its entry and place are chosen, its look is 466766's. Horde only.
-- * 464117 arrives beside Naleidea Rivergleam 184841, who takes the quest.
-- * An areatrigger around her casts 372176 on a player with 65444 in the log: the client's credits of the whole crossing
--   (184805, 189263, 184806, 190703, 189256), the twin of 383051 for 67700. It serves portal and zeppelin alike.

DELETE FROM `transports` WHERE `entry`=375041;
INSERT INTO `transports` (`guid`, `entry`, `name`) VALUES
(37, 375041, 'Orgrimmar and Waking Shores ("The Defiant Dragonscale")');

DELETE FROM `gameobject_template` WHERE `entry`=99876241;
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `size`, `Data0`, `Data1`, `Data6`, `Data7`) VALUES
(99876241, 22, 77931, 'Portal to the Dragon Isles', 0.5, 464117, -1, 128099, 1);

DELETE FROM `gameobject` WHERE `guid`=99876241;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99876241, 99876241, 1, 14, 1363.12, -4911.34, 61.75, 0, 0, 1, 120, 255, 1);

DELETE FROM `spell_target_position` WHERE `ID`=464117;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`) VALUES
(464117, 0, 0, 2444, 3902.6, -1780.6, 3.82, 0.758);

DELETE FROM `areatrigger_template` WHERE `IsCustom`=1 AND `Id`=99876152;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`) VALUES
(99876152, 1, 1);

DELETE FROM `areatrigger_create_properties` WHERE `IsCustom`=1 AND `Id`=99876152;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Speed`, `ShapeData0`, `ShapeData1`) VALUES
(99876152, 1, 99876152, 1, 0, 10, 10);

DELETE FROM `areatrigger` WHERE `SpawnId`=99876152;
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `Comment`) VALUES
(99876152, 99876152, 1, 2444, 3905.65, -1777.84, 3.85, 0, 'Naleidea Rivergleam - quest 65444 arrival (cast 372176)');

DELETE FROM `areatrigger_template_actions` WHERE `AreaTriggerId`=99876152;
INSERT INTO `areatrigger_template_actions` (`AreaTriggerId`, `IsCustom`, `ActionType`, `ActionParam`) VALUES
(99876152, 1, 0, 372176);

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`) IN ((17, 0, 464117), (28, 99876152, 1), (32, 8, 99876241));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(17, 0, 464117, 0, 0, 6, 0, 67, 0, 0, '', 'Portal to Dragon Isles (Orgrimmar) - Horde only'),
(28, 99876152, 1, 0, 0, 47, 0, 65444, 8, 0, '', 'Naleidea areatrigger - quest 65444 in progress'),
(32, 8, 99876241, 0, 0, 6, 0, 67, 0, 0, '', 'Portal to the Dragon Isles (Orgrimmar) - visible to Horde only');
