-- Elder Poa (186448) ends the turn-in quest 70940 but has no quest-giver npcflag, so the core refuses every interaction with it.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 2 WHERE `entry` = 186448;
