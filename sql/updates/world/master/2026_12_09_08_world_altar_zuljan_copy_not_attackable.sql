-- Zul'jan 259447 is a second Zul'jan spawned 2.6 yd from the encounter's Zul'jan 257911 at The Coiled Altar
-- (map 3004). It has no script and takes no part in DungeonEncounter 3429: retail Warcraft Logs fights of the
-- encounter list no damage to it. The LoreWalker faction 14 made it hostile, so a raid that pulls the boss also
-- attacks and kills this copy (7.4 M health at raid finder 25). It goes back to the friendly faction and cannot be
-- attacked or selected (UNIT_FLAG_NON_ATTACKABLE 0x2, UNIT_FLAG_UNINTERACTIBLE 0x2000000).
UPDATE `creature_template` SET `faction` = 35, `unit_flags` = `unit_flags` | 0x2 | 0x2000000 WHERE `entry` = 259447;
