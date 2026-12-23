-- Void Elf (race 29) Demon Hunter (class 12): copy of the Night Elf Demon Hunter create info.
-- Demonhunter - Start Quest Invis (mask 520 = Night Elf | Blood Elf): add Void Elf (1 << 28).

DELETE FROM `playercreateinfo` WHERE `race`=29 AND `class`=12;
INSERT INTO `playercreateinfo` (`race`, `class`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `intro_movie_id`) VALUES
(29, 12, 1481, 1180.64, 3284.96, 70.3484, 4.76134, 469);

DELETE FROM `playercreateinfo_action` WHERE `race`=29 AND `class`=12 AND `button` IN (0, 1, 2, 9, 10, 11);
INSERT INTO `playercreateinfo_action` (`race`, `class`, `button`, `action`) VALUES
(29, 12, 0, 344865),
(29, 12, 1, 344859),
(29, 12, 2, 344862),
(29, 12, 9, 58984),
(29, 12, 10, 188501),
(29, 12, 11, 200175);

DELETE FROM `playercreateinfo_cast_spell` WHERE `raceMask`=268435456 AND `classMask`=2048 AND `createMode`=0 AND `spell`=196030;
INSERT INTO `playercreateinfo_cast_spell` (`raceMask`, `classMask`, `createMode`, `spell`, `note`) VALUES
(268435456, 2048, 0, 196030, 'Void Elf - Demonhunter - Start Quest Invis');
