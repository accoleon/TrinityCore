-- Quest 65794, the Ruby Oathstone: Alexstrasza's option 55380 (in the file that owns her menu 91428) starts scene 2949
-- with 376023; when the scene is over the player casts 376021 End RTC, which credits 185906 and moves the player to the
-- turn-in. 376021 has no destination in the client data: it is set beside Alexstrasza 193377, who stands and takes the turn-in
-- where a capture has her. The oathstone 382345 stands where the capture has it.

DELETE FROM `creature` WHERE `guid`=99876010;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99876010, 193377, 2444, 13644, 1724.889, -257.2778, 338.212, 0.36, 120);

UPDATE `creature_template` SET `npcflag`=2 WHERE `entry`=193377;

DELETE FROM `gameobject` WHERE `guid`=99876240;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99876240, 382345, 2444, 13644, 1477.658, -331.4323, 329.5731, 0.87266, 0, 0, 0.4226179, 0.9063079, 120, 255, 1);

DELETE FROM `spell_target_position` WHERE `ID`=376021 AND `EffectIndex`=1;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`) VALUES
(376021, 1, 0, 2444, 1728.6, -255.9, 338.3, 3.5);

UPDATE `scene_template` SET `ScriptName`='SmartScene' WHERE `SceneId`=2949;

DELETE FROM `smart_scripts` WHERE `source_type`=10 AND `entryorguid`=2949;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `target_param1`, `comment`) VALUES
(2949, 10, 0, 0, 81, 0, 0, 85, 376021, 2, 0, 7, 0, 'Ruby Oathstone scene - On complete - the player casts End RTC 376021 (credit 185906)'),
(2949, 10, 2, 0, 81, 0, 0, 33, 185906, 0, 0, 7, 0, 'Ruby Oathstone scene - On complete - credit 185906 (the same credit as End RTC 376021)'),
(2949, 10, 1, 0, 81, 0, 0, 28, 376023, 0, 0, 7, 0, 'Ruby Oathstone scene - On complete - remove the scene aura');
