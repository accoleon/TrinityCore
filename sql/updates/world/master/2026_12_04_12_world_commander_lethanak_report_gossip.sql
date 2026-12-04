-- The Primary Threat (66116), The Waking Shores: "Report to Commander Lethanak" and the gossip-hello credits of the zone.
--
-- Commander Lethanak 187119 credits objective 427111 from a SmartAI gossip-hello row, but his template carries npcflag 2
-- (questgiver only), so the client's gossip hello is refused and the row never fires. His only spawn stands at the
-- Flashfrost Enclave (1117,373), not at the report point on the icy ground where the guide and the quest end him.
-- The LoreWalker TDB gives him npcflag 3 and a spawn at the report point (1335.89,-85.79,136.80); this sets the gossip
-- bit and adds that spawn, always visible (the LoreWalker phase 20358 conditions show him only once 66116 is already
-- complete, which would hide him for the report itself).
--
-- The same gossip bit goes on every Waking Shores creature with a gossip-hello SmartAI credit whose LoreWalker
-- template carries it (a LoreWalker spawn in zone 13644, or the credit is an objective of a Waking Shores quest):
--   184452 Warlord Breka Grimaxe (npcflag 2, LoreWalker 3)
--   185627 Ingot (npcflag 2, LoreWalker 3)
--   185628 Ayasanth (npcflag 0, LoreWalker 3)
--   185894 Sabellian (npcflag 2, LoreWalker 3)
--   186410 Ecologist Iskha (npcflag 2, LoreWalker 3)
--   186428 Ecologist Tharu (npcflag 2, LoreWalker 3)
--   186493 Forgemaster Bazentus (npcflag 2, LoreWalker 3)
--   186869 Naleidea Rivergleam (npcflag 2, LoreWalker 3)
--   187045 Wrathion (npcflag 0, LoreWalker 3)
--   187119 Commander Lethanak (npcflag 2, LoreWalker 3)
--   187130 Amella (npcflag 2, LoreWalker 3)
--   187254 Archivist Spearblossom (npcflag 0, LoreWalker 3)
--   187257 Aster Cloudgaze (npcflag 2, LoreWalker 3)
--   187276 Toddy Whiskers (npcflag 2, LoreWalker 3)
--   187323 Tutaqan (npcflag 2, LoreWalker 3)
--   187403 Sil'nori Crestshade (npcflag 128, LoreWalker 65667)
--   187439 Bubbled Duckling (npcflag 2, LoreWalker 3)
--   187462 Distressed Riverbeast Calf (npcflag 0, LoreWalker 3)
--   187466 Archivist Edress (npcflag 0, LoreWalker 3)
--   187467 Distressed Riverbeast (npcflag 0, LoreWalker 3)
--   187468 Helpless Waterfowl (npcflag 0, LoreWalker 3)
--   187609 Earthcaller Yevaa (npcflag 2, LoreWalker 3)
--   187620 Disgruntled Riverbeast Matriarch (npcflag 0, LoreWalker 3)
--   187705 Cataloger Wulferd (npcflag 2, LoreWalker 3)
--   187707 Cataloger Coralie (npcflag 2, LoreWalker 3)
--   187882 Soggymaw Gorloc Corpse (npcflag 16777216, LoreWalker 3)
--   187883 Windyfin Gorloc Corpse (npcflag 16777216, LoreWalker 3)
--   188053 Acadia Chistlestone (npcflag 2, LoreWalker 3)
--   188234 Earthen Ward (npcflag 0, LoreWalker 3)
--   188265 Rae'ana (npcflag 128, LoreWalker 131)
--   188283 Elder Unujaak (npcflag 2, LoreWalker 3)
--   188285 Crafter Kuliqa (npcflag 2, LoreWalker 3)
--   188735 Elementalist Taiyang (npcflag 2, LoreWalker 3)
--   189066 Thaelin Darkanvil (npcflag 2, LoreWalker 3)
--   189069 Innovative Smith (npcflag 0, LoreWalker 3)
--   189089 Beleaguered Explorer (npcflag 0, LoreWalker 3)
--   189226 Cataloger Jakes (npcflag 130, LoreWalker 131)
--   190124 Emerald Egg (npcflag 0, LoreWalker 3)
--   190127 Ruby Egg (npcflag 0, LoreWalker 3)
--   190131 Bronze Egg (npcflag 0, LoreWalker 3)
--   190149 Azure Egg (npcflag 0, LoreWalker 3)
--   190155 Caretaker Azkra (npcflag 2, LoreWalker 3)
--   190352 Elementalist Taiyang (npcflag 2, LoreWalker 3)
--   190423 Scout Francisco (npcflag 0, LoreWalker 3)
--   190533 Adazius (npcflag 2, LoreWalker 3)
--   190543 Bothersome Bee (npcflag 0, LoreWalker 3)
--   190839 Glensera (npcflag 0, LoreWalker 3)
--   190981 Bullied Frog (npcflag 0, LoreWalker 3)
--   191012 Akora (npcflag 2, LoreWalker 3)
--   191025 Lifecaller Tzadrak (npcflag 2, LoreWalker 65539)
--   191027 Lasztak (npcflag 2, LoreWalker 3)
--   191174 Vaeros (npcflag 2, LoreWalker 3)
--   191176 Dazakros (npcflag 2, LoreWalker 3)
--   191338 Injured Hornstrider (npcflag 0, LoreWalker 3)
--   191489 Croaking Frog Carrier (npcflag 0, LoreWalker 3)
--   191698 Hauler Bennet (npcflag 2, LoreWalker 3)
--   192298 Tyrgon (npcflag 2, LoreWalker 3)
--   192498 Haephesta (npcflag 2, LoreWalker 3)
--   192539 Miguel Bright (npcflag 2, LoreWalker 3)
--   192674 Mahra Treebender (npcflag 2, LoreWalker 3)
--   193304 Ru'kroszk (npcflag 2, LoreWalker 3)
--   193364 Lithragosa (npcflag 0, LoreWalker 3)
--   193456 Archivist Edress (npcflag 0, LoreWalker 3)
--   193500 Iyali (npcflag 2, LoreWalker 3)
--   193547 Injured Proto-Whelpling (npcflag 0, LoreWalker 3)
--   193712 Surveyor's Disc (npcflag 0, LoreWalker 3)
--   193740 Cataloger Wulferd (npcflag 2, LoreWalker 3)
--   193789 Sleeping Whelp (npcflag 0, LoreWalker 3)
--   193954 Dervishian (npcflag 2, LoreWalker 3)
--   193955 Lillistrasza (npcflag 2, LoreWalker 3)
--   193988 Andustrasza (npcflag 0, LoreWalker 3)
--   193991 Lyrastrasz (npcflag 0, LoreWalker 3)
--   194231 Whimpering Whelpling (npcflag 0, LoreWalker 3)
--   194233 Scout Ri'tal (npcflag 0, LoreWalker 3)
--   194440 Expedition Supply Kit (npcflag 0, LoreWalker 3)
--   194660 Sleeping Whelp (npcflag 0, LoreWalker 3)
--   194922 Beef (npcflag 0, LoreWalker 3)
--   195303 Mender Eskros (npcflag 2, LoreWalker 3)
--   196073 Sleeping Whelp (npcflag 0, LoreWalker 3)
--   196264 Haniko (npcflag 130, LoreWalker 131)
--   196319 Ayasanth (npcflag 2, LoreWalker 3)
--   196827 Crabtender Kad'irsza (npcflag 2, LoreWalker 3)
--   197763 Glittery Stream (npcflag 0, LoreWalker 3)
--   198595 Estarastrasz (npcflag 0, LoreWalker 3)
-- Grun Ashbeard 187261 has the same row but LoreWalker npcflag 16 (no gossip): left unchanged.

UPDATE `creature_template` SET `npcflag` = `npcflag` | 1 WHERE `entry` IN (
  184452, 185627, 185628, 185894, 186410, 186428, 186493, 186869, 187045, 187119, 187130, 187254, 187257,
  187276, 187323, 187403, 187439, 187462, 187466, 187467, 187468, 187609, 187620, 187705, 187707, 187882,
  187883, 188053, 188234, 188265, 188283, 188285, 188735, 189066, 189069, 189089, 189226, 190124, 190127,
  190131, 190149, 190155, 190352, 190423, 190533, 190543, 190839, 190981, 191012, 191025, 191027, 191174,
  191176, 191338, 191489, 191698, 192298, 192498, 192539, 192674, 193304, 193364, 193456, 193500, 193547,
  193712, 193740, 193789, 193954, 193955, 193988, 193991, 194231, 194233, 194440, 194660, 194922, 195303,
  196073, 196264, 196319, 196827, 197763, 198595);

DELETE FROM `creature` WHERE `guid` = 99466520;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`MovementType`,`VerifiedBuild`) VALUES
(99466520,187119,2444,13644,13944,'0',0,0,0,-1,0,1,1335.89,-85.7882,136.795,2.40794,120,0,0,0,0);
