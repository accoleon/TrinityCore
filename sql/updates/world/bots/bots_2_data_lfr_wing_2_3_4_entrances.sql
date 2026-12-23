-- Raid finder wings 2-4 of The Venomous Abyss start where retail raid finder players zone in: wings 2 and 3 at the
-- west end of the Pit of Fangs, wing 4 at the east end of the route before the Coiled Altar. Idempotent UPDATEs.

DELETE FROM `lfg_dungeon_template` WHERE `dungeonId` IN (3317, 3318, 3319);
INSERT INTO `lfg_dungeon_template` (`dungeonId`, `name`, `position_x`, `position_y`, `position_z`) VALUES
(3317, 'The Essence of Venom', 470.23, 0.12, 510.41),
(3318, 'The Serpent Warren', 470.23, 0.12, 510.41),
(3319, 'The Tomb of Ula\'tek', 802.07, 0.05, 476.85);
