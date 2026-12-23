-- phase 3a: let bankers offer the account-wide warband bank.
-- Verbatim from the stefalwow fork's Warband_bank_world.sql: every template that already has
-- UNIT_NPC_FLAG_BANKER (0x20000) also gets UNIT_NPC_FLAG_ACCOUNT_BANKER (0x4), which is what
-- makes the client send CMSG_BANKER_ACTIVATE with PlayerInteractionType::AccountBanker.

UPDATE `creature_template` SET `npcflag`=131077 WHERE `entry` IN (2455, 2456, 2457, 3318, 3320, 5060, 16615, 16616, 16617, 16710, 17631, 17632, 17633, 17773, 18350, 36186, 36463, 43692, 43723, 43724, 43725, 43819, 43820, 43822, 43823, 43824, 43825, 43840);
UPDATE `creature_template` SET `npcflag`=131076 WHERE `entry` IN (2458, 2459, 2460, 2461, 2625, 2996, 3496, 4208, 4209, 4549, 4550, 5099, 7799, 8119, 8123, 8124, 8356, 8357, 13917, 19034, 19246, 19318, 19338, 21732, 21733, 21734, 28343, 28675, 28676, 28677, 29282, 29530, 30604, 30605, 30606, 30607, 30608, 36613, 44770, 44851, 44854, 44856, 45081, 45661, 45662, 46618, 46619, 46620, 46621, 46622, 50252, 63964, 63965, 63966, 63967, 63968, 63969, 63970, 63971, 64023, 64024, 64925, 65596, 85957, 88468, 88469, 88471, 96820, 96821, 96822, 96823, 96825, 96826, 122691, 122692, 124720, 143872, 143873, 144147, 144148, 156479);
UPDATE `creature_template` SET `npcflag`=131079 WHERE `entry` IN (3309, 4155);
UPDATE `creature_template` SET `npcflag`=135302 WHERE `entry`=3683;
UPDATE `creature_template` SET `npcflag`=131078 WHERE `entry` IN (5083, 44852, 44853, 159735);
UPDATE `creature_template` SET `npcflag`=135301 WHERE `entry`=35642;
UPDATE `creature_template` SET `npcflag`=131077, `unit_flags2`=2048 WHERE `entry`=38746;
UPDATE `creature_template` SET `npcflag`=17180000262 WHERE `entry`=79862;
UPDATE `creature_template` SET `faction`=35, `npcflag`=131077 WHERE `entry`=239664;
