-- Den of Nalorakk: Magma Totem 248666, Bonded Beasttamer 245145 and Fractured Shivercore 244759 never swing in the retail Mythic+
-- logs: the totem deals Searing Magma alone, the Beasttamer Shoots its target at any distance, the Shivercore casts Winter's Shroud.
-- StaticFlags1 0x00100000 is CREATURE_STATIC_FLAG_NO_MELEE_FLEE.
UPDATE `creature_template_difficulty` SET `StaticFlags1` = `StaticFlags1` | 0x00100000 WHERE `Entry` IN (244759,245145,248666);
