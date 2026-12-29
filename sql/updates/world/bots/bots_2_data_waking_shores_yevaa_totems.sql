-- The Waking Shores: the Draenei totems at the feet of Earthcaller Yevaa (187609), who ends 66003, 66368 and 66369. Their templates carry
-- a faction that attacks every player; the totems stand in the camp of a friendly shaman and nowhere else, and take the shaman's faction.
UPDATE `creature_template` SET `faction`=35 WHERE `entry` IN (45348, 45352, 45354);
