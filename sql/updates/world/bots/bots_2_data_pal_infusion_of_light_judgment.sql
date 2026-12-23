-- Infusion of Light 54149: consumed by Flash of Light 19750 (SpellFamilyFlags bit 30), Judgment 275773 (bit 19,
-- set only by the Judgment spells) and Hammer of Wrath 1241413 (bit 39, set only by the Hammer of Wrath spells); no longer by
-- Holy Light 82326 (SpellFamilyMask2 0x400). spell_pal_infusion_of_light narrows the Judgment / Hammer of Wrath consumers to
-- the Holy spell ids. Phase stays the cast (2).
-- Divine Revelations 387808: its refund 387812 is cast by spell_pal_infusion_of_light on a Judgment / Hammer of Wrath that
-- consumes Infusion of Light; the aura itself never procs (its SPELL_AURA_DUMMY effect 0 would cast 387812 on every spell).

UPDATE `spell_proc` SET `SpellFamilyMask0`=1074266112, `SpellFamilyMask1`=128, `SpellFamilyMask2`=0 WHERE `SpellId`=54149;

DELETE FROM `spell_script_names` WHERE `spell_id`=387808;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(387808, 'spell_pal_divine_revelations');
