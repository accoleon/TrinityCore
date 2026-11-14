-- Faith's Armor 406101 (Paladin class talent): "Shield of the Righteous (Protection) / Word of Glory (other specs) grants 20% bonus armor for 4.5 sec."
-- Protection gets 5%: the Protection Paladin spec aura 137028 (flat -15, label 2603) lowers the buff's 20.
-- Spell.db2: one SPELL_AURA_DUMMY effect with no triggered spell; with no spell_proc row and no script the aura logs
-- "does not have triggered spell" on every proc and does nothing. The script casts buff 379017 on the paladin.
DELETE FROM `spell_script_names` WHERE `spell_id`=406101 AND `ScriptName`='spell_pal_faiths_armor';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (406101,'spell_pal_faiths_armor');
