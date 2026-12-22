-- Unhinged 386628: the Mortal Strikes it adds to Bladestorm are triggered spells, which an aura without AttributesMask 0x2 (triggered
-- spells can proc) never sees. Warcraft Logs: Slayer's Strike follows them as often as pressed Mortal Strikes, they upgrade Slam to
-- Heroic Strike (Master of Warfare) and stack Winding Up. The scripts of the first two choose which triggered spells roll.
DELETE FROM `spell_proc` WHERE `SpellId` IN (444767, 1269314);
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(444767, 0, 0, 0, 0, 0, 0, 0, 0, 7, 2, 0, 0x2, 0x2, 0, 0, 0, 0), -- Slayer's Dominance
(1269314, 0, 0, 0, 0, 0, 0, 0, 0, 7, 2, 0, 0x2, 0, 0, 0, 0, 0); -- Master of Warfare
-- Winding Up (Arms 12.1 class set, four pieces).
UPDATE `spell_proc` SET `AttributesMask`=`AttributesMask`|0x2 WHERE `SpellId`=1296644;
