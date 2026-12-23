-- The quest giver stands at the point the quest is offered, on the floor there, facing the giver beside it.

DELETE FROM `creature` WHERE `guid`=99482494;
INSERT INTO `creature` (`guid`, `id`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99482494, 242143, 1, 5785.07, -4347.95, 92.23, 0.8453, 300);
