-- residual, batch 2: DBErrors boot-flood families whose fix is a provable
-- runtime no-op. Every row below is already skipped, masked, or overwritten in
-- memory by the loader at boot, so changing the DB row cannot change runtime
-- behaviour -- it only removes log noise. Each family names the emitter file:line
-- and the exact in-memory predicate, using the loader's own logged row set (the
-- chunk 4 2026_10_02_04_world_dberrors_residual_families.sql pattern).
-- Families deliberately NOT touched (content authoring, a client-DB2 cross-check, or
-- a log-only check with no in-memory change) are classified with their emitters in
-- docs/evidence/317-dberrors-batch2/EVIDENCE.md.
-- A-arm census (this slice, migration absent): DBErrors.log 3568 lines, 234259 bytes.
-- B-arm (migration applied) is recorded in the same EVIDENCE.md.
-- 1. areatrigger_teleport -> ID not in the client AreaTrigger.dbc.
-- ObjectMgr.cpp:7163-7166 logs "Area Trigger (ID: N) does not exist in
-- AreaTrigger.dbc." and `continue`s: the row is never put into _areaTriggerStore,
-- so the teleport can never fire. A client DB2 record cannot be authored from
-- world SQL -> the row is unreachable garbage. 20 rows.
-- 2. creature_template_model -> CreatureDisplayID not in the client
-- CreatureDisplayInfo DB2 (family `creature_display`).
-- ObjectMgr.cpp:675-679 logs "lists non-existing CreatureDisplayID id (N), this
-- can crash the client." and `continue`s: the model is never added to
-- CreatureTemplate::Models. The display id does not exist in the client, so no
-- world-DB fix can make it renderable. 48 (CreatureID, CreatureDisplayID) pairs.
-- (The paired "does not have any existing display id" lines for templates whose
-- every model row is invalid remain -- that is a content gap, not this row.)
-- 3. conversation_line_template -> Id not in the client ConversationLine DB2
-- (family `conversation_line`).
-- ConversationDataStore.cpp:52-56 logs "has template for non existing
-- ConversationLine (ID: N), skipped" and `continue`s: the row is never inserted
-- into _conversationLineTemplateStore. The referenced line is a client DB2
-- record, unreachable from world SQL. 15 rows. (The family's other class,
-- "has missing template for line ... in Conversation ...", fires because a
-- conversation_template references a line with no template row -> content gap,
-- left alone.)
-- 4. gameobject_addon -> guid not in `gameobject` (owner absent).
-- ObjectMgr.cpp:1392-1396 logs "GameObject (GUID: N) does not exist but has a
-- record in `gameobject_addon`" and `continue`s. 26 rows.
-- 5. spawn_group -> member references a spawn that does not exist (family
-- `spawn_group_members`).
-- ObjectMgr.cpp:2855-2859 logs "Spawn data with ID (type,id) not found, but is
-- listed as a member of spawn group N!" and `continue`s before the member is ever
-- assigned to its group. 78 (spawnType, spawnId) pairs (the family's other class,
-- "already a member of spawn group", is NOT touched -- deleting those would change
-- which group wins).
-- 6. spawn_tracking_state -> spawn is not part of a spawn tracking.
-- ObjectMgr.cpp:11887-1191 logs "has spawn (type,id) with spawn tracking states,
-- but is not part of a spawn tracking. Skipped." and `continue`s: the state rows
-- are never attached to any SpawnMetadata. 7 (SpawnType, SpawnId) pairs.
-- 7. trainer_spell -> ReqSkillLine not in the client SkillLine DB2.
-- ObjectMgr.cpp:9323-9328 logs "references non-existing skill (ReqSkillLine: N)
-- for TrainerId N and SpellId N, ignoring" and `continue`s before the spell is
-- added to spellsByTrainer -- the trainer never offers it. (An UPDATE to
-- ReqSkillLine=0 would instead make the loader ACCEPT the row and teach the spell
-- -> a real behaviour change; only the DELETE is neutral.) 35 (TrainerId, SpellId) pairs.
-- 8. quest_offer_reward.EmoteN -> 0 (family `quest_offer_reward`).
-- QuestDef.cpp:229-234 logs "has non-existing EmoteN (65535) set for quest N.
-- Skipped." and `continue`s: Quest::OfferRewardEmote[i] is left at its
-- zero-initialised value, so persisting 0 is the exact in-memory value.
-- 35 rows
-- 5 rows
-- 3 rows
-- 18 rows
-- 9. npc_text probability/broadcast columns (family `npctext`).
-- ObjectMgr.cpp:6324-6332 zeroes Probability and BroadcastTextID in memory for a
-- non-existing BroadcastText; ObjectMgr.cpp:6334-6338 zeroes Probability when a
-- non-zero probability has no BroadcastTextID. Persisting those values is the
-- loader's own masked value. (The row's "probability sum 0 ... skipped" line
-- remains -- that is a content row, left alone.)
-- 19 rows
-- 1 rows
-- 11 rows

