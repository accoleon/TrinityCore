-- Definitely Eternal Slumber (66656): Dihar the Unyielding's death credits Dihar's Spirit Released (192301), as the
-- deaths of Zaphil (192223 -> 192303), Ganmat (192226 -> 192302) and Cathan (192348 -> 192304) credit theirs; the
-- Totem of Respite's spell 377229 is a script-less dummy, so no other path in this world gives the credit.

UPDATE `creature_template` SET `KillCredit1`=192301, `faction`=14, `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=192225;
