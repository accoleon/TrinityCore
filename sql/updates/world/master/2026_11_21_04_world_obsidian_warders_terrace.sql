-- Quest 72240 "The Obsidian Warders": move Dervishian 198401 and four Dracthyr Evokers 198393
-- from Lion's Rest (unreachable by walking) to the Stormwind Harbor cannon terrace.
UPDATE `creature` SET `map`=0,`zoneId`=1519,`areaId`=4411,`position_x`=-8475.3,`position_y`=1040.4,`position_z`=59.8 WHERE `guid`=9000035;
UPDATE `creature` SET `zoneId`=1519,`areaId`=4411,`position_x`=-8480.1136,`position_y`=1038.4591,`position_z`=59.8 WHERE `guid`=9000031;
UPDATE `creature` SET `zoneId`=1519,`areaId`=4411,`position_x`=-8475.4437,`position_y`=1032.7976,`position_z`=59.8 WHERE `guid`=9000032;
UPDATE `creature` SET `zoneId`=1519,`areaId`=4411,`position_x`=-8481.4252,`position_y`=1034.7421,`position_z`=59.8 WHERE `guid`=9000033;
UPDATE `creature` SET `zoneId`=1519,`areaId`=4411,`position_x`=-8472.5843,`position_y`=1035.5094,`position_z`=59.8 WHERE `guid`=9000034;
