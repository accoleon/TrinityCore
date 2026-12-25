-- Arcane Mage spell scripts (src/server/scripts/Spells/spell_mage.cpp).
-- Clearcasting 79684: Arcane Blast / Arcane Barrage / Arcane Explosion / Arcane Missiles / Touch of the Magi / Arcane Orb /
-- Supernova casts roll effect 1's percent and grant Clearcasting 263725 (Arcane Missiles' caster aura).
-- Arcane Missiles 5143: one Arcane Missiles 7268 wave on each tick of effect 0 (5 waves: the initial-period tick + 4); 7268's
-- splash effect only with Aether Attunement 453600 or Overpowered Missiles 1277009.
-- Arcane Blast 30451: the Bot.Debug.SpellHits Arcane Charge read (Arcane Barrage 44425 already carries its script).
-- Clearcasting 263725 (one charge, -100% Arcane Missiles mana cost): the Arcane Missiles cast that used its spellmod
-- spends the charge at the cast phase (PROC_ATTR_REQ_SPELLMOD). It has no proc-type aura, so no proc is generated
-- from its client data and without this row the buff was never consumed.
-- An old-era row: the end of an Arcane Missiles channel removed the Arcane Charge aura 36032 while the Arcane Charges
-- power stayed, so Arcane Blast and Arcane Barrage lost their per-charge damage. Arcane Missiles spends no charge.

DELETE FROM `spell_linked_spell` WHERE `spell_trigger`=-5143 AND `spell_effect`=-36032 AND `type`=0;

DELETE FROM `spell_script_names` WHERE `spell_id` IN (5143, 7268, 79684);
DELETE FROM `spell_script_names` WHERE `spell_id`=30451 AND `ScriptName`='spell_mage_arcane_blast';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(5143, 'spell_mage_arcane_missiles'),
(7268, 'spell_mage_arcane_missiles_damage'),
(30451, 'spell_mage_arcane_blast'),
(79684, 'spell_mage_clearcasting');

-- Enlightened 321387 and its buff 1217242: Arcane damage and mana regeneration by the mage's mana
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_mage_enlightened', 'spell_mage_enlightened_buff');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(321387, 'spell_mage_enlightened'),
(1217242, 'spell_mage_enlightened_buff');
