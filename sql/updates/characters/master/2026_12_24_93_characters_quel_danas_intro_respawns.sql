-- The Isle of Quel'Danas of the Midnight introduction: a respawn time saved under the old, longer timers is dropped.
DELETE FROM `respawn` WHERE `mapId` = 2858;