DELETE FROM `areatrigger_teleport` WHERE `ID` IN (4409, 4917, 4919, 4921, 4922, 4923, 4924, 4925, 4927, 4928, 4929, 4930, 4931, 4932, 4933, 4934, 4935, 4936, 4941, 4944);

DELETE FROM `conversation_line_template` WHERE `Id` IN (29350, 29351, 29386, 29440, 29446, 34207, 36302, 36303, 36347, 36369, 36399, 39171, 39173, 39174, 39175);

UPDATE `creature_addon` SET `auras`='' WHERE `guid` IN (126044, 126045, 126046, 126047, 126048, 313891, 314291, 850489, 850490, 850491, 850492, 850493, 850494, 850495, 850496, 850497, 850498, 850499, 850500, 850501, 850502, 850503, 850504, 850505, 850506, 850507, 850508, 850509, 850510, 850511, 850512, 850513, 850514, 850515, 850516, 850517, 850518, 850519, 850520, 850521, 850522, 850523, 850524, 850525, 850526, 850527, 850528, 850529, 850530, 850531, 850532, 850533, 850534, 850535, 850536, 850537, 850538, 850539, 850540, 850541, 850542, 850543, 850544, 850545, 850546, 850547, 850548, 850549, 850550, 850551, 850552, 850553, 850554, 850555, 850556, 850557, 850558, 850559, 850560, 850561, 850562, 850563, 850564, 850565, 850566, 850567, 850568, 850569, 850570, 850571, 850572, 850573, 850574, 850575, 850576, 850577, 850578, 850579, 850580, 850581, 850582, 850583, 850584, 850585, 850586, 850587, 850588, 850589, 850590, 850591, 850592, 850593, 850594, 850595, 850596, 850597, 850598, 850599, 850601, 850602, 850603, 850604, 850605, 9001841, 9001848, 9001850, 9001855, 9001857, 9001858);
UPDATE `creature_addon` SET `auras`='273259' WHERE `guid`=850600;
UPDATE `creature_addon` SET `auras`='12187' WHERE `guid`=3800066;
UPDATE `creature_addon` SET `auras`='448487 448491' WHERE `guid` IN (10002434, 10002446);

UPDATE `creature_template_addon` SET `auras`='12187' WHERE `entry`=15195;
UPDATE `creature_template_addon` SET `auras`='' WHERE `entry` IN (122322, 122403, 122404, 122405, 122407, 122408, 122412, 122413, 122421, 124171, 125981, 135406, 176396, 211631, 211644, 223987);
UPDATE `creature_template_addon` SET `auras`='42459' WHERE `entry`=127911;
UPDATE `creature_template_addon` SET `auras`='424628 422355' WHERE `entry` IN (211289, 211290, 211291);
UPDATE `creature_template_addon` SET `auras`='18950' WHERE `entry`=216328;

DELETE FROM `creature_template_model` WHERE (`CreatureID`, `Idx`) IN ((1823, 0), (1825, 0), (18604, 0), (20267, 0), (21634, 0), (24692, 0), (25537, 0), (25544, 0), (25683, 0), (25704, 0), (26080, 0), (26340, 0), (29229, 0), (29243, 0), (30426, 0), (30427, 0), (30428, 0), (30913, 0), (30926, 0), (30938, 0), (35531, 0), (38168, 0), (38258, 0), (38726, 0), (38736, 0), (39120, 0), (39121, 0), (39122, 0), (40022, 0), (46450, 0), (48968, 0), (49070, 0), (50194, 0), (50195, 0), (50196, 0), (51088, 0), (51467, 0), (52797, 1), (53988, 0), (54174, 1), (54751, 1), (54867, 1), (75917, 0), (80581, 0), (88133, 0), (89833, 0), (118153, 0), (137110, 1));

DELETE FROM `gameobject_addon` WHERE `guid` IN (28517, 35577, 35578, 35579, 35580, 35581, 35582, 35583, 35584, 35585, 35586, 35587, 35588, 35589, 200250, 200263, 200964, 200977, 203081, 203093, 212798, 212816, 216442, 216460, 224826, 224901);

