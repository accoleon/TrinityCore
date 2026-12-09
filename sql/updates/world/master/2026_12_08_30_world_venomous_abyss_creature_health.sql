-- The Venomous Abyss (map 3004): every creature with a retail health reading (Warcraft Logs) at the retail health of
-- each difficulty. Each row copies the creature's DifficultyID 0 row; HealthModifier = retail health / the expected
-- creature health per HealthModifier unit at level 90 under that difficulty's content tuning, and ContentTuningID
-- carries the map difficulty's tuning (MapDifficulty 6202-6205), which the creature used through the fallback before
-- it had its own row (Creature::ApplyLevelScaling). Normal and Heroic hold the 10-player health: the instance scales
-- it by the players inside (InstanceMap::GetGroupSizeHealthFactor). Raid Finder and Mythic hold the fixed-size health.
-- A creature without a reading at a difficulty keeps the row it had. Supersedes the raid finder boss rows of
-- 2026_12_08_29_world_venomous_abyss_raid_finder_boss_health.sql.

-- Raid Finder (DifficultyID 17, ContentTuningID 7360): 185261.2344 health per HealthModifier unit.
DELETE FROM `creature_template_difficulty` WHERE `DifficultyID` = 17 AND `Entry` IN (218356, 253169, 253172, 257347, 257361, 257368, 257758, 257911, 258557, 258558, 258940, 259181, 259555, 259854, 259927, 260766, 260905, 261477, 261479, 261480, 261483, 261484, 261486, 261487, 261488, 261489, 261490, 261491, 261492, 261502, 261503, 261509, 261835, 261843, 261848, 261874, 261889, 261890, 261915, 263039, 263050, 263535, 263594, 264023, 264045, 266403, 266441, 266447, 266538, 267460, 268376, 268495, 268956, 269071, 269200);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `LevelScalingDeltaMin`, `LevelScalingDeltaMax`, `ContentTuningID`,
    `HealthScalingExpansion`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`, `CreatureDifficultyID`, `TypeFlags`,
    `TypeFlags2`, `TypeFlags3`, `LootID`, `PickPocketLootID`, `SkinLootID`, `GoldMin`, `GoldMax`, `StaticFlags1`, `StaticFlags2`,
    `StaticFlags3`, `StaticFlags4`, `StaticFlags5`, `StaticFlags6`, `StaticFlags7`, `StaticFlags8`, `VerifiedBuild`)
SELECT d.`Entry`, 17, d.`LevelScalingDeltaMin`, d.`LevelScalingDeltaMax`, 7360,
    d.`HealthScalingExpansion`,
    CASE d.`Entry`
        WHEN 218356 THEN 8.36656414e-05 -- Swarming Hatchling 16
        WHEN 253169 THEN 8.36656414e-05 -- Slithering Hatchling 16
        WHEN 253172 THEN 8.36656414e-05 -- Frog 16
        WHEN 257347 THEN 2317.4967 -- Sszorak 429342300
        WHEN 257361 THEN 1441.99795 -- Vexhul 267146320
        WHEN 257368 THEN 1441.99795 -- Ithraz 267146320
        WHEN 257758 THEN 2093.67068 -- Ulatek 387876015
        WHEN 257911 THEN 713.158238 -- Zuljan 132120576
        WHEN 258557 THEN 859.964126 -- Breath of Ulatek 159318016
        WHEN 258558 THEN 859.964126 -- Blood of Ulatek 159318016
        WHEN 258940 THEN 8.36656414e-05 -- Pale Leechling 16
        WHEN 259181 THEN 1702.68399 -- Vashnik 315441338
        WHEN 259555 THEN 2137.24696 -- Gore Rattle 395949010
        WHEN 259854 THEN 592.249155 -- Hex Lord Malacrass 109720810
        WHEN 259927 THEN 1203.81079 -- Nekzali the Soulcoiler 223019473
        WHEN 260766 THEN 31.1574546 -- Venom Coagulation 5772269
        WHEN 260905 THEN 15.1349661 -- Burning Venom 2803923
        WHEN 261477 THEN 75.6748412 -- Venomfang Juggernaut 14019615
        WHEN 261479 THEN 50.4498933 -- Venomfang Infuser 9346410
        WHEN 261480 THEN 51.4999241 -- Lurking Venomspitter 9540940
        WHEN 261483 THEN 33.8449407 -- Insatiable Wind Serpent 6270156
        WHEN 261484 THEN 12.0874694 -- Ravenous Hatchling 2239340
        WHEN 261486 THEN 43.2249279 -- Venomfang Tracker 8007904
        WHEN 261487 THEN 81.9998828 -- Thunderous Amazard 15191400
        WHEN 261488 THEN 111.149694 -- Writhing Behemoth 20591730
        WHEN 261489 THEN 91.449782 -- Venomous Skyfiend 16942100
        WHEN 261490 THEN 30.874913 -- Venomfang Seer 5719925
        WHEN 261491 THEN 126.124737 -- Noxiss Venomcrest 23366025
        WHEN 261492 THEN 138.749802 -- Gorefang the Reaver 25704960
        WHEN 261502 THEN 7.48873074 -- Corrosive Venom 1387372
        WHEN 261503 THEN 151.349685 -- Frightmaw 28039230
        WHEN 261509 THEN 10.2999827 -- Restless Amani 1908188
        WHEN 261835 THEN 2317.4967 -- First Mate Nema 429342300
        WHEN 261843 THEN 2317.4967 -- Scrollsage Epu 429342300
        WHEN 261848 THEN 2317.4967 -- Trader Gebbo 429342300
        WHEN 261874 THEN 12.6124686 -- Blightscale Rawling 2336602
        WHEN 261889 THEN 75.6748412 -- Vigilant Protector 14019615
        WHEN 261890 THEN 58.0198633 -- Soulcoiler Revenant 10748832
        WHEN 261915 THEN 7.56748439 -- Blightscale Viper 1401962
        WHEN 263039 THEN 30.874913 -- Venomfang Assassin 5719925
        WHEN 263050 THEN 231.749668 -- Echo of Jawae 42934230
        WHEN 263535 THEN 5.53798264 -- Blightscale Clutch 1025974
        WHEN 263594 THEN 115.874832 -- Venomweaver Vexhiss 21467115
        WHEN 264023 THEN 12.874979 -- Spawn of Vexhul 2385235
        WHEN 264045 THEN 83.2423229 -- Doomscale Warden 15421576
        WHEN 266403 THEN 1702.68399 -- Vashnik 315441338
        WHEN 266441 THEN 2.57499364 -- Serpent Ward 477047
        WHEN 266447 THEN 33.8449192 -- Insatiable Wind Serpent 6270152
        WHEN 266538 THEN 151.349685 -- Shriekcoil 28039230
        WHEN 267460 THEN 2093.67068 -- Venomous Heart 387876015
        WHEN 268376 THEN 51.4999241 -- Venomfang Acolyte 9540940
        WHEN 268495 THEN 6.7799802 -- Corrosive Venom 1256068
        WHEN 268956 THEN 2093.67068 -- Ulatek 387876015
        WHEN 269071 THEN 24.6999299 -- Hatchling of Vexhul 4575940
        WHEN 269200 THEN 252.249477 -- Weakened Doomscale 46732050
    END,
    d.`ManaModifier`, d.`ArmorModifier`, d.`DamageModifier`, d.`CreatureDifficultyID`, d.`TypeFlags`,
    d.`TypeFlags2`, d.`TypeFlags3`, d.`LootID`, d.`PickPocketLootID`, d.`SkinLootID`, d.`GoldMin`, d.`GoldMax`, d.`StaticFlags1`, d.`StaticFlags2`,
    d.`StaticFlags3`, d.`StaticFlags4`, d.`StaticFlags5`, d.`StaticFlags6`, d.`StaticFlags7`, d.`StaticFlags8`, d.`VerifiedBuild`
  FROM `creature_template_difficulty` d
 WHERE d.`DifficultyID` = 0 AND d.`Entry` IN (218356, 253169, 253172, 257347, 257361, 257368, 257758, 257911, 258557, 258558, 258940, 259181, 259555, 259854, 259927, 260766, 260905, 261477, 261479, 261480, 261483, 261484, 261486, 261487, 261488, 261489, 261490, 261491, 261492, 261502, 261503, 261509, 261835, 261843, 261848, 261874, 261889, 261890, 261915, 263039, 263050, 263535, 263594, 264023, 264045, 266403, 266441, 266447, 266538, 267460, 268376, 268495, 268956, 269071, 269200);

-- Normal (DifficultyID 14, ContentTuningID 7359): 277896.2188 health per HealthModifier unit.
DELETE FROM `creature_template_difficulty` WHERE `DifficultyID` = 14 AND `Entry` IN (218356, 253169, 253172, 257347, 257361, 257368, 257758, 257911, 258557, 258558, 258940, 259181, 259408, 259555, 259854, 259927, 260766, 260905, 261477, 261479, 261480, 261483, 261484, 261486, 261487, 261488, 261489, 261490, 261491, 261492, 261502, 261503, 261509, 261678, 261679, 261835, 261843, 261848, 261874, 261889, 261890, 261915, 263039, 263050, 263535, 263594, 264023, 264045, 266403, 266441, 266447, 266538, 268376, 268404, 268486, 268495, 268956, 269071, 269200);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `LevelScalingDeltaMin`, `LevelScalingDeltaMax`, `ContentTuningID`,
    `HealthScalingExpansion`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`, `CreatureDifficultyID`, `TypeFlags`,
    `TypeFlags2`, `TypeFlags3`, `LootID`, `PickPocketLootID`, `SkinLootID`, `GoldMin`, `GoldMax`, `StaticFlags1`, `StaticFlags2`,
    `StaticFlags3`, `StaticFlags4`, `StaticFlags5`, `StaticFlags6`, `StaticFlags7`, `StaticFlags8`, `VerifiedBuild`)
