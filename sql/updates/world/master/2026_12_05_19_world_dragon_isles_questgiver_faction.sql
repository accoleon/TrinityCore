-- Sabellian 190740 and the Dragonflight quest givers on map 2444 whose reputation-based faction template
-- (3270-3301) is not friendly to a player; the reference data uses faction 35 (friendly to all).
UPDATE `creature_template` SET `faction` = 35, `npcflag` = 3 WHERE `entry` = 190740;
UPDATE `creature_template` SET `faction` = 35 WHERE `entry` IN (181217, 184595, 185882, 186157, 186179, 186181, 186186, 186386, 186446, 186448, 186480, 186554, 186568, 187136, 187156, 187198, 187251, 187674, 188601, 189066, 189952, 191283, 191485, 192387, 192724, 192760, 193877, 194323, 194613, 194927);
