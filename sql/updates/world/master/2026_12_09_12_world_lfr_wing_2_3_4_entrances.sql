-- Raid finder wings 2-4 of The Venomous Abyss start where retail raid finder players zone in: wings 2 and 3 at the
-- west end of the Pit of Fangs, wing 4 at the east end of the route before the Coiled Altar. Idempotent UPDATEs.
UPDATE `lfg_dungeon_template` SET `position_x` = 470.23, `position_y` = 0.12, `position_z` = 510.41, `orientation` = 0.0
WHERE `dungeonId` IN (3317, 3318);
UPDATE `lfg_dungeon_template` SET `position_x` = 802.07, `position_y` = 0.05, `position_z` = 476.85, `orientation` = 0.0
WHERE `dungeonId` = 3319;
