-- Stormsurge 201845: only Stormstrike 17364 (and Windstrike 115356, its Ascendance form) rolls the Stormstrike reset; Windfury Attack, Crash Lightning and Lava Lash no longer do.
-- Ashen Catalyst 390370: Lava Lash 60103 hitting a target (the script checks the shaman's Flame Shock on it) shortens Lava Lash's cooldown.

UPDATE `spell_proc` SET `SpellFamilyMask0`=0, `SpellFamilyMask2`=0, `SpellFamilyMask3`=65536 WHERE `SpellId`=201845;
UPDATE `spell_proc` SET `SpellFamilyMask0`=0, `SpellFamilyMask2`=4, `SpellTypeMask`=1 WHERE `SpellId`=390370;
