-- Den of Nalorakk: Magma Totem 248666, Bonded Beasttamer 245145 and Fractured Shivercore 244759 never swing in the retail Mythic+
-- logs: the totem deals Searing Magma alone, the Beasttamer Shoots its target at any distance, the Shivercore casts Winter's Shroud.
-- StaticFlags1 0x00100000 is CREATURE_STATIC_FLAG_NO_MELEE_FLEE: a creature that is no summon runs from its victim whenever it does
-- not cast. The totem and the Shivercore are summons.
UPDATE `creature_template_difficulty` SET `StaticFlags1` = `StaticFlags1` | 0x00100000 WHERE `Entry` IN (244759,248666);
-- The Beasttamer is a spawn and follows its victim: in the logs it goes with the tank from the causeway to Nalorakk and stands a median
-- 8 yd from it. StaticFlags4 0x00000200 is CREATURE_STATIC_FLAG_4_NO_MELEE_APPROACH: it chases its victim and does not swing.
UPDATE `creature_template_difficulty` SET `StaticFlags1` = `StaticFlags1` & ~0x00100000, `StaticFlags4` = `StaticFlags4` | 0x00000200 WHERE `Entry` = 245145;
