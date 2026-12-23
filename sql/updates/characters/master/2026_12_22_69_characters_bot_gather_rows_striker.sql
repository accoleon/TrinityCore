-- What a Keen-Eyed Striker does to the members beside the tank and what of a pack's damage reaches them beside a Holy Paladin and a Restoration
-- Shaman, pooled by seconds of fighting over recorded keys and the logs. The rows a party learned from the old values, and from fights with a
-- boss, go.
UPDATE `bot_gather_incoming` SET `other_dps` = 55000 WHERE `entry` IN (241816, 245752) AND `key_level` = 24 AND `source` <> 'learned';
DELETE FROM `bot_gather_incoming` WHERE `source` = 'learned' AND `entry` IN (241816, 245752);
DELETE FROM `bot_gather_healer` WHERE `source` = 'learned';
UPDATE `bot_gather_healer` SET `others_reach` = 0.65 WHERE `spec` = 65 AND `key_level` = 24;
UPDATE `bot_gather_healer` SET `others_reach` = 0.73 WHERE `spec` = 264 AND `key_level` = 24;
