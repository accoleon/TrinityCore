-- Den of Nalorakk: Magma Totem 248666, Bonded Beasttamer 245145 and Fractured Shivercore 244759 never swing in the retail Mythic+
-- logs: the totem deals Searing Magma alone, the Beasttamer Shoots its target at any distance, the Shivercore casts Winter's Shroud.
-- StaticFlags1 0x00100000 is CREATURE_STATIC_FLAG_NO_MELEE_FLEE: a creature that is no summon runs from its victim whenever it does
-- not cast. The totem is a summon.
-- The Beasttamer is a spawn and follows its victim: in the logs it goes with the tank from the causeway to Nalorakk and stands a median
-- 8 yd from it. StaticFlags4 0x00000200 is CREATURE_STATIC_FLAG_4_NO_MELEE_APPROACH: it chases its victim and does not swing.
-- The Shivercore has it too: it walks to its victim between two casts and stands beside the boss when it dies.

DELETE FROM `creature_template_difficulty` WHERE `Entry` IN (244759, 245145, 248666);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthModifier`, `DamageModifier`, `CreatureDifficultyID`, `TypeFlags`, `TypeFlags2`, `LootID`, `GoldMin`, `GoldMax`, `StaticFlags1`, `StaticFlags4`, `VerifiedBuild`) VALUES
(244759, 0, 0, 1.25, 1, 324111, 2097224, 128, 0, 0, 0, 0, 512, 0),
(245145, 0, 3906, 4.75, 1, 324528, 2097224, 0, 245145, 2500, 5000, 268435456, 512, 66838),
(245145, 8, 0, 4.75, 2.68, 324528, 2097224, 0, 245145, 2500, 5000, 268435456, 512, 66838),
(245145, 23, 0, 4.75, 2.68, 324528, 2097224, 0, 245145, 2500, 5000, 268435456, 512, 66838),
(248666, 0, 0, 0.01, 1, 328227, 18874440, 16, 0, 0, 0, 1048576, 0, 0);
