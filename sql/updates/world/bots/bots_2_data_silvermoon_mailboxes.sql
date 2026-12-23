-- - Silvermoon City (map 0, zone 15969) mailboxes
-- Source of both the roster and the fetch: local://332-mailbox-pins.md. Entry 32349 = the generic
-- "Mailbox" gameobject (gameobject_template type 19 = MAIL, displayId 1947 -> FileDataID 199993).
-- Wowhead's own object page (https://www.wowhead.com/object=32349/mailbox) lists "found in
-- Silvermoon City (24)", i.e. retail really places this same entry 24 times in the Midnight hub -
-- and the hub had 0 gameobject rows before this file.
-- The 24 pins come from `window.g_mapperData["15969"]["0"].coords` (uiMap 2393, UiMapAssignment
-- 68573), converted with the calibrated pin->world transform in the note above (verified to <0.01 yd
-- against six already-authored-and-live Silvermoon spawns). Pin 0 -> guid 11800100 ... pin 23 ->
-- guid 11800123, in the note's pin order. z is not in the source: each was resolved server-side with
-- `.bots teleport <bot> <x> <y> 0` (TerrainInfo::GetStaticHeight, empty phase, MAX_HEIGHT) and is the
-- printed z; the full (guid, x, y, z) table is recorded in the slice's evidence.
-- All 24 are kept. Wowhead's sightings cluster (nearest neighbour 1.87-4.7 yd for 12 of them:
-- {1,2,3}, {4,5}, {7,10}, {8,9,11,12}, {15,16}, {17,18}, {19,20}) - the same retail object recorded
-- more than once. De-duplicating would be our invention, not the source.
-- Row shape mirrors the shipped TDB row for the same entry (guid 218032) and the hub's own spawn
-- file: PhaseId 0 for every hub spawn so a character past the phased intro still sees it. guids
-- 11800100-11800123 are free (the last shipped gameobject guid in the 11xxxxxx block is 11800004;
-- the hub's creature block 11800200+ is a different table). orientation 0 is a placeholder - retail's
-- facing per mailbox is in no source, and a mailbox is a 1.4 yd box with a flag, so a wrong facing is
-- cosmetic and still usable (recorded, not guessed).
-- pin 0
-- pin 1
-- pin 2
-- pin 3
-- pin 4
-- pin 5
-- pin 6
-- pin 7 (The Bazaar)
-- pin 8
-- pin 9
-- pin 10 (The Bazaar)
-- pin 11
-- pin 12
-- pin 13
-- pin 14
-- pin 15
-- pin 16
-- pin 17 (hub)
-- pin 18 (hub)
-- pin 19 (hub)
-- pin 20 (hub)
-- pin 21
-- pin 22
-- pin 23

DELETE FROM `gameobject` WHERE `guid` IN (11800100, 11800101, 11800102, 11800103, 11800104, 11800105, 11800106, 11800107, 11800108, 11800109, 11800110, 11800111, 11800112, 11800113, 11800114, 11800115, 11800116, 11800117, 11800118, 11800119, 11800120, 11800121, 11800122, 11800123);
INSERT INTO `gameobject` (`guid`, `id`, `zoneId`, `position_x`, `position_y`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `VerifiedBuild`) VALUES
(11800100, 32349, 15969, 8517.59, -4138, 19, 1, 120, 255, 1, 69497),
(11800101, 32349, 15969, 8266.9, -4297.96, 10.5, 1, 120, 255, 1, 69497),
(11800102, 32349, 15969, 8270.64, -4300.77, 9.5, 1, 120, 255, 1, 69497),
(11800103, 32349, 15969, 8270.64, -4303.57, 6.3, 1, 120, 255, 1, 69497),
(11800104, 32349, 15969, 8717.77, -4601.03, 18.8, 1, 120, 255, 1, 69497),
(11800105, 32349, 15969, 8714.02, -4601.03, 18.8, 1, 120, 255, 1, 69497),
(11800106, 32349, 15969, 8777.63, -4679.61, 23.4, 1, 120, 255, 1, 69497),
(11800107, 32349, 15969, 8540.04, -4721.7, 18.7, 1, 120, 255, 1, 69497),
(11800108, 32349, 15969, 8362.31, -4721.7, 18.8, 1, 120, 255, 1, 69497),
(11800109, 32349, 15969, 8360.44, -4721.7, 18.8, 1, 120, 255, 1, 69497),
(11800110, 32349, 15969, 8538.17, -4724.51, 18.7, 1, 120, 255, 1, 69497),
(11800111, 32349, 15969, 8362.31, -4727.32, 18.8, 1, 120, 255, 1, 69497),
(11800112, 32349, 15969, 8360.44, -4727.32, 18.8, 1, 120, 255, 1, 69497),
(11800113, 32349, 15969, 8627.97, -4817.12, 18.7, 1, 120, 255, 1, 69497),
(11800114, 32349, 15969, 8448.37, -4876.05, 44.5, 1, 120, 255, 1, 69497),
(11800115, 32349, 15969, 8467.07, -4946.2, 62, 1, 120, 255, 1, 69497),
(11800116, 32349, 15969, 8467.07, -4949.01, 62, 1, 120, 255, 1, 69497),
(11800117, 32349, 15969, 8455.85, -5209.99, 62, 1, 120, 255, 1, 69497),
(11800118, 32349, 15969, 8453.98, -5212.8, 62, 1, 120, 255, 1, 69497),
(11800119, 32349, 15969, 8588.68, -5243.67, 62, 1, 120, 255, 1, 69497),
(11800120, 32349, 15969, 8584.94, -5246.47, 62, 1, 120, 255, 1, 69497),
(11800121, 32349, 15969, 8240.7, -5280.15, 64.6, 1, 120, 255, 1, 69497),
(11800122, 32349, 15969, 8543.78, -5347.5, 62, 1, 120, 255, 1, 69497),
(11800123, 32349, 15969, 8384.76, -5364.33, 75.2, 1, 120, 255, 1, 69497);