UPDATE `npc_text` SET `Probability0`=0 WHERE `ID` IN (2953, 2955, 2956, 2957, 7114, 8321, 8332, 10128, 11128, 13157, 14330);
UPDATE `npc_text` SET `Probability1`=0, `Probability2`=0, `Probability3`=0, `Probability4`=0, `Probability5`=0, `Probability6`=0, `Probability7`=0 WHERE `ID`=11428;
UPDATE `npc_text` SET `Probability0`=0, `BroadcastTextID0`=0 WHERE `ID` IN (40478, 40479, 40902, 40906, 40918, 40921, 40922, 40923, 40924, 40927, 40928, 40929, 40930, 41264, 41265, 41819, 41828, 42409);
UPDATE `npc_text` SET `Probability0`=0, `Probability1`=0, `BroadcastTextID0`=0, `BroadcastTextID1`=0 WHERE `ID`=41518;
UPDATE `npc_text` SET `Probability5`=0, `BroadcastTextID5`=0 WHERE `ID`=41520;
UPDATE `npc_text` SET `Probability2`=0, `BroadcastTextID2`=0 WHERE `ID`=42410;

UPDATE `quest_offer_reward` SET `Emote1`=0 WHERE `ID` IN (59916, 65287, 65371, 65711, 65761, 65778, 65953, 66262, 66299, 70132, 76323, 76401, 77896, 82700, 82701, 84721, 85876, 86997, 87455, 90872, 91339, 91533, 91535, 91536, 91544, 91550, 91551, 91552, 91553, 91585, 91586, 91587, 91588, 91589, 91963);
UPDATE `quest_offer_reward` SET `Emote3`=0, `Emote4`=0 WHERE `ID` IN (60116, 66055, 66056);
UPDATE `quest_offer_reward` SET `Emote4`=0 WHERE `ID` IN (63892, 63899, 63909, 63910, 63911, 63912, 63914, 63915, 63916, 63917, 63918, 63919, 63920, 63921, 63924);
UPDATE `quest_offer_reward` SET `Emote2`=0 WHERE `ID` IN (64963, 69900, 72708, 84727, 89332);

DELETE FROM `spawn_group` WHERE (`groupId`, `spawnType`, `spawnId`) IN ((2, 0, 275525), (2, 0, 275668), (2, 0, 305537), (2, 0, 305539), (2, 0, 305540), (2, 0, 305542), (2, 0, 305546), (2, 0, 305549), (2, 0, 305550), (2, 0, 305551), (2, 0, 305552), (2, 0, 305563), (2, 0, 305564), (2, 0, 305565), (2, 0, 305568), (2, 0, 305569), (2, 0, 305571), (2, 0, 305572), (2, 0, 305573), (2, 0, 305574), (2, 0, 305575), (2, 0, 305576), (2, 0, 305577), (2, 0, 305578), (2, 0, 305579), (2, 0, 305580), (2, 0, 305581), (2, 0, 305597), (2, 0, 305616), (2, 0, 305626), (2, 0, 305635), (2, 0, 305660), (2, 0, 305675), (2, 0, 305692), (2, 0, 305701), (2, 0, 305711), (2, 0, 305712), (2, 0, 305721), (2, 0, 306002), (2, 0, 306003), (2, 0, 306004), (2, 0, 306005), (2, 0, 306006), (2, 0, 306009), (2, 0, 306010), (2, 0, 306011), (2, 0, 306013), (2, 0, 306021), (2, 0, 306024), (2, 0, 306025), (2, 0, 306027), (2, 0, 306074), (2, 0, 306079), (2, 0, 336536), (2, 0, 336596), (2, 1, 12693), (2, 1, 12694), (2, 1, 204493), (2, 1, 208316), (2, 1, 216854), (2, 1, 218818), (2, 1, 218824), (2, 1, 218833), (2, 1, 218844), (2, 1, 218865), (2, 1, 218909), (2, 1, 218925), (2, 1, 218936), (2, 1, 229457), (128, 0, 1051228), (128, 0, 1051469), (129, 0, 1051229), (215, 0, 291934), (217, 0, 339123), (219, 0, 313406), (270, 0, 137747), (1123, 0, 166919), (1210, 0, 167203));

DELETE FROM `spawn_tracking_state` WHERE `SpawnType`=0 AND (`SpawnId`, `State`) IN ((7000575, 0), (7000575, 1), (7000575, 2), (7000576, 0), (7000576, 1), (7000576, 2), (7000577, 0), (7000577, 1), (7000577, 2), (7000578, 0), (7000578, 1), (7000578, 2), (7000580, 0), (7000580, 1), (7000580, 2), (7000581, 0), (7000581, 1), (7000581, 2), (7000582, 0), (7000582, 1), (7000582, 2));

DELETE FROM `trainer_spell` WHERE `TrainerId`=160 AND `SpellId` IN (3276, 3277, 3278, 3280, 7928, 7929, 7934, 10840, 10841, 10847, 18629, 18630, 27032, 27033, 45545, 45546, 50299, 54254, 54255, 74556, 74557, 74558, 74560, 88893, 102697, 102698, 110408, 201701, 202853, 202854, 211353, 211696, 211926, 212067, 221690);
