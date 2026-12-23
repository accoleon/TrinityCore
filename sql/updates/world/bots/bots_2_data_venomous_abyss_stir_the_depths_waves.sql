-- The Twin Fangs (DungeonEncounter 3421): Stir the Depths' waves of venom, areatrigger 42316 (created by 1289521, SPELL_EFFECT_CREATE_AREATRIGGER
-- 179, EffectMiscValue 42316). No sniff: a sphere of 4 yd, the venom mound the raid finder video shows rolling across the platform. A player
-- inside takes 1292807 (damage every second, removed on leaving); at_venomous_abyss_ground adds one Eternal Venom stack per entry and
-- removes the wave when the encounter stops. The boss script moves each wave (InitSplines) from the venom hole outward.

DELETE FROM `areatrigger_create_properties` WHERE `Id`=42316;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Speed`, `ShapeData0`, `ShapeData1`, `ScriptName`) VALUES
(42316, 0, 42316, 0, 5.5, 4, 4, 'at_venomous_abyss_ground');

DELETE FROM `areatrigger_template` WHERE `Id`=42316;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(42316, 0);

DELETE FROM `areatrigger_template_actions` WHERE `AreaTriggerId`=42316;
INSERT INTO `areatrigger_template_actions` (`AreaTriggerId`, `IsCustom`, `ActionType`, `ActionParam`, `TargetType`) VALUES
(42316, 0, 0, 1292807, 2);
