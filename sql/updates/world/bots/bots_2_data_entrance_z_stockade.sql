-- The replacement point is the near spawn of creature 53488 (Summon Enabler Stalker) at
-- (66.8395, 0.820416, -22.9799): 10.16 yd from the old row, the nearest same-map spawn, on the
-- floor the corridor's own creatures stand on (46417 at z -25.523, 46406 at z -25.523, 46408/46405
-- at z -26.44 - all of them tile 31,31, the real 82 988-byte mmap).

UPDATE `world_safe_locs` SET `LocX`=66.8395, `LocY`=0.820416, `LocZ`=-22.9799, `Comment`='Stormwind Jail Entrance Target - creature 53488\'s floor, 10.2 yd inside; the old (56.6821, 0.62376, -19.2691) is the point item 241 measured the pack probes failing from' WHERE `ID`=3599;
