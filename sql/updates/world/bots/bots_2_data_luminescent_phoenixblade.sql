-- Luminescent Phoenixblade 1310252 (equip): smites with 1310255 on a heal and heals with 1310258 on damage (its own flags and procs per minute).
-- The logged ones follow Sacred Weapon and Lesser Weapon strikes too, which are triggered spells (AttributesMask 2).

DELETE FROM `spell_proc` WHERE `SpellId`=1310252;
INSERT INTO `spell_proc` (`SpellId`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `ProcsPerMinute`, `Chance`, `Cooldown`) VALUES
(1310252, 0, 0, 3, 2, 0, 2, 0, 100, 0);

DELETE FROM `spell_script_names` WHERE `spell_id`=1310252;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1310252, 'spell_item_luminescent_phoenixblade');