SELECT d.`Entry`, 14, d.`LevelScalingDeltaMin`, d.`LevelScalingDeltaMax`, 7359,
    d.`HealthScalingExpansion`,
    CASE d.`Entry`
        WHEN 218356 THEN 5.57762177e-05 -- Swarming Hatchling 16
        WHEN 253169 THEN 5.57762177e-05 -- Slithering Hatchling 16
        WHEN 253172 THEN 5.57762177e-05 -- Frog 16
        WHEN 257347 THEN 947.990094 -- Sszorak 263442863
        WHEN 257361 THEN 699.998972 -- Vexhul 194527068
        WHEN 257368 THEN 699.998972 -- Ithraz 194527068
        WHEN 257758 THEN 829.998751 -- Ulatek 230653515
        WHEN 257911 THEN 266.045356 -- Zuljan 73932999
        WHEN 258557 THEN 357.499717 -- Breath of Ulatek 99347820
        WHEN 258558 THEN 357.499717 -- Blood of Ulatek 99347820
        WHEN 258940 THEN 5.57762177e-05 -- Pale Leechling 16
        WHEN 259181 THEN 674.998995 -- Vashnik 187579669
        WHEN 259408 THEN 7.99998471 -- Clotting Venom 2223166
        WHEN 259555 THEN 829.998827 -- Gore Rattle 230653536
        WHEN 259854 THEN 179.580621 -- Hex Lord Malacrass 49904776
        WHEN 259927 THEN 549.999115 -- Nekzali the Soulcoiler 152842675
        WHEN 260766 THEN 12.0999793 -- Venom Coagulation 3362539
        WHEN 260905 THEN 5.99998988 -- Burning Venom 1667375
        WHEN 261477 THEN 29.9999458 -- Venomfang Juggernaut 8336872
        WHEN 261479 THEN 19.9999645 -- Venomfang Infuser 5557915
        WHEN 261480 THEN 19.9999537 -- Lurking Venomspitter 5557912
        WHEN 261483 THEN 13.9999764 -- Insatiable Wind Serpent 3890541
        WHEN 261484 THEN 4.99999067 -- Ravenous Hatchling 1389479
        WHEN 261486 THEN 17.4999736 -- Venomfang Tracker 4863177
        WHEN 261487 THEN 39.9999379 -- Thunderous Amazard 11115832
        WHEN 261488 THEN 44.9999268 -- Writhing Behemoth 12505310
        WHEN 261489 THEN 39.9999379 -- Venomous Skyfiend 11115832
        WHEN 261490 THEN 12.4999776 -- Venomfang Seer 3473697
        WHEN 261491 THEN 49.9999193 -- Noxiss Venomcrest 13894789
        WHEN 261492 THEN 59.9999078 -- Gorefang the Reaver 16673748
        WHEN 261502 THEN 2.99999224 -- Corrosive Venom 833687
        WHEN 261503 THEN 59.9999078 -- Frightmaw 16673748
        WHEN 261509 THEN 3.99999145 -- Restless Amani 1111583
        WHEN 261678 THEN 4.49999106 -- Clotting Venom 1250531
        WHEN 261679 THEN 2.99999224 -- Clotting Venom 833687
        WHEN 261835 THEN 374.99944 -- First Mate Nema 104210927
        WHEN 261843 THEN 346.999441 -- Scrollsage Epu 96429833
        WHEN 261848 THEN 317.999525 -- Trader Gebbo 88370866
        WHEN 261874 THEN 4.99999067 -- Blightscale Rawling 1389479
        WHEN 261889 THEN 29.999953 -- Vigilant Protector 8336874
        WHEN 261890 THEN 23.9999757 -- Soulcoiler Revenant 6669503
        WHEN 261915 THEN 2.99999584 -- Blightscale Viper 833688
        WHEN 263039 THEN 12.4999776 -- Venomfang Assassin 3473697
        WHEN 263050 THEN 89.999841 -- Echo of Jawae 25010616
        WHEN 263535 THEN 2.05619027 -- Blightscale Clutch 571408
        WHEN 263594 THEN 44.9999304 -- Venomweaver Vexhiss 12505311
        WHEN 264023 THEN 4.99999067 -- Spawn of Vexhul 1389479
        WHEN 264045 THEN 32.999947 -- Doomscale Warden 9170561
        WHEN 266403 THEN 674.998995 -- Vashnik 187579669
        WHEN 266441 THEN 0.999997414 -- Serpent Ward 277896
        WHEN 266447 THEN 13.9999764 -- Insatiable Wind Serpent 3890541
        WHEN 266538 THEN 59.9999006 -- Shriekcoil 16673746
        WHEN 268376 THEN 19.9999645 -- Venomfang Acolyte 5557915
        WHEN 268404 THEN 14.9999756 -- Solidified Snake Venom 4168437
        WHEN 268486 THEN 28.776669 -- Venomfang Venomcaller 7996928
        WHEN 268495 THEN 2.99999224 -- Corrosive Venom 833687
        WHEN 268956 THEN 829.998751 -- Ulatek 230653515
        WHEN 269071 THEN 9.99998313 -- Hatchling of Vexhul 2778958
        WHEN 269200 THEN 99.9998799 -- Weakened Doomscale 27789589
    END,
    d.`ManaModifier`, d.`ArmorModifier`, d.`DamageModifier`, d.`CreatureDifficultyID`, d.`TypeFlags`,
    d.`TypeFlags2`, d.`TypeFlags3`, d.`LootID`, d.`PickPocketLootID`, d.`SkinLootID`, d.`GoldMin`, d.`GoldMax`, d.`StaticFlags1`, d.`StaticFlags2`,
    d.`StaticFlags3`, d.`StaticFlags4`, d.`StaticFlags5`, d.`StaticFlags6`, d.`StaticFlags7`, d.`StaticFlags8`, d.`VerifiedBuild`
  FROM `creature_template_difficulty` d
 WHERE d.`DifficultyID` = 0 AND d.`Entry` IN (218356, 253169, 253172, 257347, 257361, 257368, 257758, 257911, 258557, 258558, 258940, 259181, 259408, 259555, 259854, 259927, 260766, 260905, 261477, 261479, 261480, 261483, 261484, 261486, 261487, 261488, 261489, 261490, 261491, 261492, 261502, 261503, 261509, 261678, 261679, 261835, 261843, 261848, 261874, 261889, 261890, 261915, 263039, 263050, 263535, 263594, 264023, 264045, 266403, 266441, 266447, 266538, 268376, 268404, 268486, 268495, 268956, 269071, 269200);

