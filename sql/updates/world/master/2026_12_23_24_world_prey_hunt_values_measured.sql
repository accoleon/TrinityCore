-- Prey hunts: progress amounts (of 100) measured from the crystal's state after every "+Hunt Progress" of 28
-- retail hunts; the middle of the range that fits is taken. RareKill, Treasure, AmbushLost, AmbushChance, TrapDamage
-- and DisarmedTrapChance are not decided by them and stay as they are. Hard and Nightmare hunts on video have as many events, and
-- the same amounts agree with their crystal's states as well.
UPDATE `prey_hunt_value` SET
  `MaxProgress`=100,
  `WorldQuest`=18,         -- 10 to 25
  `CoalescingAnguish`=7,   -- 1 to 14
  `TrapDisarmed`=5,        -- 4 to 6
  `RemnantOfAnguish`=5,    -- 2 to 7
  `AmbushSurvived`=10,     -- 6 to 14
  `Riposte`=5,             -- 1 to 8
  `TrapAmbushChance`=25,   -- 11 of 46 traps
  `ObjectInterval`=8,      -- the median gap between two progress events is 11 s, the way to the next one included
  `ObjectMinDistance`=40,  -- way to the next trap: quartiles 54, 92 and 172 yd
  `ObjectMaxDistance`=130,
  `RemnantCurrency`=8      -- 104 pickups, median 8, 5 to 10 for eight in ten
WHERE `Difficulty` IN (1,2,3);
