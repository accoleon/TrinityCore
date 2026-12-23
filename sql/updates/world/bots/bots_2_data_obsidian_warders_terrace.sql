-- Quest 72240 "The Obsidian Warders": move Dervishian 198401 and four Dracthyr Evokers 198393
-- from Lion's Rest (unreachable by walking) to the Stormwind Harbor cannon terrace.

UPDATE `creature` SET `areaId`=4411, `position_x`=-8480.113, `position_y`=1038.4591, `position_z`=59.8 WHERE `guid`=9000031;
UPDATE `creature` SET `areaId`=4411, `position_x`=-8475.443, `position_y`=1032.7976, `position_z`=59.8 WHERE `guid`=9000032;
UPDATE `creature` SET `areaId`=4411, `position_x`=-8481.425, `position_y`=1034.7421, `position_z`=59.8 WHERE `guid`=9000033;
UPDATE `creature` SET `areaId`=4411, `position_x`=-8472.584, `position_y`=1035.5094, `position_z`=59.8 WHERE `guid`=9000034;
UPDATE `creature` SET `areaId`=4411, `position_x`=-8475.3, `position_y`=1040.4, `position_z`=59.8 WHERE `guid`=9000035;
