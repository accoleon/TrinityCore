-- Blessed Hammer (204019) effect 0 creates areatrigger createproperties 6006, which did not exist.
-- Geometry is an ESTIMATE (no sniff): orbit around the cast position, radius 2 -> 10 yd over 5 s, sphere radius 2.

DELETE FROM `areatrigger_template` WHERE `Id`=36800;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(36800, 1);
