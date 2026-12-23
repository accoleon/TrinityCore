-- Portal to Astalor's Sanctum (gameobject 630870), opened after the kill of a Prey target: its spell 1283730 lands in the middle of the
-- floor before the Hunt Table. The facing is the spell's own (4.68, the table ahead). Position: an estimate, the centre of the round
-- medallion on which the hunter arrives in retail videos, found by standing a character on it; the height is the server's floor.
DELETE FROM `spell_target_position` WHERE `ID` = 1283730;
INSERT INTO `spell_target_position` (`ID`,`EffectIndex`,`OrderIndex`,`MapID`,`PositionX`,`PositionY`,`PositionZ`,`VerifiedBuild`) VALUES
(1283730,0,0,0,8550.8,-4910.8,25.35,0);
