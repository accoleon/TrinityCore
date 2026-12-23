-- 382042 Surging Elements: effect 1 (proc trigger of the haste 382043) carries no class mask and the client data's
-- proc type fires it on every cast, which keeps the haste up the whole fight. spell_sha_sundering_totemic grants the
-- haste and the Maelstrom Weapon on each Sundering 197214 cast, so the proc effect is disabled.

DELETE FROM `spell_proc` WHERE `SpellId`=382042;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `DisableEffectsMask`) VALUES
(382042, 11, 2);
