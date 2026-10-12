-- item 448 slice A (ported from stefalwow sql/custom/characters/Spells/SkyRiding.sql), narrowed in slice D:
-- Vigor (372773) is SPELL_ATTR0_CU_AURA_CANNOT_BE_SAVED (SpellMgr, under Skyriding.Enable) and is re-applied
-- on login/mount; drop any copies saved before that. The flight-style auras (404464 Skyriding, 404468 Steady
-- Flight) are deliberately kept: they are the player's saved Switch Flight Style choice (slice D).
-- The stefalwow character_spell delete is deliberately NOT ported (404464/404468 are learnable spells).
DELETE FROM `character_aura` WHERE `spell` = 372773;
DELETE FROM `character_aura_effect` WHERE `spell` = 372773;