-- Heroic (DifficultyID 15, ContentTuningID 7363): 352754.1875 health per HealthModifier unit.
DELETE FROM `creature_template_difficulty` WHERE `DifficultyID` = 15 AND `Entry` IN (218356, 253169, 253172, 257347, 257361, 257368, 257758, 257911, 258557, 258558, 258940, 259181, 259555, 259854, 259927, 260474, 260766, 260905, 261477, 261479, 261480, 261483, 261484, 261486, 261487, 261488, 261489, 261490, 261491, 261492, 261502, 261503, 261521, 261835, 261843, 261848, 261874, 261889, 261890, 261915, 263039, 263050, 263535, 263594, 263900, 264023, 264045, 266403, 266441, 266447, 266538, 267460, 268376, 268486, 268495, 268956, 269071, 269200, 273577);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `LevelScalingDeltaMin`, `LevelScalingDeltaMax`, `ContentTuningID`,
    `HealthScalingExpansion`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`, `CreatureDifficultyID`, `TypeFlags`,
    `TypeFlags2`, `TypeFlags3`, `LootID`, `PickPocketLootID`, `SkinLootID`, `GoldMin`, `GoldMax`, `StaticFlags1`, `StaticFlags2`,
    `StaticFlags3`, `StaticFlags4`, `StaticFlags5`, `StaticFlags6`, `StaticFlags7`, `StaticFlags8`, `VerifiedBuild`)
SELECT d.`Entry`, 15, d.`LevelScalingDeltaMin`, d.`LevelScalingDeltaMax`, 7363,
    d.`HealthScalingExpansion`,
    CASE d.`Entry`
        WHEN 218356 THEN 4.39399461e-05 -- Swarming Hatchling 16
        WHEN 253169 THEN 4.39399461e-05 -- Slithering Hatchling 16
        WHEN 253172 THEN 4.39399461e-05 -- Frog 16
        WHEN 257347 THEN 899.22074 -- Sszorak 317203882
        WHEN 257361 THEN 774.999303 -- Vexhul 273384250
        WHEN 257368 THEN 774.999303 -- Ithraz 273384250
        WHEN 257758 THEN 1519.99785 -- Ulatek 536185607
        WHEN 257911 THEN 389.174973 -- Zuljan 137283102
        WHEN 258557 THEN 395.999788 -- Breath of Ulatek 139690584
        WHEN 258558 THEN 395.999788 -- Blood of Ulatek 139690584
        WHEN 258940 THEN 4.39399461e-05 -- Pale Leechling 16
        WHEN 259181 THEN 879.99868 -- Vashnik 310423220
        WHEN 259555 THEN 1519.99772 -- Gore Rattle 536185561
        WHEN 259854 THEN 195.338303 -- Hex Lord Malacrass 68906405
        WHEN 259927 THEN 689.999215 -- Nekzali the Soulcoiler 243400113
        WHEN 260474 THEN 0.999998051 -- Axegrinder 352754
        WHEN 260766 THEN 17.5999768 -- Venom Coagulation 6208466
        WHEN 260905 THEN 7.24999048 -- Burning Venom 2557465
        WHEN 261477 THEN 29.999977 -- Venomfang Juggernaut 10582618
        WHEN 261479 THEN 19.9999709 -- Venomfang Infuser 7055074
        WHEN 261480 THEN 18.6229129 -- Lurking Venomspitter 6569311
        WHEN 261483 THEN 13.9999855 -- Insatiable Wind Serpent 4938554
        WHEN 261484 THEN 4.99999026 -- Ravenous Hatchling 1763768
        WHEN 261486 THEN 17.4999779 -- Venomfang Tracker 6173191
        WHEN 261487 THEN 39.9999773 -- Thunderous Amazard 14110160
        WHEN 261488 THEN 44.9999378 -- Writhing Behemoth 15873917
        WHEN 261489 THEN 39.9999518 -- Venomous Skyfiend 14110151
        WHEN 261490 THEN 12.4999863 -- Venomfang Seer 4409423
        WHEN 261491 THEN 49.9999323 -- Noxiss Venomcrest 17637686
        WHEN 261492 THEN 59.9999128 -- Gorefang the Reaver 21165221
        WHEN 261502 THEN 2.99999415 -- Corrosive Venom 1058261
        WHEN 261503 THEN 59.9999468 -- Frightmaw 21165233
        WHEN 261521 THEN 13.8793009 -- Spiteful Soulcoiler 4895982
        WHEN 261835 THEN 374.999581 -- First Mate Nema 132282673
        WHEN 261843 THEN 346.999613 -- Scrollsage Epu 122405567
        WHEN 261848 THEN 317.999654 -- Trader Gebbo 112175710
        WHEN 261874 THEN 8.99998529 -- Blightscale Rawling 3174783
        WHEN 261889 THEN 29.9999486 -- Vigilant Protector 10582608
        WHEN 261890 THEN 23.9999575 -- Soulcoiler Revenant 8466086
        WHEN 261915 THEN 9.99998476 -- Blightscale Viper 3527537
        WHEN 263039 THEN 12.4999919 -- Venomfang Assassin 4409425
        WHEN 263050 THEN 99.9998746 -- Echo of Jawae 35275375
        WHEN 263535 THEN 3.8985292 -- Blightscale Clutch 1375223
        WHEN 263594 THEN 44.9999492 -- Venomweaver Vexhiss 15873921
        WHEN 263900 THEN 224.999525 -- Ravenous Doomscale 79369525
        WHEN 264023 THEN 8.99999096 -- Spawn of Vexhul 3174785
        WHEN 264045 THEN 44.9999435 -- Doomscale Warden 15873919
        WHEN 266403 THEN 879.99868 -- Vashnik 310423220
        WHEN 266441 THEN 0.999998051 -- Serpent Ward 352754
        WHEN 266447 THEN 13.9999826 -- Insatiable Wind Serpent 4938553
        WHEN 266538 THEN 59.9999157 -- Shriekcoil 21165222
        WHEN 267460 THEN 1519.99772 -- Venomous Heart 536185561
        WHEN 268376 THEN 19.9999738 -- Venomfang Acolyte 7055075
        WHEN 268486 THEN 29.9999713 -- Venomfang Venomcaller 10582616
        WHEN 268495 THEN 2.99999415 -- Corrosive Venom 1058261
        WHEN 268956 THEN 1519.99785 -- Ulatek 536185607
        WHEN 269071 THEN 9.99998476 -- Hatchling of Vexhul 3527537
        WHEN 269200 THEN 224.9997 -- Weakened Doomscale 79369587
        WHEN 273577 THEN 24.2575193 -- Blightscale Shrieker 8556942
    END,
    d.`ManaModifier`, d.`ArmorModifier`, d.`DamageModifier`, d.`CreatureDifficultyID`, d.`TypeFlags`,
    d.`TypeFlags2`, d.`TypeFlags3`, d.`LootID`, d.`PickPocketLootID`, d.`SkinLootID`, d.`GoldMin`, d.`GoldMax`, d.`StaticFlags1`, d.`StaticFlags2`,
    d.`StaticFlags3`, d.`StaticFlags4`, d.`StaticFlags5`, d.`StaticFlags6`, d.`StaticFlags7`, d.`StaticFlags8`, d.`VerifiedBuild`
  FROM `creature_template_difficulty` d
 WHERE d.`DifficultyID` = 0 AND d.`Entry` IN (218356, 253169, 253172, 257347, 257361, 257368, 257758, 257911, 258557, 258558, 258940, 259181, 259555, 259854, 259927, 260474, 260766, 260905, 261477, 261479, 261480, 261483, 261484, 261486, 261487, 261488, 261489, 261490, 261491, 261492, 261502, 261503, 261521, 261835, 261843, 261848, 261874, 261889, 261890, 261915, 263039, 263050, 263535, 263594, 263900, 264023, 264045, 266403, 266441, 266447, 266538, 267460, 268376, 268486, 268495, 268956, 269071, 269200, 273577);

-- Mythic (DifficultyID 16, ContentTuningID 7362): 929525.7500 health per HealthModifier unit.
DELETE FROM `creature_template_difficulty` WHERE `DifficultyID` = 16 AND `Entry` IN (218356, 253169, 253172, 257347, 257361, 257368, 257758, 257911, 258557, 258558, 258940, 259181, 259555, 259854, 259927, 260474, 260766, 260905, 261477, 261479, 261480, 261483, 261484, 261486, 261487, 261488, 261489, 261490, 261491, 261492, 261502, 261503, 261509, 261521, 261835, 261843, 261848, 261874, 261889, 261890, 261915, 263039, 263050, 263535, 263594, 263942, 264023, 264045, 266403, 266441, 266447, 266538, 267460, 268204, 268376, 268486, 268495, 268956, 269071, 269200, 270898, 271194, 273577);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `LevelScalingDeltaMin`, `LevelScalingDeltaMax`, `ContentTuningID`,
    `HealthScalingExpansion`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`, `CreatureDifficultyID`, `TypeFlags`,
    `TypeFlags2`, `TypeFlags3`, `LootID`, `PickPocketLootID`, `SkinLootID`, `GoldMin`, `GoldMax`, `StaticFlags1`, `StaticFlags2`,
    `StaticFlags3`, `StaticFlags4`, `StaticFlags5`, `StaticFlags6`, `StaticFlags7`, `StaticFlags8`, `VerifiedBuild`)
