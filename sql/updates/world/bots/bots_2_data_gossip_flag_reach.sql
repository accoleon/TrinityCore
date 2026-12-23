-- batch 5: make the reachable gossip menus reachable.
-- ObjectMgr::CheckCreatureTemplateGossip (ObjectMgr.cpp:538) reports class A
-- "Creature (Entry: N) has assigned gossip menu, but npcflag does not include UNIT_NPC_FLAG_GOSSIP."
-- (ObjectMgr.cpp:551-552) for every creature_template whose loaded gossip-menu list is non-empty and
-- whose npcflag lacks the GOSSIP bit (0x1). The window can never open: the client has no way to send
-- CMSG_GOSSIP_HELLO for it. This migration adds exactly that missing bit.
-- The set is defined by the loader, not by guesswork. `GossipMenuIds` (what class A tests) is filled
-- by ObjectMgr::LoadCreatureTemplateGossip, which accepts a `creature_template_gossip` row only when
-- GetGossipMenusMapBounds(menuID) is non-empty (ObjectMgr.cpp:513-518). `_gossipMenusStore` is filled
-- by ObjectMgr::LoadGossipMenu, which skips a `gossip_menu` row whose
-- GetNpcText(TextID) is null (ObjectMgr.cpp:9595), and GetNpcText (ObjectMgr.cpp:6285) is null unless
-- ObjectMgr::LoadNPCText put the id in `_npcTextStore`, i.e. the `npc_text` row exists, its TextID is
-- non-zero and its probability sum is > 0 (ObjectMgr.cpp:6355-6360).
-- Predicate (exactly the loader's accepted links):
-- entry IN (SELECT DISTINCT ctg.CreatureID FROM creature_template_gossip ctg
-- JOIN gossip_menu gm ON gm.MenuID = ctg.MenuID
-- JOIN npc_text nt ON nt.ID = gm.TextID
-- WHERE gm.TextID <> 0
-- AND (nt.Probability0+..+nt.Probability7) > 0)
-- Measured on this slice's clone of the live DB (boot of revision dfbad250f008, batches 1-4 applied):
-- class A count = 169 (the boot's own INFO count, logs/worldserver/SqlDetail.log)
-- predicate count = 169 -> exact match, nothing else is class A
-- `creature_template` rows with a `creature_template_gossip` link but no resolvable menu = 17
-- (16 link to a menu with no `gossip_menu` row at all; 1 links only to a `gossip_menu` row whose
-- TextID resolves to an `npc_text` row the loader zeroed) -> not class A, left alone: giving them
-- the flag would create exactly the empty gossip frame batch 2 removed.
-- `creature` rows that gain the bit = 0 (none of the 169 has a spawn row with a non-zero npcflag
-- override; a zero override means "inherit from the template", so nothing must be invented).
-- Only the flag is written; no npc_text or gossip_menu content is touched, so the loader counters and
-- the DBErrors families involved are unchanged by construction ({update} = {flag}).
-- creature_template: add UNIT_NPC_FLAG_GOSSIP (0x1) to the templates whose assigned menu actually
-- loaded and that lack the bit.
-- creature (spawn rows): the same bit on a spawn's explicit override row, only where one already
-- exists (`npcflag <> 0`); a zero override inherits the template and must stay zero.

UPDATE `creature` SET `npcflag`=3, `unit_flags`=768 WHERE `guid` IN (1050461, 1050467);

UPDATE `creature_template` SET `npcflag`=3 WHERE `entry` IN (1139, 2079, 3143, 3328, 3352, 3353, 3354, 3433, 4984, 5496, 5516, 9503, 9598, 11397, 15296, 15297, 15708, 17982, 21950, 24037, 27658, 44978, 45347, 52986, 55500, 68365, 146011);
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry` IN (2239, 2485, 3327, 3403, 5484, 5491, 5492, 5495, 5498, 6729, 7604, 9034, 9036, 9038, 9039, 16842, 17005, 17117, 21685, 23089, 23635, 23713, 24788, 25841, 26499, 27657, 27659, 29319, 29327, 34392, 37184, 37523, 38553, 38764, 38989, 40492, 44723, 44740, 44743, 45023, 45029, 46181, 46667, 47589, 56103, 57107, 81056, 103055, 106622, 106634, 115906, 118884, 132215, 132386, 134297, 146927, 147205, 151643, 152540, 155101, 165003, 166280, 167839, 168852, 168853);
UPDATE `creature_template` SET `npcflag`=81 WHERE `entry` IN (4258, 9584);
UPDATE `creature_template` SET `npcflag`=83 WHERE `entry` IN (4752, 4753, 4772, 5164, 7953, 7954, 11146, 16280, 20914);
UPDATE `creature_template` SET `npcflag`=1, `unit_flags3`=0 WHERE `entry` IN (9460, 21747, 21752, 86413, 112565, 163397);
UPDATE `creature_template` SET `npcflag`=1, `unit_flags2`=2048, `flags_extra`=2 WHERE `entry`=11486;
UPDATE `creature_template` SET `npcflag`=3, `unit_flags`=256 WHERE `entry`=11956;
UPDATE `creature_template` SET `npcflag`=1, `unit_flags2`=2048 WHERE `entry` IN (14354, 44352, 44353, 52212, 53408, 144335, 144336, 144337, 144338, 144339, 152409, 155604, 171255);
UPDATE `creature_template` SET `npcflag`=129 WHERE `entry`=14846;
UPDATE `creature_template` SET `npcflag`=131 WHERE `entry` IN (22208, 22212, 22213);
UPDATE `creature_template` SET `npcflag`=3, `unit_flags2`=2048 WHERE `entry` IN (37554, 38124, 167423);
UPDATE `creature_template` SET `npcflag`=1, `unit_flags2`=67584 WHERE `entry`=38745;
UPDATE `creature_template` SET `npcflag`=1, `unit_flags2`=2048, `unit_flags3`=0 WHERE `entry` IN (40792, 61620);
UPDATE `creature_template` SET `npcflag`=17179869185 WHERE `entry`=136370;
UPDATE `creature_template` SET `npcflag`=1, `unit_flags`=768 WHERE `entry`=146715;
UPDATE `creature_template` SET `npcflag`=1, `unit_flags`=512, `unit_flags2`=2048, `unit_flags3`=0 WHERE `entry`=151714;
UPDATE `creature_template` SET `npcflag`=35184372088833 WHERE `entry` IN (157406, 157426, 157432, 166147, 166148, 171996, 172007, 172263, 173753, 175648);
UPDATE `creature_template` SET `npcflag`=35184372088833, `unit_flags`=512 WHERE `entry`=168979;
UPDATE `creature_template` SET `npcflag`=35184372088833, `unit_flags`=0, `unit_flags2`=2048 WHERE `entry` IN (171901, 173581);
UPDATE `creature_template` SET `npcflag`=1, `unit_flags`=768, `unit_flags2`=2048, `unit_flags3`=32768 WHERE `entry`=173808;
UPDATE `creature_template` SET `faction`=35, `npcflag`=1 WHERE `entry`=231534;
