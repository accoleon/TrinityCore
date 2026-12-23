-- Crusader's Might: Holy Shock's hit and heal and Crusader Strike shorten the recovery of Judgment, once per 0.8 s (the client data's own recovery).

UPDATE `spell_proc` SET `SpellFamilyName`=0, `SpellFamilyMask1`=0, `ProcFlags`=0, `SpellTypeMask`=3, `HitMask`=0, `Chance`=100, `Cooldown`=800 WHERE `SpellId`=196926;
