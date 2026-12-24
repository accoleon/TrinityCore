-- Violent Euphoria 1270717: Bladestorm's end grants 15% haste (1270731) for 8 sec.
-- Skyfury 462854: an auto attack has a 20% chance (SpellAuraOptions ProcChance, ProcTypeMask 4) to strike again,
-- 100 ms proc recovery. A spell that replaces the auto attacks strikes as a melee ability its aura casts (ProcFlags 16, AttributesMask 2).

DELETE FROM `spell_proc` WHERE `SpellId`=462854;
INSERT INTO `spell_proc` (`SpellId`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `AttributesMask`, `Chance`, `Cooldown`) VALUES
(462854, 20, 1, 2, 2, 20, 100);

DELETE FROM `spell_script_names` WHERE `spell_id`=462854;
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_warr_bladestorm_violent_euphoria' AND `spell_id` IN (227847, 446035);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(227847, 'spell_warr_bladestorm_violent_euphoria'),
(446035, 'spell_warr_bladestorm_violent_euphoria'),
(462854, 'spell_sha_skyfury');
