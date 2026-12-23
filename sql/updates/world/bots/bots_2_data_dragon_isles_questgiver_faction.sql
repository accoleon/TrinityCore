-- Sabellian 190740 and the Dragonflight quest givers on map 2444 whose reputation-based faction template
-- (3270-3301) is not friendly to a player; the reference data uses faction 35 (friendly to all).

UPDATE `creature_template` SET `faction`=35, `npcflag`=2 WHERE `entry`=187251;
UPDATE `creature_template` SET `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry` IN (189066, 190740);
UPDATE `creature_template` SET `faction`=35 WHERE `entry`=194613;
