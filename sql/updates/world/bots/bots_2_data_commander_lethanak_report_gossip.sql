-- The Primary Threat (66116), The Waking Shores: "Report to Commander Lethanak" and the gossip-hello credits of the zone.
-- Commander Lethanak 187119 credits objective 427111 from a SmartAI gossip-hello row, but his template carries npcflag 2
-- (questgiver only), so the client's gossip hello is refused and the row never fires. His only spawn stands at the
-- Flashfrost Enclave (1117,373), not at the report point on the icy ground where the guide and the quest end him.
-- The LoreWalker TDB gives him npcflag 3 and a spawn at the report point (1335.89,-85.79,136.80); this sets the gossip
-- bit and adds that spawn, always visible (the LoreWalker phase 20358 conditions show him only once 66116 is already
-- complete, which would hide him for the report itself).
-- The same gossip bit goes on every Waking Shores creature with a gossip-hello SmartAI credit whose LoreWalker
-- template carries it (a LoreWalker spawn in zone 13644, or the credit is an objective of a Waking Shores quest):
-- 184452 Warlord Breka Grimaxe (npcflag 2, LoreWalker 3)
-- 185627 Ingot (npcflag 2, LoreWalker 3)
-- 185628 Ayasanth (npcflag 0, LoreWalker 3)
-- 185894 Sabellian (npcflag 2, LoreWalker 3)
-- 186410 Ecologist Iskha (npcflag 2, LoreWalker 3)
-- 186428 Ecologist Tharu (npcflag 2, LoreWalker 3)
-- 186493 Forgemaster Bazentus (npcflag 2, LoreWalker 3)
-- 186869 Naleidea Rivergleam (npcflag 2, LoreWalker 3)
-- 187045 Wrathion (npcflag 0, LoreWalker 3)
-- 187119 Commander Lethanak (npcflag 2, LoreWalker 3)
-- 187130 Amella (npcflag 2, LoreWalker 3)
-- 187254 Archivist Spearblossom (npcflag 0, LoreWalker 3)
-- 187257 Aster Cloudgaze (npcflag 2, LoreWalker 3)
-- 187276 Toddy Whiskers (npcflag 2, LoreWalker 3)
-- 187323 Tutaqan (npcflag 2, LoreWalker 3)
-- 187403 Sil'nori Crestshade (npcflag 128, LoreWalker 65667)
-- 187439 Bubbled Duckling (npcflag 2, LoreWalker 3)
-- 187462 Distressed Riverbeast Calf (npcflag 0, LoreWalker 3)
-- 187466 Archivist Edress (npcflag 0, LoreWalker 3)
-- 187467 Distressed Riverbeast (npcflag 0, LoreWalker 3)
-- 187468 Helpless Waterfowl (npcflag 0, LoreWalker 3)
-- 187609 Earthcaller Yevaa (npcflag 2, LoreWalker 3)
-- 187620 Disgruntled Riverbeast Matriarch (npcflag 0, LoreWalker 3)
-- 187705 Cataloger Wulferd (npcflag 2, LoreWalker 3)
-- 187707 Cataloger Coralie (npcflag 2, LoreWalker 3)
-- 187882 Soggymaw Gorloc Corpse (npcflag 16777216, LoreWalker 3)
-- 187883 Windyfin Gorloc Corpse (npcflag 16777216, LoreWalker 3)
-- 188053 Acadia Chistlestone (npcflag 2, LoreWalker 3)
-- 188234 Earthen Ward (npcflag 0, LoreWalker 3)
-- 188265 Rae'ana (npcflag 128, LoreWalker 131)
-- 188283 Elder Unujaak (npcflag 2, LoreWalker 3)
-- 188285 Crafter Kuliqa (npcflag 2, LoreWalker 3)
-- 188735 Elementalist Taiyang (npcflag 2, LoreWalker 3)
-- 189066 Thaelin Darkanvil (npcflag 2, LoreWalker 3)
-- 189069 Innovative Smith (npcflag 0, LoreWalker 3)
-- 189089 Beleaguered Explorer (npcflag 0, LoreWalker 3)
-- 189226 Cataloger Jakes (npcflag 130, LoreWalker 131)
-- 190124 Emerald Egg (npcflag 0, LoreWalker 3)
-- 190127 Ruby Egg (npcflag 0, LoreWalker 3)
-- 190131 Bronze Egg (npcflag 0, LoreWalker 3)
-- 190149 Azure Egg (npcflag 0, LoreWalker 3)
-- 190155 Caretaker Azkra (npcflag 2, LoreWalker 3)
-- 190352 Elementalist Taiyang (npcflag 2, LoreWalker 3)
-- 190423 Scout Francisco (npcflag 0, LoreWalker 3)
-- 190533 Adazius (npcflag 2, LoreWalker 3)
-- 190543 Bothersome Bee (npcflag 0, LoreWalker 3)
-- 190839 Glensera (npcflag 0, LoreWalker 3)
-- 190981 Bullied Frog (npcflag 0, LoreWalker 3)
-- 191012 Akora (npcflag 2, LoreWalker 3)
-- 191025 Lifecaller Tzadrak (npcflag 2, LoreWalker 65539)
-- 191027 Lasztak (npcflag 2, LoreWalker 3)
-- 191174 Vaeros (npcflag 2, LoreWalker 3)
-- 191176 Dazakros (npcflag 2, LoreWalker 3)
-- 191338 Injured Hornstrider (npcflag 0, LoreWalker 3)
-- 191489 Croaking Frog Carrier (npcflag 0, LoreWalker 3)
-- 191698 Hauler Bennet (npcflag 2, LoreWalker 3)
-- 192298 Tyrgon (npcflag 2, LoreWalker 3)
-- 192498 Haephesta (npcflag 2, LoreWalker 3)
-- 192539 Miguel Bright (npcflag 2, LoreWalker 3)
-- 192674 Mahra Treebender (npcflag 2, LoreWalker 3)
-- 193304 Ru'kroszk (npcflag 2, LoreWalker 3)
-- 193364 Lithragosa (npcflag 0, LoreWalker 3)
-- 193456 Archivist Edress (npcflag 0, LoreWalker 3)
-- 193500 Iyali (npcflag 2, LoreWalker 3)
-- 193547 Injured Proto-Whelpling (npcflag 0, LoreWalker 3)
-- 193712 Surveyor's Disc (npcflag 0, LoreWalker 3)
-- 193740 Cataloger Wulferd (npcflag 2, LoreWalker 3)
-- 193789 Sleeping Whelp (npcflag 0, LoreWalker 3)
-- 193954 Dervishian (npcflag 2, LoreWalker 3)

