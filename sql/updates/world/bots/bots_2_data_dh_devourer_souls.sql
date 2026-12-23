-- Devourer soul economy and in-form damage.
-- Shattered Souls (1227619) shatters souls from triggered damage too (Void Ray ticks, Reap/Cull/Eradicate strikes, Collapsing
-- Star): PROC_ATTR_TRIGGERED_CAN_PROC; the rest of the entry is the spell data's (ProcFlags, Chance) on the hit phase.
-- Void Ray's form tick (1214595) takes Focused Ray like the base tick; Emptiness (1242504) haste per stack; Soulshaper on the
-- Reap, Cull and Eradicate strikes.

DELETE FROM `spell_proc` WHERE `SpellId`=1227619;
INSERT INTO `spell_proc` (`SpellId`, `SpellTypeMask`, `SpellPhaseMask`, `AttributesMask`) VALUES
(1227619, 7, 2, 2);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1225823, 1225827, 1242504, 1245455, 1279200);
DELETE FROM `spell_script_names` WHERE `spell_id`=1214595 AND `ScriptName`='spell_dh_focused_ray';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1214595, 'spell_dh_focused_ray'),
(1225823, 'spell_dh_soulshaper'),
(1225827, 'spell_dh_soulshaper'),
(1242504, 'spell_dh_emptiness'),
(1245455, 'spell_dh_soulshaper'),
(1279200, 'spell_dh_soulshaper');
