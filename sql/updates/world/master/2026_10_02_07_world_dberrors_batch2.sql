-- Item 317 residual, batch 2: DBErrors boot-flood families whose fix is a provable
-- runtime no-op.  Every row below is already skipped, masked, or overwritten in
-- memory by the loader at boot, so changing the DB row cannot change runtime
-- behaviour -- it only removes log noise.  Each family names the emitter file:line
-- and the exact in-memory predicate, using the loader's own logged row set (the
-- chunk 4 2026_10_02_04_world_dberrors_residual_families.sql pattern).
--
-- Families deliberately NOT touched (content authoring, a client-DB2 cross-check, or
-- a log-only check with no in-memory change) are classified with their emitters in
-- docs/evidence/317-dberrors-batch2/EVIDENCE.md.
--
-- A-arm census (this slice, migration absent): DBErrors.log 3568 lines, 234259 bytes.
-- B-arm (migration applied) is recorded in the same EVIDENCE.md.

-- 1. areatrigger_teleport -> ID not in the client AreaTrigger.dbc.
--    ObjectMgr.cpp:7163-7166 logs "Area Trigger (ID: N) does not exist in
--    AreaTrigger.dbc." and `continue`s: the row is never put into _areaTriggerStore,
--    so the teleport can never fire.  A client DB2 record cannot be authored from
--    world SQL -> the row is unreachable garbage.  20 rows.
DELETE FROM areatrigger_teleport WHERE ID IN (4409,4917,4919,4921,4922,4923,4924,4925,4927,4928,4929,4930,4931,4932,4933,4934,4935,4936,4941,4944);
-- 2. creature_template_model -> CreatureDisplayID not in the client
--    CreatureDisplayInfo DB2 (family `creature_display`).
--    ObjectMgr.cpp:675-679 logs "lists non-existing CreatureDisplayID id (N), this
--    can crash the client." and `continue`s: the model is never added to
--    CreatureTemplate::Models.  The display id does not exist in the client, so no
--    world-DB fix can make it renderable.  48 (CreatureID, CreatureDisplayID) pairs.
--    (The paired "does not have any existing display id" lines for templates whose
--    every model row is invalid remain -- that is a content gap, not this row.)
DELETE FROM creature_template_model WHERE (CreatureID, CreatureDisplayID) IN ((1823,1090),(1825,1089),(18604,18287),(20267,19338),(21634,20375),(24692,22588),(25537,23495),(25544,22588),(25683,23495),(25704,23495),(26080,23495),(26340,23504),(29229,959),(29243,15939),(30426,27015),(30427,27016),(30428,27017),(30913,25152),(30926,26590),(30938,27029),(35531,29525),(38168,12346),(38258,30521),(38726,12346),(38736,12346),(39120,25452),(39121,25452),(39122,25452),(40022,35014),(46450,35080),(48968,1951),(49070,32578),(50194,33427),(50195,36751),(50196,36751),(51088,35231),(51467,37413),(52797,38043),(53988,36130),(54174,38043),(54751,38043),(54867,38961),(75917,52963),(80581,58640),(88133,60754),(89833,52963),(118153,34276),(137110,85414));
-- 3. conversation_line_template -> Id not in the client ConversationLine DB2
--    (family `conversation_line`).
--    ConversationDataStore.cpp:52-56 logs "has template for non existing
--    ConversationLine (ID: N), skipped" and `continue`s: the row is never inserted
--    into _conversationLineTemplateStore.  The referenced line is a client DB2
--    record, unreachable from world SQL.  15 rows.  (The family's other class,
--    "has missing template for line ... in Conversation ...", fires because a
--    conversation_template references a line with no template row -> content gap,
--    left alone.)
DELETE FROM conversation_line_template WHERE Id IN (29350,29351,29386,29440,29446,34207,36302,36303,36347,36369,36399,39171,39173,39174,39175);
-- 4. gameobject_addon -> guid not in `gameobject` (owner absent).
--    ObjectMgr.cpp:1392-1396 logs "GameObject (GUID: N) does not exist but has a
--    record in `gameobject_addon`" and `continue`s.  26 rows.
DELETE FROM gameobject_addon WHERE guid IN (28517,35577,35578,35579,35580,35581,35582,35583,35584,35585,35586,35587,35588,35589,200250,200263,200964,200977,203081,203093,212798,212816,216442,216460,224826,224901);
-- 5. spawn_group -> member references a spawn that does not exist (family
--    `spawn_group_members`).
--    ObjectMgr.cpp:2855-2859 logs "Spawn data with ID (type,id) not found, but is
--    listed as a member of spawn group N!" and `continue`s before the member is ever
--    assigned to its group.  78 (spawnType, spawnId) pairs (the family's other class,
--    "already a member of spawn group", is NOT touched -- deleting those would change
--    which group wins).
DELETE FROM spawn_group WHERE (spawnType, spawnId) IN ((0,137747),(0,166919),(0,167203),(0,275525),(0,275668),(0,291934),(0,305537),(0,305539),(0,305540),(0,305542),(0,305546),(0,305549),(0,305550),(0,305551),(0,305552),(0,305563),(0,305564),(0,305565),(0,305568),(0,305569),(0,305571),(0,305572),(0,305573),(0,305574),(0,305575),(0,305576),(0,305577),(0,305578),(0,305579),(0,305580),(0,305581),(0,305597),(0,305616),(0,305626),(0,305635),(0,305660),(0,305675),(0,305692),(0,305701),(0,305711),(0,305712),(0,305721),(0,306002),(0,306003),(0,306004),(0,306005),(0,306006),(0,306009),(0,306010),(0,306011),(0,306013),(0,306021),(0,306024),(0,306025),(0,306027),(0,306074),(0,306079),(0,313406),(0,336536),(0,336596),(0,339123),(0,1051228),(0,1051229),(0,1051469),(1,12693),(1,12694),(1,204493),(1,208316),(1,216854),(1,218818),(1,218824),(1,218833),(1,218844),(1,218865),(1,218909),(1,218925),(1,218936),(1,229457));
-- 6. spawn_tracking_state -> spawn is not part of a spawn tracking.
--    ObjectMgr.cpp:11887-1191 logs "has spawn (type,id) with spawn tracking states,
--    but is not part of a spawn tracking. Skipped." and `continue`s: the state rows
--    are never attached to any SpawnMetadata.  7 (SpawnType, SpawnId) pairs.
DELETE FROM spawn_tracking_state WHERE (SpawnType, SpawnId) IN ((0,7000575),(0,7000576),(0,7000577),(0,7000578),(0,7000580),(0,7000581),(0,7000582));
-- 7. trainer_spell -> ReqSkillLine not in the client SkillLine DB2.
--    ObjectMgr.cpp:9323-9328 logs "references non-existing skill (ReqSkillLine: N)
--    for TrainerId N and SpellId N, ignoring" and `continue`s before the spell is
--    added to spellsByTrainer -- the trainer never offers it.  (An UPDATE to
--    ReqSkillLine=0 would instead make the loader ACCEPT the row and teach the spell
--    -> a real behaviour change; only the DELETE is neutral.)  35 (TrainerId, SpellId) pairs.
DELETE FROM trainer_spell WHERE (TrainerId, SpellId) IN ((160,3276),(160,3277),(160,3278),(160,3280),(160,7928),(160,7929),(160,7934),(160,10840),(160,10841),(160,10847),(160,18629),(160,18630),(160,27032),(160,27033),(160,45545),(160,45546),(160,50299),(160,54254),(160,54255),(160,74556),(160,74557),(160,74558),(160,74560),(160,88893),(160,102697),(160,102698),(160,110408),(160,201701),(160,202853),(160,202854),(160,211353),(160,211696),(160,211926),(160,212067),(160,221690));
-- 8. quest_offer_reward.EmoteN -> 0 (family `quest_offer_reward`).
--    QuestDef.cpp:229-234 logs "has non-existing EmoteN (65535) set for quest N.
--    Skipped." and `continue`s: Quest::OfferRewardEmote[i] is left at its
--    zero-initialised value, so persisting 0 is the exact in-memory value.
UPDATE quest_offer_reward SET Emote1 = 0 WHERE Emote1 <> 0 AND ID IN (59916,65287,65371,65711,65761,65778,65953,66262,66299,70132,76323,76401,77896,82700,82701,84721,85876,86997,87455,90872,91339,91533,91535,91536,91544,91550,91551,91552,91553,91585,91586,91587,91588,91589,91963); -- 35 rows
UPDATE quest_offer_reward SET Emote2 = 0 WHERE Emote2 <> 0 AND ID IN (64963,69900,72708,84727,89332); -- 5 rows
UPDATE quest_offer_reward SET Emote3 = 0 WHERE Emote3 <> 0 AND ID IN (60116,66055,66056); -- 3 rows
UPDATE quest_offer_reward SET Emote4 = 0 WHERE Emote4 <> 0 AND ID IN (60116,63892,63899,63909,63910,63911,63912,63914,63915,63916,63917,63918,63919,63920,63921,63924,66055,66056); -- 18 rows
-- 9. npc_text probability/broadcast columns (family `npctext`).
--    ObjectMgr.cpp:6324-6332 zeroes Probability and BroadcastTextID in memory for a
--    non-existing BroadcastText; ObjectMgr.cpp:6334-6338 zeroes Probability when a
--    non-zero probability has no BroadcastTextID.  Persisting those values is the
--    loader's own masked value.  (The row's "probability sum 0 ... skipped" line
--    remains -- that is a content row, left alone.)
UPDATE npc_text SET Probability0 = 0, BroadcastTextID0 = 0 WHERE ID IN (40478,40479,40902,40906,40918,40921,40922,40923,40924,40927,40928,40929,40930,41264,41265,41518,41819,41828,42409); -- 19 rows
UPDATE npc_text SET Probability1 = 0, BroadcastTextID1 = 0 WHERE ID IN (41518); -- 1 rows
UPDATE npc_text SET Probability2 = 0, BroadcastTextID2 = 0 WHERE ID IN (42410); -- 1 rows
UPDATE npc_text SET Probability5 = 0, BroadcastTextID5 = 0 WHERE ID IN (41520); -- 1 rows
UPDATE npc_text SET Probability0 = 0 WHERE Probability0 <> 0 AND ID IN (2953,2955,2956,2957,7114,8321,8332,10128,11128,13157,14330); -- 11 rows
UPDATE npc_text SET Probability1 = 0 WHERE Probability1 <> 0 AND ID IN (11428); -- 1 rows
UPDATE npc_text SET Probability2 = 0 WHERE Probability2 <> 0 AND ID IN (11428); -- 1 rows
UPDATE npc_text SET Probability3 = 0 WHERE Probability3 <> 0 AND ID IN (11428); -- 1 rows
UPDATE npc_text SET Probability4 = 0 WHERE Probability4 <> 0 AND ID IN (11428); -- 1 rows
UPDATE npc_text SET Probability5 = 0 WHERE Probability5 <> 0 AND ID IN (11428); -- 1 rows
UPDATE npc_text SET Probability6 = 0 WHERE Probability6 <> 0 AND ID IN (11428); -- 1 rows
UPDATE npc_text SET Probability7 = 0 WHERE Probability7 <> 0 AND ID IN (11428); -- 1 rows
-- 10. creature_template_addon / creature_addon `auras` -> remove the offending token
--     (family `creature_addon_aura`).
--     ObjectMgr.cpp:852-856 (template) / 1279-1283 (spawn) skip a token whose spell
--     does not resolve; ObjectMgr.cpp:866-870 / 1293-1297 skip a token whose spell has
--     GetDuration() > 0.  Both `continue` before the token is pushed into
--     creatureAddon.auras, so removing exactly that token from the space-separated
--     string leaves the in-memory aura list identical (the string is re-tokenised at
--     load and the token was dropped either way).
UPDATE creature_template_addon SET auras = TRIM(BOTH ' ' FROM REPLACE(CONCAT(' ', `auras`, ' '), ' 131700 ', ' ')) WHERE `auras` REGEXP '(^| )131700( |$)' AND entry IN (15195); -- 1 rows
UPDATE creature_template_addon SET auras = TRIM(BOTH ' ' FROM REPLACE(CONCAT(' ', `auras`, ' '), ' 244300 ', ' ')) WHERE `auras` REGEXP '(^| )244300( |$)' AND entry IN (122322,122403,122404,122405,122407,122408,122412,122413,122421,124171,125981,127911); -- 12 rows
UPDATE creature_template_addon SET auras = TRIM(BOTH ' ' FROM REPLACE(CONCAT(' ', `auras`, ' '), ' 265915 ', ' ')) WHERE `auras` REGEXP '(^| )265915( |$)' AND entry IN (135406); -- 1 rows
UPDATE creature_template_addon SET auras = TRIM(BOTH ' ' FROM REPLACE(CONCAT(' ', `auras`, ' '), ' 347931 ', ' ')) WHERE `auras` REGEXP '(^| )347931( |$)' AND entry IN (176396); -- 1 rows
UPDATE creature_template_addon SET auras = TRIM(BOTH ' ' FROM REPLACE(CONCAT(' ', `auras`, ' '), ' 424626 ', ' ')) WHERE `auras` REGEXP '(^| )424626( |$)' AND entry IN (211289,211290,211291); -- 3 rows
UPDATE creature_template_addon SET auras = TRIM(BOTH ' ' FROM REPLACE(CONCAT(' ', `auras`, ' '), ' 424858 ', ' ')) WHERE `auras` REGEXP '(^| )424858( |$)' AND entry IN (211631); -- 1 rows
UPDATE creature_template_addon SET auras = TRIM(BOTH ' ' FROM REPLACE(CONCAT(' ', `auras`, ' '), ' 424859 ', ' ')) WHERE `auras` REGEXP '(^| )424859( |$)' AND entry IN (211631); -- 1 rows
UPDATE creature_template_addon SET auras = TRIM(BOTH ' ' FROM REPLACE(CONCAT(' ', `auras`, ' '), ' 424873 ', ' ')) WHERE `auras` REGEXP '(^| )424873( |$)' AND entry IN (211644); -- 1 rows
UPDATE creature_template_addon SET auras = TRIM(BOTH ' ' FROM REPLACE(CONCAT(' ', `auras`, ' '), ' 424874 ', ' ')) WHERE `auras` REGEXP '(^| )424874( |$)' AND entry IN (211644); -- 1 rows
UPDATE creature_template_addon SET auras = TRIM(BOTH ' ' FROM REPLACE(CONCAT(' ', `auras`, ' '), ' 445862 ', ' ')) WHERE `auras` REGEXP '(^| )445862( |$)' AND entry IN (216328); -- 1 rows
UPDATE creature_template_addon SET auras = TRIM(BOTH ' ' FROM REPLACE(CONCAT(' ', `auras`, ' '), ' 450141 ', ' ')) WHERE `auras` REGEXP '(^| )450141( |$)' AND entry IN (223987); -- 1 rows
UPDATE creature_addon SET auras = TRIM(BOTH ' ' FROM REPLACE(CONCAT(' ', `auras`, ' '), ' 42770 ', ' ')) WHERE `auras` REGEXP '(^| )42770( |$)' AND guid IN (126044,126045,126046,126047,126048); -- 5 rows
UPDATE creature_addon SET auras = TRIM(BOTH ' ' FROM REPLACE(CONCAT(' ', `auras`, ' '), ' 131700 ', ' ')) WHERE `auras` REGEXP '(^| )131700( |$)' AND guid IN (313891,314291,850489,850490,850491,850492,850493,850494,850495,850496,850497,850498,850499,850500,850501,850502,850503,850504,850505,850506,850507,850508,850509,850510,850511,850512,850513,850514,850515,850516,850517,850518,850519,850520,850521,850522,850523,850524,850525,850526,850527,850528,850529,850530,850531,850532,850533,850534,850535,850536,850537,850538,850539,850540,850541,850542,850543,850544,850545,850546,850547,850548,850549,850550,850551,850552,850553,850554,850555,850556,850557,850558,850559,850560,850561,850562,850563,850564,850565,850566,850567,850568,850569,850570,850571,850572,850573,850574,850575,850576,850577,850578,850579,850580,850581,850582,850583,850584,850585,850586,850587,850588,850589,850590,850591,850592,850593,850594,850595,850596,850597,850598,850599,850600,850601,850602,850603,850604,850605,3800066); -- 120 rows
UPDATE creature_addon SET auras = TRIM(BOTH ' ' FROM REPLACE(CONCAT(' ', `auras`, ' '), ' 371537 ', ' ')) WHERE `auras` REGEXP '(^| )371537( |$)' AND guid IN (9001841,9001848,9001850,9001855,9001857,9001858); -- 6 rows
UPDATE creature_addon SET auras = TRIM(BOTH ' ' FROM REPLACE(CONCAT(' ', `auras`, ' '), ' 447046 ', ' ')) WHERE `auras` REGEXP '(^| )447046( |$)' AND guid IN (10002434,10002446); -- 2 rows