DELETE FROM `creature` WHERE `guid`=99466520;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`) VALUES
(99466520, 187119, 2444, 13644, 13944, 1, 1335.89, -85.7882, 136.795, 2.40794);

UPDATE `creature_template` SET `faction`=3270, `npcflag`=3, `AIName`='SmartAI' WHERE `entry` IN (184452, 186869, 187257, 187276, 187705, 187707, 188053, 191698, 192298, 193740);
UPDATE `creature_template` SET `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry` IN (185627, 185894, 186493, 187130, 187609, 190352, 193500, 193954, 196319);
UPDATE `creature_template` SET `faction`=3276, `npcflag`=3, `AIName`='SmartAI' WHERE `entry` IN (186410, 186428, 187119, 190155, 190533, 191012, 191025, 191027, 191174, 191176, 193304, 193955, 196827);
UPDATE `creature_template` SET `faction`=3270, `npcflag`=1, `AIName`='SmartAI' WHERE `entry` IN (187254, 189069, 189089);
UPDATE `creature_template` SET `faction`=1971, `npcflag`=3, `AIName`='SmartAI' WHERE `entry` IN (187323, 188283, 188285);
UPDATE `creature_template` SET `faction`=188, `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=187439;
UPDATE `creature_template` SET `faction`=35, `npcflag`=1, `AIName`='SmartAI' WHERE `entry` IN (187462, 187467, 187468, 187620, 188234, 190127, 190981, 191338, 191489, 193712, 193789, 194660, 194922, 196073, 197763);
UPDATE `creature_template` SET `faction`=190, `npcflag`=16777217, `AIName`='SmartAI' WHERE `entry` IN (187882, 187883);
UPDATE `creature_template` SET `faction`=1727, `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=188735;
UPDATE `creature_template` SET `faction`=3270, `npcflag`=131, `AIName`='SmartAI' WHERE `entry`=189226;
UPDATE `creature_template` SET `faction`=3276, `npcflag`=1, `AIName`='SmartAI' WHERE `entry` IN (190124, 190131, 190149, 190839, 193364, 193988, 193991, 194231, 198595);
UPDATE `creature_template` SET `faction`=190, `npcflag`=1, `AIName`='SmartAI' WHERE `entry`=190543;
UPDATE `creature_template` SET `faction`=2028, `npcflag`=3, `AIName`='SmartAI' WHERE `entry` IN (192539, 192674);
UPDATE `creature_template` SET `faction`=94, `npcflag`=1, `AIName`='SmartAI' WHERE `entry`=194440;
UPDATE `creature_template` SET `faction`=3277, `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=195303;
UPDATE `creature_template` SET `faction`=35, `npcflag`=131, `AIName`='SmartAI' WHERE `entry`=196264;
