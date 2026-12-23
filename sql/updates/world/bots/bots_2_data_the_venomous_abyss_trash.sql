-- The Venomous Abyss (map 3004) trash: hostile faction (16, as the bosses) and SmartAI abilities from the reviewed spawn-recon drafts
-- (Warcraft Logs Normal pulls). Difficulties '14,17': Raid Finder shares the Normal abilities. Stays friendly (35): Zul'jarra 259319, Lady Liadrin 259417,
-- Strongblood Jak'mo 265781, the RP copies 262172 262174 266403 259447 267077 and Gore Rattle 267418.
-- Changes to the draft: repeat floors (Ravenous Hatchling Piercing Bite 3000-7000, Venomfang Seer Poison Bolt 3000-6000); Soulcoiler Axethrower
-- Throw Axe 1299742 targets the action invoker (7, the unit that is aggroed): its effect is TARGET_UNIT_TARGET_ENEMY (target 1, the draft's, cannot hit a unit enemy); the death casts of Corrosive Venom (Toxic Expulsion 1290224)
-- carry cast flag 2 (triggered): a non-triggered cast by a dead caster fails with SPELL_FAILED_CASTER_DEAD.
-- The 13 rows with target type 5 or 6 (random threat-list unit) set target_param2 (playerOnly) 1: a pet on the threat list is a player-controlled NPC and a spell with
-- SPELL_ATTR5_NOT_ON_PLAYER_CONTROLLED_NPC (Shoot 1290574) fails on it with SPELL_FAILED_TARGET_IS_PLAYER_CONTROLLED.

UPDATE `creature_template` SET `faction`=16, `AIName`='SmartAI' WHERE `entry` IN (261477, 261479, 261480, 261484, 261486, 261487, 261488, 261489, 261490, 261491, 261492, 261502, 261503, 261889, 261890, 261892, 261894, 263039, 263594, 266441, 266538, 268376, 268485, 268486, 268495, 269071);
UPDATE `creature_template` SET `faction`=16 WHERE `entry` IN (261893, 266447);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (261477, 261479, 261480, 261484, 261486, 261487, 261488, 261489, 261490, 261491, 261492, 261502, 261503, 261889, 261890, 261892, 261894, 263039, 263594, 266441, 266538, 268376, 268485, 268486, 268495, 269071);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(261477, 0, 0, 0, '14,17', 0, 0, 0, 11500, 15500, 22000, 11, 1290138, 0, 1, 0, 0, 'Venomfang Juggernaut - In Combat - Cast \'Rending Slash\' (normal logs n 107 casts/95 units; db2,wcl,wowhead)'),
(261477, 0, 1, 0, '14,17', 0, 1, 4000, 21500, 0, 0, 11, 1290140, 0, 1, 0, 0, 'Venomfang Juggernaut - In Combat - Cast \'Enrage\' (normal logs n 95 casts/95 units; db2,wcl,wowhead)'),
(261477, 0, 2, 0, '14,17', 0, 0, 0, 9500, 19500, 27500, 11, 1303951, 0, 1, 0, 0, 'Venomfang Juggernaut - In Combat - Cast \'Savage Bellow\' (normal logs n 111 casts/95 units; db2,wcl,wowhead)'),
(261479, 0, 0, 0, '14,17', 0, 0, 0, 24000, 33000, 42500, 11, 1290198, 0, 26, 40, 0, 'Venomfang Infuser - In Combat - Cast \'Toxin Infusion\' (normal logs n 73 casts/62 units; db2,wcl,wowhead)'),
(261480, 0, 0, 0, '14,17', 0, 0, 0, 0, 3500, 7000, 11, 1290774, 0, 6, 0, 1, 'Lurking Venomspitter - In Combat - Cast \'Venom Burst\' (normal logs n 8 casts/2 units; db2,wcl,wowhead)'),
(261484, 0, 0, 0, '14,17', 0, 0, 0, 5000, 3000, 7000, 11, 1290565, 0, 6, 0, 1, 'Ravenous Hatchling - In Combat - Cast \'Piercing Bite\' (normal logs n 274 casts/102 units; db2,wcl,wowhead)'),
(261486, 0, 0, 0, '14,17', 0, 0, 0, 30000, 16000, 23500, 11, 1290573, 0, 1, 0, 0, 'Venomfang Tracker - In Combat - Cast \'Barrage\' (normal logs n 37 casts/25 units; db2,wcl,wowhead)'),
(261486, 0, 1, 0, '14,17', 0, 0, 0, 0, 2000, 5000, 11, 1290574, 0, 6, 0, 1, 'Venomfang Tracker - In Combat - Cast \'Shoot\' (normal logs n 351 casts/34 units; db2,wcl,wowhead)'),
(261487, 0, 0, 0, '14,17', 0, 0, 3500, 18000, 18000, 48500, 11, 1290552, 0, 1, 0, 0, 'Thunderous Amazard - In Combat - Cast \'Reverberating Roar\' (normal logs n 10 casts/5 units; db2,wcl,wowhead)'),
(261488, 0, 0, 0, '14,17', 0, 0, 4000, 7500, 18000, 27500, 11, 1299461, 0, 1, 0, 0, 'Writhing Behemoth - In Combat - Cast \'Tail Whip\' (normal logs n 49 casts/37 units; db2,wcl,wowhead)'),
(261488, 0, 1, 0, '14,17', 4, 0, 0, 0, 0, 0, 11, 1299463, 0, 1, 0, 0, 'Writhing Behemoth - On Aggro - Cast \'Corrosive Effluvium\' (normal logs n 36 casts/36 units; db2,wcl,wowhead)'),
(261489, 0, 0, 0, '14,17', 0, 0, 2000, 6500, 15000, 24500, 11, 1290570, 0, 2, 0, 0, 'Venomous Skyfiend - In Combat - Cast \'Double Bite\' (normal logs n 11 casts/5 units; db2,wcl,wowhead)'),
(261489, 0, 1, 0, '14,17', 0, 0, 7000, 10000, 27000, 27500, 11, 1306074, 0, 1, 0, 0, 'Venomous Skyfiend - In Combat - Cast \'Savage Wingburst\' (normal logs n 8 casts/5 units; db2,wcl,wowhead)'),
(261490, 0, 0, 0, '14,17', 0, 0, 0, 0, 3000, 6000, 11, 1290147, 0, 6, 0, 1, 'Venomfang Seer - In Combat - Cast \'Poison Bolt\' (normal logs n 390 casts/83 units; db2,wcl,wowhead)'),
(261490, 0, 1, 0, '14,17', 0, 0, 0, 14500, 19000, 27500, 11, 1297029, 0, 1, 0, 0, 'Venomfang Seer - In Combat - Cast \'Serpent Ward\' (normal logs n 75 casts/60 units; db2,wcl,wowhead)'),
(261491, 0, 0, 0, '14,17', 0, 0, 0, 0, 2500, 6500, 11, 1290147, 0, 5, 0, 1, 'Noxiss Venomcrest - In Combat - Cast \'Poison Bolt\' (normal logs n 22 casts/5 units; db2,wcl,wowhead)'),
(261491, 0, 1, 0, '14,17', 0, 1, 5000, 6500, 0, 0, 11, 1301686, 0, 1, 0, 0, 'Noxiss Venomcrest - In Combat - Cast \'Harvest Blood\' (normal logs n 5 casts/5 units; db2,wcl,wowhead)'),
(261492, 0, 0, 0, '14,17', 0, 1, 4000, 6000, 0, 0, 11, 1303333, 0, 2, 0, 0, 'Gorefang the Reaver - In Combat - Cast \'Gore\' (normal logs n 6 casts/6 units; db2,wcl,wowhead)'),
(261492, 0, 1, 0, '14,17', 0, 1, 14500, 15500, 0, 0, 11, 1303342, 0, 1, 0, 0, 'Gorefang the Reaver - In Combat - Cast \'Skullsplit\' (normal logs n 5 casts/5 units; db2,wcl,wowhead)'),
(261492, 0, 2, 0, '14,17', 0, 1, 9500, 10500, 0, 0, 11, 1303357, 0, 1, 0, 0, 'Gorefang the Reaver - In Combat - Cast \'Impale\' (normal logs n 6 casts/6 units; db2,wcl,wowhead)'),
(261502, 0, 0, 0, '14,17', 6, 0, 0, 0, 0, 0, 11, 1290224, 2, 1, 0, 0, 'Corrosive Venom - On Death - Cast \'Toxic Expulsion\' (normal logs n 117 casts/117 units; db2,wcl,wowhead)'),
(261503, 0, 0, 0, '14,17', 0, 0, 12500, 14500, 34000, 34000, 11, 1290578, 0, 1, 0, 0, 'Frightmaw - In Combat - Cast \'Massive Stomp\' (normal logs n 6 casts/5 units; db2,wcl,wowhead)'),
(261503, 0, 1, 0, '14,17', 0, 0, 3500, 5500, 33000, 33000, 11, 1290735, 0, 1, 0, 0, 'Frightmaw - In Combat - Cast \'Terrifying Roar\' (normal logs n 6 casts/5 units; db2,wcl,wowhead)'),
(261889, 0, 0, 0, '14,17', 0, 1, 6000, 10000, 0, 0, 11, 1298401, 0, 1, 0, 0, 'Vigilant Protector - In Combat - Cast \'Bulwark of the Protector\' (normal logs n 20 casts/20 units; db2,wcl,wowhead)'),
(261889, 0, 1, 0, '14,17', 0, 0, 500, 16000, 20500, 23500, 11, 1299468, 0, 5, 0, 1, 'Vigilant Protector - In Combat - Cast \'Shield Bash\' (normal logs n 22 casts/19 units; db2,wcl,wowhead)'),
(261890, 0, 0, 0, '14,17', 0, 0, 0, 0, 2500, 10000, 11, 1299465, 0, 6, 0, 1, 'Soulcoiler Revenant - In Combat - Cast \'Spirit Bolt\' (normal logs n 87 casts/30 units; db2,wcl,wowhead)'),
(261890, 0, 1, 0, '14,17', 0, 0, 6500, 13500, 40000, 40000, 11, 1299466, 0, 1, 0, 0, 'Soulcoiler Revenant - In Combat - Cast \'Necrotic Anguish\' (normal logs n 29 casts/28 units; db2,wcl,wowhead)'),
(261892, 0, 0, 0, '14,17', 0, 0, 0, 0, 2500, 10000, 11, 1299465, 0, 6, 0, 1, 'Soulcoiler Oracle - In Combat - Cast \'Spirit Bolt\' (normal logs n 16 casts/16 units; db2,wcl,wowhead; edited)'),
(261894, 0, 0, 0, '14,17', 4, 0, 0, 0, 0, 0, 11, 1299742, 0, 7, 0, 0, 'Soulcoiler Axethrower - On Aggro - Cast \'Throw Axe\' (normal logs n 16 casts/16 units; db2,wcl,wowhead)'),
(263039, 0, 0, 0, '14,17', 0, 0, 0, 8000, 15500, 19000, 11, 1302106, 0, 1, 0, 0, 'Venomfang Assassin - In Combat - Cast \'Fan of Knives\' (normal logs n 89 casts/76 units; db2,wcl,wowhead)'),
(263594, 0, 0, 0, '14,17', 0, 0, 0, 2000, 2500, 6000, 11, 1290147, 0, 6, 0, 1, 'Venomweaver Vexhiss - In Combat - Cast \'Poison Bolt\' (normal logs n 23 casts/6 units; db2,wcl,wowhead)'),
(266441, 0, 0, 0, '14,17', 0, 0, 0, 0, 1000, 3000, 11, 1297026, 0, 6, 0, 1, 'Serpent Ward - In Combat - Cast \'Flame Spit\' (normal logs n 215 casts/58 units; db2,wcl,wowhead)'),
(266538, 0, 0, 0, '14,17', 0, 0, 0, 3000, 15500, 15500, 11, 1303992, 0, 1, 0, 0, 'Shriekcoil - In Combat - Cast \'Toxic Regurgitation\' (normal logs n 6 casts/5 units; db2,wcl,wowhead)'),
(266538, 0, 1, 0, '14,17', 0, 1, 4500, 8000, 0, 0, 11, 1304373, 0, 1, 0, 0, 'Shriekcoil - In Combat - Cast \'Noxious Shriek\' (normal logs n 5 casts/5 units; db2,wcl,wowhead)'),
(268376, 0, 0, 0, '14,17', 0, 0, 0, 0, 6000, 10000, 11, 1301397, 0, 6, 0, 1, 'Venomfang Acolyte - In Combat - Cast \'Exsanguinate\' (normal logs n 68 casts/18 units; db2,wcl,wowhead)'),
(268485, 0, 0, 0, '14,17', 0, 0, 4500, 5000, 3500, 7000, 11, 1290147, 0, 6, 0, 1, 'Venomfang Venomcaller - In Combat - Cast \'Poison Bolt\' (normal logs n 8 casts/5 units; db2,wcl,wowhead)'),
(268485, 0, 1, 0, '14,17', 4, 0, 0, 0, 0, 0, 11, 1301497, 0, 1, 0, 0, 'Venomfang Venomcaller - On Aggro - Cast \'Toxigenesis\' (normal logs n 5 casts/5 units; db2,wcl,wowhead)'),
(268486, 0, 0, 0, '14,17', 0, 0, 4500, 4500, 3500, 8000, 11, 1290147, 0, 2, 0, 0, 'Venomfang Venomcaller - In Combat - Cast \'Poison Bolt\' (normal logs n 9 casts/5 units; db2,wcl,wowhead)'),
(268486, 0, 1, 0, '14,17', 4, 0, 0, 0, 0, 0, 11, 1301497, 0, 1, 0, 0, 'Venomfang Venomcaller - On Aggro - Cast \'Toxigenesis\' (normal logs n 5 casts/5 units; db2,wcl,wowhead)'),
(268495, 0, 0, 0, '14,17', 6, 0, 0, 0, 0, 0, 11, 1290224, 2, 1, 0, 0, 'Corrosive Venom - On Death - Cast \'Toxic Expulsion\' (normal logs n 66 casts/66 units; db2,wcl,wowhead)'),
(269071, 0, 0, 0, '14,17', 0, 0, 0, 0, 500, 3500, 11, 1303375, 0, 6, 0, 1, 'Hatchling of Vexhul - In Combat - Cast \'Spew Venom\' (normal logs n 202 casts/58 units; db2,wcl,wowhead)');
