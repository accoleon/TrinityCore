-- The gather capacity lane's spike (BotGatherCapacity, `other_spike`: the most health one member other than the tank loses to
-- the entry within 5 seconds) for creatures of Enduring Winter and the Heart of Rage at +24. Without one the lane counts 10
-- seconds of `other_dps`. Seeds: the mean over the fights with the entry in five logged runs of +21 to +25, the worst member of
-- each fight, scaled by 10% a keystone level. A value the server learned stays.
UPDATE `bot_gather_incoming` SET `other_spike` = 1012000 WHERE `entry` = 245146 AND `key_level` = 24 AND `other_spike` = 0; -- Grizzled Warbringer, 6 fights
UPDATE `bot_gather_incoming` SET `other_spike` = 808000 WHERE `entry` = 250478 AND `key_level` = 24 AND `other_spike` = 0; -- The Winter Squall, 5 fights
UPDATE `bot_gather_incoming` SET `other_spike` = 745000 WHERE `entry` = 241869 AND `key_level` = 24 AND `other_spike` = 0; -- Avatar of Determination, 10 fights
UPDATE `bot_gather_incoming` SET `other_spike` = 635000 WHERE `entry` = 241876 AND `key_level` = 24 AND `other_spike` = 0; -- Glacial Revenant, 11 fights
UPDATE `bot_gather_incoming` SET `other_spike` = 530000 WHERE `entry` = 241911 AND `key_level` = 24 AND `other_spike` = 0; -- Terra Rumbler, 10 fights
UPDATE `bot_gather_incoming` SET `other_spike` = 242000 WHERE `entry` = 245139 AND `key_level` = 24 AND `other_spike` = 0; -- Stormbound Mystic, 10 fights
UPDATE `bot_gather_incoming` SET `other_spike` = 65000 WHERE `entry` = 241874 AND `key_level` = 24 AND `other_spike` = 0; -- Frostfang, 17 fights
