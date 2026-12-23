-- The Great Vault raid and world rows of Midnight Season 2 (DisplaySeason 37).
-- WeeklyRewardChestThreshold.db2: raid (Type 3) 62, 107, 108 at 2, 4 and 6 boss kills; world (Type 6) 137, 138, 139 at
-- 2, 4 and 8 activities; Concession (Type 5, Threshold 0, SlotIndex 0) 33, the alternative the vault offers beside the
-- slot items.
-- The raids whose boss kills count toward the raid row of a season. The client data has no link from a raid to a season.
-- The WeeklyRewardChestActivityTier of each world row source in a season (Source 1 delve, 2 Prey Normal, 3 Prey Hard,
-- 4 Prey Nightmare); the activity level is the delve tier or the Prey hunt's MythicPlusSeasonRewardLevels level.
-- Season 2 (MythicPlusSeasonRewardLevels season 120): tier 249 has levels 1-8 at 279-305, the delve tiers 1-8; tiers
-- 250, 251 and 252 have one level each (1, 5, 8 -> 279, 292, 305), the three Prey difficulties.
-- The Great Vault (gameobject 549189) and Vaultkeeper Elysa (creature 239670) in the Silvermoon City bank (map 0), at
-- the guide's map points of UiMap 2393 (UiMapAssignment 68573: world_x = R2X - y%/100*(R2X-R1X), world_y = R2Y -
-- x%/100*(R2Y-R1Y)): the vault at 50.23, 64.99 -> 8557.06, -4745.00, Elysa at 50.39, 64.91 -> 8558.56, -4749.49; z is
-- the floor a character lands on there (88.46 and 89.81). Elysa faces the vault.
-- Quest 94474 "The Great Vault": Vaultkeeper Elysa starts and ends it.

DELETE FROM `creature` WHERE `guid`=8001371;
INSERT INTO `creature` (`guid`, `id`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `orientation`) VALUES
(8001371, 239670, 15969, 16079, 8558.56, -4749.49, 89.81, 1.89);

DELETE FROM `creature_questender` WHERE `id`=239670;
INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(239670, 94474);

DELETE FROM `creature_queststarter` WHERE `id`=239670;
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(239670, 94474);

UPDATE `creature_template` SET `faction`=35, `npcflag`=2 WHERE `entry`=239670;

DELETE FROM `gameobject` WHERE `guid`=8001371;
INSERT INTO `gameobject` (`guid`, `id`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(8001371, 549189, 15969, 16079, 8557.06, -4745, 88.46, 5.03, -0.5864, 0.81, 120, 255, 1);

DELETE FROM `weekly_reward_season_activity_tier` WHERE `DisplaySeasonID`=37;
INSERT INTO `weekly_reward_season_activity_tier` (`DisplaySeasonID`, `Source`, `ActivityTierID`, `Comment`) VALUES
(37, 1, 249, 'Delves: tiers 1-8 at 279-305, tiers 9-11 at the tier 8 level'),
(37, 2, 250, 'Prey Normal: 279'),
(37, 3, 251, 'Prey Hard: 292'),
(37, 4, 252, 'Prey Nightmare: 305');

DELETE FROM `weekly_reward_season_raid` WHERE `DisplaySeasonID`=37;
INSERT INTO `weekly_reward_season_raid` (`DisplaySeasonID`, `MapID`, `Comment`) VALUES
(37, 3004, 'The Venomous Abyss (JournalInstance 1320)');

DELETE FROM `weekly_reward_season_threshold` WHERE `DisplaySeasonID`=37 AND `ThresholdID` IN (33, 62, 107, 108, 137, 138, 139);
INSERT INTO `weekly_reward_season_threshold` (`DisplaySeasonID`, `ThresholdID`, `Comment`) VALUES
(37, 33, 'Midnight Season 2 Concession: the alternative to the slot items'),
(37, 62, 'Midnight Season 2 raid: 2 bosses'),
(37, 107, 'Midnight Season 2 raid: 4 bosses'),
(37, 108, 'Midnight Season 2 raid: 6 bosses'),
(37, 137, 'Midnight Season 2 world: 2 activities'),
(37, 138, 'Midnight Season 2 world: 4 activities'),
(37, 139, 'Midnight Season 2 world: 8 activities');