SELECT d.`Entry`, 16, d.`LevelScalingDeltaMin`, d.`LevelScalingDeltaMax`, 7362,
    d.`HealthScalingExpansion`,
    CASE d.`Entry`
        WHEN 218356 THEN 1.66751701e-05 -- Swarming Hatchling 16
        WHEN 253169 THEN 1.66751701e-05 -- Slithering Hatchling 16
        WHEN 253172 THEN 1.66751701e-05 -- Frog 16
        WHEN 257347 THEN 1139.99908 -- Sszorak 1059658500
        WHEN 257361 THEN 789.999362 -- Vexhul 734324750
        WHEN 257368 THEN 789.999362 -- Ithraz 734324750
        WHEN 257758 THEN 1799.99855 -- Ulatek 1673145000
        WHEN 257911 THEN 484.999608 -- Zuljan 450819625
        WHEN 258557 THEN 467.499623 -- Breath of Ulatek 434552938
        WHEN 258558 THEN 467.499623 -- Blood of Ulatek 434552938
        WHEN 258940 THEN 1.66751701e-05 -- Pale Leechling 16
        WHEN 259181 THEN 999.999193 -- Vashnik 929525000
        WHEN 259555 THEN 1799.99855 -- Gore Rattle 1673145000
        WHEN 259854 THEN 339.999725 -- Hex Lord Malacrass 316038500
        WHEN 259927 THEN 749.999394 -- Nekzali the Soulcoiler 697143750
        WHEN 260474 THEN 0.999998655 -- Axegrinder 929525
        WHEN 260766 THEN 25.2999785 -- Venom Coagulation 23516982
        WHEN 260905 THEN 7.24999334 -- Burning Venom 6739056
        WHEN 261477 THEN 29.9999753 -- Venomfang Juggernaut 27885750
        WHEN 261479 THEN 19.9999833 -- Venomfang Infuser 18590500
        WHEN 261480 THEN 19.9999833 -- Lurking Venomspitter 18590500
        WHEN 261483 THEN 13.9999882 -- Insatiable Wind Serpent 13013350
        WHEN 261484 THEN 4.99999543 -- Ravenous Hatchling 4647625
        WHEN 261486 THEN 17.4999859 -- Venomfang Tracker 16266688
        WHEN 261487 THEN 39.9999672 -- Thunderous Amazard 37181000
        WHEN 261488 THEN 44.9999632 -- Writhing Behemoth 41828625
        WHEN 261489 THEN 39.9999672 -- Venomous Skyfiend 37181000
        WHEN 261490 THEN 12.4999899 -- Venomfang Seer 11619063
        WHEN 261491 THEN 49.9999591 -- Noxiss Venomcrest 46476250
        WHEN 261492 THEN 59.9999511 -- Gorefang the Reaver 55771500
        WHEN 261502 THEN 2.99999704 -- Corrosive Venom 2788575
        WHEN 261503 THEN 59.9999511 -- Frightmaw 55771500
        WHEN 261509 THEN 4.66666308 -- Restless Amani 4337784
        WHEN 261521 THEN 8.59999252 -- Spiteful Soulcoiler 7993915
        WHEN 261835 THEN 489.999604 -- First Mate Nema 455467250
        WHEN 261843 THEN 454.999632 -- Scrollsage Epu 422933875
        WHEN 261848 THEN 419.999661 -- Trader Gebbo 390400500
        WHEN 261874 THEN 14.9999874 -- Blightscale Rawling 13942875
        WHEN 261889 THEN 29.9999753 -- Vigilant Protector 27885750
        WHEN 261890 THEN 23.9999801 -- Soulcoiler Revenant 22308600
        WHEN 261915 THEN 49.9999591 -- Blightscale Viper 46476250
        WHEN 263039 THEN 12.4999899 -- Venomfang Assassin 11619063
        WHEN 263050 THEN 106.999913 -- Echo of Jawae 99459175
        WHEN 263535 THEN 3.99999623 -- Blightscale Clutch 3718100
        WHEN 263594 THEN 44.9999632 -- Venomweaver Vexhiss 41828625
        WHEN 263942 THEN 79.9999349 -- Blightscale Wretch 74362000
        WHEN 264023 THEN 12.4999899 -- Spawn of Vexhul 11619063
        WHEN 264045 THEN 54.9999551 -- Doomscale Warden 51123875
        WHEN 266403 THEN 999.999193 -- Vashnik 929525000
        WHEN 266441 THEN 0.999998655 -- Serpent Ward 929525
        WHEN 266447 THEN 13.9999882 -- Insatiable Wind Serpent 13013350
        WHEN 266538 THEN 59.9999511 -- Shriekcoil 55771500
        WHEN 267460 THEN 1799.99855 -- Venomous Heart 1673145000
        WHEN 268204 THEN 9.99999139 -- Drowned Echo 9295250
        WHEN 268376 THEN 19.9999833 -- Venomfang Acolyte 18590500
        WHEN 268486 THEN 29.9999753 -- Venomfang Venomcaller 27885750
        WHEN 268495 THEN 2.99999704 -- Corrosive Venom 2788575
        WHEN 268956 THEN 1799.99855 -- Ulatek 1673145000
        WHEN 269071 THEN 9.99999139 -- Hatchling of Vexhul 9295250
        WHEN 269200 THEN 405.999672 -- Weakened Doomscale 377387150
        WHEN 270898 THEN 7.49999395 -- Broodling of Ithraz 6971438
        WHEN 271194 THEN 3.99999623 -- Slithering Clutch 3718100
        WHEN 273577 THEN 22.3999814 -- Blightscale Shrieker 20821360
    END,
    d.`ManaModifier`, d.`ArmorModifier`, d.`DamageModifier`, d.`CreatureDifficultyID`, d.`TypeFlags`,
    d.`TypeFlags2`, d.`TypeFlags3`, d.`LootID`, d.`PickPocketLootID`, d.`SkinLootID`, d.`GoldMin`, d.`GoldMax`, d.`StaticFlags1`, d.`StaticFlags2`,
    d.`StaticFlags3`, d.`StaticFlags4`, d.`StaticFlags5`, d.`StaticFlags6`, d.`StaticFlags7`, d.`StaticFlags8`, d.`VerifiedBuild`
  FROM `creature_template_difficulty` d
 WHERE d.`DifficultyID` = 0 AND d.`Entry` IN (218356, 253169, 253172, 257347, 257361, 257368, 257758, 257911, 258557, 258558, 258940, 259181, 259555, 259854, 259927, 260474, 260766, 260905, 261477, 261479, 261480, 261483, 261484, 261486, 261487, 261488, 261489, 261490, 261491, 261492, 261502, 261503, 261509, 261521, 261835, 261843, 261848, 261874, 261889, 261890, 261915, 263039, 263050, 263535, 263594, 263942, 264023, 264045, 266403, 266441, 266447, 266538, 267460, 268204, 268376, 268486, 268495, 268956, 269071, 269200, 270898, 271194, 273577);
