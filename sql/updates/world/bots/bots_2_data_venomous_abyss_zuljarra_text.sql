-- Zul'jarra (259319) speaks at the wing gates of The Venomous Abyss: the instance script sends group 0 on the first
-- arrival, 1 when Entombed Sentinels and Vashnik are down, 2 then 3 when the four wing bosses are down.

DELETE FROM `creature_text` WHERE `CreatureID`=259319;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Probability`, `BroadcastTextId`, `comment`) VALUES
(259319, 0, 0, 'Ula\'tek\'s venom blocks our path. We\'ll have to find another way ahead.', 12, 100, 312348, 'Zul\'jarra - first arrival'),
(259319, 1, 0, 'De serpent\'s eye is no longer glowin\'! Whatever you did, do it again!', 12, 100, 312359, 'Zul\'jarra - Entombed Sentinels and Vashnik defeated'),
(259319, 2, 0, 'De venom has stopped. De path to Ula\'tek is open!', 12, 100, 312360, 'Zul\'jarra - four wing bosses defeated'),
(259319, 3, 0, 'Wait... the venom stopped but the door is still closed.', 12, 100, 312361, 'Zul\'jarra - four wing bosses defeated, second line');
