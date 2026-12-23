-- Feral: Feral Frenzy 274837's periodic aura strikes its target with 274838; Ravage 441583 (Druid of the Claw) turns the next
-- Ferocious Bite into Ravage 441591, which spends the override and scales with the energy it consumes as Ferocious Bite does.
-- Burning Cleave keeps its weapon damage script; the Demonic Tyrant also carries its owner's spell power.
-- Implosion 196278 explodes where the Wild Imp lands on the target: its destination is the target's feet, which the caster's
-- line of sight to a boss standing below a ledge does not reach.
-- Omen of Clarity 16864: the script rolls its procs per minute from the auto attack's weapon speed, so the row lets every
-- auto attack reach it.

UPDATE `spell_proc` SET `Chance`=100, `Cooldown`=0 WHERE `SpellId`=16864;

DELETE FROM `spell_script_names` WHERE `spell_id` IN (274837, 441583, 1264093);
DELETE FROM `spell_script_names` WHERE `spell_id`=441591 AND `ScriptName` IN ('spell_dru_ferocious_bite', 'spell_dru_ravage_consume');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(274837, 'spell_dru_feral_frenzy'),
(441583, 'spell_dru_ravage'),
(441591, 'spell_dru_ferocious_bite'),
(441591, 'spell_dru_ravage_consume'),
(1264093, 'spell_warl_burning_cleave');
