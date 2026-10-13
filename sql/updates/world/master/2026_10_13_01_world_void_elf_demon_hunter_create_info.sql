-- Void Elf (race 29) Demon Hunter (class 12): copy of the Night Elf Demon Hunter create info.
DELETE FROM `playercreateinfo` WHERE `race` = 29 AND `class` = 12;
INSERT INTO `playercreateinfo` (`race`,`class`,`map`,`position_x`,`position_y`,`position_z`,`orientation`,`npe_map`,`npe_position_x`,`npe_position_y`,`npe_position_z`,`npe_orientation`,`npe_transport_guid`,`intro_movie_id`,`intro_scene_id`,`npe_intro_scene_id`)
SELECT 29,`class`,`map`,`position_x`,`position_y`,`position_z`,`orientation`,`npe_map`,`npe_position_x`,`npe_position_y`,`npe_position_z`,`npe_orientation`,`npe_transport_guid`,`intro_movie_id`,`intro_scene_id`,`npe_intro_scene_id`
FROM `playercreateinfo` WHERE `race` = 4 AND `class` = 12;

DELETE FROM `playercreateinfo_action` WHERE `race` = 29 AND `class` = 12;
INSERT INTO `playercreateinfo_action` (`race`,`class`,`button`,`action`,`type`)
SELECT 29,`class`,`button`,`action`,`type` FROM `playercreateinfo_action` WHERE `race` = 4 AND `class` = 12;

DELETE FROM `playercreateinfo_item` WHERE `race` = 29 AND `class` = 12;
INSERT INTO `playercreateinfo_item` (`race`,`class`,`itemid`,`amount`)
SELECT 29,`class`,`itemid`,`amount` FROM `playercreateinfo_item` WHERE `race` = 4 AND `class` = 12;

-- Demonhunter - Start Quest Invis (mask 520 = Night Elf | Blood Elf): add Void Elf (1 << 28).
DELETE FROM `playercreateinfo_cast_spell` WHERE `raceMask` = 268435456 AND `classMask` = 2048 AND `createMode` = 0 AND `spell` = 196030;
INSERT INTO `playercreateinfo_cast_spell` (`raceMask`,`classMask`,`createMode`,`spell`,`note`) VALUES
(268435456, 2048, 0, 196030, 'Void Elf - Demonhunter - Start Quest Invis');
