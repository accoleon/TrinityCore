-- Unhinged 386628: the Mortal Strikes it adds to Bladestorm are triggered spells, which an aura without AttributesMask 0x2 (triggered
-- spells can proc) never sees. Warcraft Logs: Slayer's Strike follows them as often as pressed Mortal Strikes, they upgrade Slam to
-- Heroic Strike (Master of Warfare) and stack Winding Up. The scripts of the first two choose which triggered spells roll.
-- Slayer's Dominance
-- Master of Warfare
-- Winding Up (Arms 12.1 class set, four pieces).

DELETE FROM `spell_proc` WHERE `SpellId` IN (444767, 1269314, 1296644);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellTypeMask`, `SpellPhaseMask`, `AttributesMask`, `DisableEffectsMask`, `Chance`, `Cooldown`) VALUES
(444767, 0, 0, 7, 2, 2, 2, 0, 0),
(1269314, 0, 0, 7, 2, 2, 0, 0, 0),
(1296644, 4, 33554436, 1, 2, 2, 0, 100, 500);
