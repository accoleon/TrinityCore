-- Prey hunts: progress amounts (of 100) measured from the crystal's state after every "+Hunt Progress" of 28
-- retail hunts; the middle of the range that fits is taken. RareKill, Treasure, AmbushLost, AmbushChance, TrapDamage
-- and DisarmedTrapChance are not decided by them and stay as they are. Hard and Nightmare hunts on video have as many events, and
-- the same amounts agree with their crystal's states as well.
-- 10 to 25
-- 1 to 14
-- 4 to 6
-- 2 to 7
-- 6 to 14
-- 1 to 8
-- 11 of 46 traps
-- the median gap between two progress events is 11 s, the way to the next one included
-- way to the next trap: quartiles 54, 92 and 172 yd
-- 104 pickups, median 8, 5 to 10 for eight in ten

DELETE FROM `prey_hunt_value` WHERE `Difficulty` IN (1, 2, 3);
INSERT INTO `prey_hunt_value` (`Difficulty`, `MaxProgress`, `RareKill`, `Treasure`, `WorldQuest`, `CoalescingAnguish`, `TrapDisarmed`, `RemnantOfAnguish`, `AmbushSurvived`, `Riposte`, `AmbushLost`, `AmbushChance`, `TrapAmbushChance`, `TrapDamage`, `DisarmedTrapChance`, `ObjectCount`, `ObjectInterval`, `ObjectMinDistance`, `ObjectMaxDistance`, `RemnantCurrency`) VALUES
(1, 100, 20, 15, 18, 7, 5, 5, 10, 5, 10, 4, 25, 10, 50, 3, 8, 40, 130, 8),
(2, 100, 20, 15, 18, 7, 5, 5, 10, 5, 10, 4, 25, 10, 50, 3, 8, 40, 130, 8),
(3, 100, 20, 15, 18, 7, 5, 5, 10, 5, 10, 4, 25, 10, 50, 3, 8, 40, 130, 8);
