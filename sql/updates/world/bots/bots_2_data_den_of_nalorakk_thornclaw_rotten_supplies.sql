-- Den of Nalorakk (map 2825): Thornclaw Gatherer 241813 Rotten Supplies (Mythic+ reference Rq8vjW6TXLaMwYPA#1).
-- Each Gatherer hits one random player with Rotten Supplies 1297699 (Nature damage) about 7-13 s after the pull, then every
-- 17-18.2 s (the reference's packs of 6 and 4 Gatherers: one hit per Gatherer per 17.0-18.2 s cycle, first cycle 7.9-9.4 s
-- after the pack's first event). The hit leaves Rotten Ground 1297700 (areatrigger 43133, 20 s) at the player; the players
-- inside it have Rotten Ground 1297701 (periodic Nature, 1 s), removed when they leave (the template's CAST action).
-- Action 0 = AREATRIGGER_ACTION_CAST, target 2 = AREATRIGGER_ACTION_USER_ENEMY.
-- A 4 yd sphere: the client data carries no shape for it.

DELETE FROM `areatrigger_template` WHERE `Id`=43133;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(43133, 0);

DELETE FROM `areatrigger_template_actions` WHERE `AreaTriggerId`=43133;
INSERT INTO `areatrigger_template_actions` (`AreaTriggerId`, `IsCustom`, `ActionType`, `ActionParam`, `TargetType`) VALUES
(43133, 0, 0, 1297701, 2);

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=241813;
