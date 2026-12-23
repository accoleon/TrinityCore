-- The first waterfall credit areatrigger of the Water Safety quest carries a negated Y; its seven siblings are at
-- positive Y, as is the guide's point for it.

DELETE FROM `areatrigger` WHERE `SpawnId`=99451033;
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `ScriptName`, `Comment`) VALUES
(99451033, 99451033, 1, 2444, -2662, 3382, 438, 0, 1, 'SmartAreaTriggerAI', 'credit 33/191137 (LoreWalker 9107282)');
