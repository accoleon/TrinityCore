-- Item 334 batch 3: author the 30 npc_text rows that 31 gossip_menu rows depend on.
--
-- Source (local retail sniff; its npc_text schema is byte-identical to ours -
-- ID, Probability0..7, BroadcastTextID0..7, VerifiedBuild - so its grouped 18-column tuples
-- decode directly):
--   third-party-cores/stefalwow/sql/custom/world/Misc/0000_00_00_01_NpcText.sql
-- Rows below are copied verbatim from that file; the store's random-pick convention is
-- P0=1 with the rest 0. Two of the broadcast ids already resolve in this client build
-- because live npc_text rows use them (npc_text 2638 -> BroadcastTextID 4957,
-- npc_text 15377 -> BroadcastTextID 38483), which is the validity signal.
--
-- Pure inserts: the live DB has no npc_text row for any of these 30 ids (re-verified against the
-- slice clone of the live schema). delete-first makes it idempotent.

DELETE FROM `npc_text` WHERE `ID` IN (2368,5935,10278,11596,11907,13578,14699,14725,14726,14727,14732,14932,15442,15537,15538,16157,16330,16447,16528,16558,16954,17625,17676,61284,133574,133576,160710,160740,201865,233159);

INSERT INTO `npc_text` (`ID`, `Probability0`, `Probability1`, `Probability2`, `Probability3`, `Probability4`, `Probability5`, `Probability6`, `Probability7`, `BroadcastTextID0`, `BroadcastTextID1`, `BroadcastTextID2`, `BroadcastTextID3`, `BroadcastTextID4`, `BroadcastTextID5`, `BroadcastTextID6`, `BroadcastTextID7`, `VerifiedBuild`) VALUES
(2368,   1, 0, 0, 0, 0, 0, 0, 0, 4957,  0, 0, 0, 0, 0, 0, 0, -15211),
(5935,   1, 0, 0, 0, 0, 0, 0, 0, 4957,  0, 0, 0, 0, 0, 0, 0, -15211),
(10278,  1, 0, 0, 0, 0, 0, 0, 0, 4957,  0, 0, 0, 0, 0, 0, 0, -15211),
(11596,  1, 0, 0, 0, 0, 0, 0, 0, 4957,  0, 0, 0, 0, 0, 0, 0, -15211),
(11907,  1, 0, 0, 0, 0, 0, 0, 0, 4957,  0, 0, 0, 0, 0, 0, 0, -15211),
(13578,  1, 0, 0, 0, 0, 0, 0, 0, 4957,  0, 0, 0, 0, 0, 0, 0, -15211),
(14699,  1, 0, 0, 0, 0, 0, 0, 0, 4957,  0, 0, 0, 0, 0, 0, 0, -15211),
(14725,  1, 0, 0, 0, 0, 0, 0, 0, 4957,  0, 0, 0, 0, 0, 0, 0, -15211),
(14726,  1, 0, 0, 0, 0, 0, 0, 0, 4957,  0, 0, 0, 0, 0, 0, 0, -15211),
(14727,  1, 0, 0, 0, 0, 0, 0, 0, 4957,  0, 0, 0, 0, 0, 0, 0, -15211),
(14732,  1, 0, 0, 0, 0, 0, 0, 0, 4957,  0, 0, 0, 0, 0, 0, 0, -15211),
(14932,  1, 0, 0, 0, 0, 0, 0, 0, 4957,  0, 0, 0, 0, 0, 0, 0, -15211),
(16157,  1, 0, 0, 0, 0, 0, 0, 0, 4957,  0, 0, 0, 0, 0, 0, 0, -15211),
(16528,  1, 0, 0, 0, 0, 0, 0, 0, 4957,  0, 0, 0, 0, 0, 0, 0, -15211),
(15442,  1, 0, 0, 0, 0, 0, 0, 0, 38483, 0, 0, 0, 0, 0, 0, 0, 26972),
(15537,  1, 0, 0, 0, 0, 0, 0, 0, 2872,  0, 0, 0, 0, 0, 0, 0, 26972),
(15538,  1, 0, 0, 0, 0, 0, 0, 0, 2872,  0, 0, 0, 0, 0, 0, 0, 26972),
(16447,  1, 0, 0, 0, 0, 0, 0, 0, 2872,  0, 0, 0, 0, 0, 0, 0, 26972),
(16558,  1, 0, 0, 0, 0, 0, 0, 0, 2872,  0, 0, 0, 0, 0, 0, 0, 26972),
(17625,  1, 0, 0, 0, 0, 0, 0, 0, 2872,  0, 0, 0, 0, 0, 0, 0, 26972),
(17676,  1, 0, 0, 0, 0, 0, 0, 0, 2872,  0, 0, 0, 0, 0, 0, 0, 26972),
(61284,  1, 0, 0, 0, 0, 0, 0, 0, 2872,  0, 0, 0, 0, 0, 0, 0, 26972),
(133574, 1, 0, 0, 0, 0, 0, 0, 0, 2872,  0, 0, 0, 0, 0, 0, 0, 26972),
(133576, 1, 0, 0, 0, 0, 0, 0, 0, 2872,  0, 0, 0, 0, 0, 0, 0, 26972),
(160710, 1, 0, 0, 0, 0, 0, 0, 0, 2872,  0, 0, 0, 0, 0, 0, 0, 26972),
(160740, 1, 0, 0, 0, 0, 0, 0, 0, 2872,  0, 0, 0, 0, 0, 0, 0, 26972),
(201865, 1, 0, 0, 0, 0, 0, 0, 0, 2872,  0, 0, 0, 0, 0, 0, 0, 26972),
(233159, 1, 0, 0, 0, 0, 0, 0, 0, 2872,  0, 0, 0, 0, 0, 0, 0, 26972),
(16330,  1, 0, 0, 0, 0, 0, 0, 0, 42896, 0, 0, 0, 0, 0, 0, 0, 27547),
(16954,  1, 0, 0, 0, 0, 0, 0, 0, 46115, 0, 0, 0, 0, 0, 0, 0, 25961);
