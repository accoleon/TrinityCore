-- Soulcoiler Ritual Vessel: the equip aura 1291885 sacrifices a spirit when an ally in its raid area aura (effect 2) dies,
-- and Soulcoil Barrier 1307578 goes to one member without it and absorbs half of each hit.
-- ProcFlags 0x1000000 PROC_FLAG_DEATH: the bearer dies. DisableEffectsMask 1: effect 0, the wearer's own aura, does not proc.

DELETE FROM `spell_proc` WHERE `SpellId`=1291885;
INSERT INTO `spell_proc` (`SpellId`, `ProcFlags`, `DisableEffectsMask`, `Chance`) VALUES
(1291885, 16777216, 1, 100);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1291885, 1307578);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1291885, 'spell_item_soulcoiler_ritual_vessel_equip'),
(1307578, 'spell_item_soulcoil_barrier');
