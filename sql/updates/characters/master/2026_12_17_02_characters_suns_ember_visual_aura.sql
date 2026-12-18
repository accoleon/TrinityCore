-- Sun's Ember 1256237 is the ember creature's own visual (no duration, SPELL_ATTR5_NOT_ON_PLAYER); no character keeps it.
DELETE FROM `character_aura_effect` WHERE `spell` = 1256237;
DELETE FROM `character_aura` WHERE `spell` = 1256237;
