-- Blood death knight: Dance of Midnight and Gift of the San'layn on Dancing Rune Weapon
-- 1264353 Dancing Rune Weapon (the Dance of Midnight summon) puts the same mirror proc aura on the death knight as 49028
-- 1264351 Dance of Midnight (rank 3): a chance per Rune spent to summon 1264353
-- 1264506 Dance of Midnight (rank 1): a parry while Dancing Rune Weapon is up grants 1264568
DELETE FROM `spell_script_names` WHERE `spell_id` IN (1264353,1264351,1264506) AND `ScriptName` IN ('spell_dk_dancing_rune_weapon','spell_dk_dance_of_midnight_summon','spell_dk_dance_of_midnight_parry');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1264353,'spell_dk_dancing_rune_weapon'),
(1264351,'spell_dk_dance_of_midnight_summon'),
(1264506,'spell_dk_dance_of_midnight_parry');

-- 1264351: once per successful cast (ProcFlags2 4 = cast successful, SpellPhaseMask 1 = cast); the script reads the Runes the cast paid
-- 1264506: on a parried attack taken (DB2 ProcFlags, HitMask 0x20 = parry), 3 sec internal cooldown (DB2 ProcCategoryRecovery)
-- 1264568: the next Heart Strike (family mask 0x1000000) that took its modifiers spends it (SpellPhaseMask 1, AttributesMask 8 = REQ_SPELLMOD)
DELETE FROM `spell_proc` WHERE `SpellId` IN (1264351,1264506,1264568);
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(1264351,0,15,0,0,0,0,0,4,0,1,0,0,0,0,100,0,0),
(1264506,0,0,0,0,0,0,0,0,0,0,32,0,0,0,100,3000,0),
(1264568,0,15,16777216,0,0,0,0,0,0,1,0,8,0,0,0,0,1);

-- 433895 Vampiric Strike: Infliction of Sorrow 434143 for Blood (extends the death knight's Blood Plague, deals part of its remaining damage as 434144)
DELETE FROM `spell_script_names` WHERE `spell_id`=433895 AND `ScriptName`='spell_dk_infliction_of_sorrow';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(433895,'spell_dk_infliction_of_sorrow');

-- 195181 Bone Shield: each melee attack taken consumes one charge (one stack), 2.5 sec internal cooldown (DB2 ProcCategoryRecovery).
-- Without this row the DB2 ProcCharges 1 is the aura's only charge and the first melee hit removes every stack.
-- (ProcFlags 0 = DB2 take melee swing / ability; SpellPhaseMask 2 = hit; AttributesMask 16 = USE_STACKS_FOR_CHARGES)
DELETE FROM `spell_proc` WHERE `SpellId`=195181;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(195181,0,0,0,0,0,0,0,0,0,2,0,16,0,0,100,2500,0);
