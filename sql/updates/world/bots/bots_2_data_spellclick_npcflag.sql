-- set UNIT_NPC_FLAG_SPELLCLICK on spawned templates with npc_spellclick_spells rows.
-- Classifier: docs/evidence/spellclick531/census.sql; exceptions: exceptions.tsv. Idempotent (OR).
-- group 2: gated (conditions type 18 hide it per viewer) (33)
-- group 3: ungated, specific click spell (118)
-- group 4: ride-only (46598), audited player mounts (3)

UPDATE `creature_template` SET `npcflag`=16777216 WHERE `entry` IN (25596, 25765, 26191, 26200, 26503, 27131, 27213, 27496, 27661, 27761, 28054, 28202, 28605, 28607, 29152, 29433, 29555, 29708, 29857, 30013, 30165, 30337, 33778, 34146, 34150, 34151, 35111, 36437, 36459, 36917, 37807, 38150, 38377, 38412, 38424, 38526, 39456, 39592, 39619, 41445, 41848, 42175, 42716, 42801, 42947, 42949, 42951, 42954, 42956, 42958, 42960, 43747, 44126, 44427, 44578, 44579, 44580, 45191, 46411, 46892, 46895, 47038, 49680, 50262, 50635, 50636, 50638, 50643, 51396, 51397, 51551, 53088, 53517, 54348, 54367, 55549, 57882, 59359, 61788, 105794);
UPDATE `creature_template` SET `npcflag`=16777216, `unit_flags3`=0 WHERE `entry` IN (25743, 25762, 26523, 27714, 33793, 33798, 42673, 49135, 61680, 71051, 180852, 247572);
UPDATE `creature_template` SET `npcflag`=16777216, `unit_flags`=0 WHERE `entry` IN (26477, 49208);
UPDATE `creature_template` SET `npcflag`=16777216, `unit_flags2`=2048 WHERE `entry` IN (26572, 27587, 30272, 30500, 31137, 37968, 39140, 39867, 42644, 43984, 47241, 47316, 48520, 49910, 50426);
UPDATE `creature_template` SET `npcflag`=16777216, `unit_flags`=768 WHERE `entry`=43115;
UPDATE `creature_template` SET `npcflag`=16777216, `unit_flags2`=67584 WHERE `entry`=43952;
UPDATE `creature_template` SET `npcflag`=16777216, `unit_flags2`=2048, `unit_flags3`=0 WHERE `entry` IN (45435, 50268, 58662);
UPDATE `creature_template` SET `npcflag`=16777216, `unit_flags`=768, `unit_flags3`=0 WHERE `entry`=46100;
UPDATE `creature_template` SET `npcflag`=16777216, `unit_flags2`=67110912, `unit_flags3`=0 WHERE `entry`=71047;
UPDATE `creature_template` SET `npcflag`=16777216, `unit_flags2`=0 WHERE `entry`=102263;
UPDATE `creature_template` SET `npcflag`=16777216, `unit_flags3`=16777216 WHERE `entry` IN (119314, 133220, 207684);
