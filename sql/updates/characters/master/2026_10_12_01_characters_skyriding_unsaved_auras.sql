-- item 448 slice A (ported from stefalwow sql/custom/characters/Spells/SkyRiding.sql):
-- the skyriding flight-style auras (404464 Skyriding, 404468 Steady Flight) and Vigor (372773) are now
-- SPELL_ATTR0_CU_AURA_CANNOT_BE_SAVED (SpellMgr, under Skyriding.Enable) and are re-applied on login/mount;
-- drop any copies saved before that. The stefalwow character_spell delete is deliberately NOT ported
-- (404464/404468 are learnable flight-style spells; removing them is slice B's call, not the core's).
DELETE FROM `character_aura` WHERE `spell` IN (404464, 404468, 372773);
DELETE FROM `character_aura_effect` WHERE `spell` IN (404464, 404468, 372773);
