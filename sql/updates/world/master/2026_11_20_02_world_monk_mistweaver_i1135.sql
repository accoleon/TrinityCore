-- Item 1135: Mistweaver Monk spell scripts (src/server/scripts/Spells/spell_monk.cpp).
-- Renewing Mist 115151 applies the heal-over-time 119611; 119611 moves to an injured group member when a tick heals past maximum health.
-- Enveloping Mist 124682 / 274062: the 60-yd area heal (EFFECT_2) heals nobody; the Thunder Focus Tea cast heals its target through 274062.
-- Thunder Focus Tea 116680: consumed by the first Enveloping Mist, Renewing Mist or Rising Sun Kick (the stack is the charge,
-- finish phase), Rising Sun Kick's cooldown -9 s.
-- Mana Tea 115869: one 115867 stack per 10% of base mana spent (cast phase, mana-costing casts); the 115294 channel consumes one per tick.
-- Invigorating Mists 274586: Vivify 116670 casts 425804 on the group members carrying the caster's 119611.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_monk_renewing_mist', 'spell_monk_renewing_mist_hot', 'spell_monk_enveloping_mist',
    'spell_monk_enveloping_mist_area', 'spell_monk_thunder_focus_tea', 'spell_monk_mana_tea_passive', 'spell_monk_mana_tea_channel',
    'spell_monk_invigorating_mists', 'spell_monk_invigorating_mists_heal');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(115151, 'spell_monk_renewing_mist'),
(119611, 'spell_monk_renewing_mist_hot'),
(124682, 'spell_monk_enveloping_mist'),
(124682, 'spell_monk_enveloping_mist_area'),
(274062, 'spell_monk_enveloping_mist_area'),
(116680, 'spell_monk_thunder_focus_tea'),
(115869, 'spell_monk_mana_tea_passive'),
(115294, 'spell_monk_mana_tea_channel'),
(116670, 'spell_monk_invigorating_mists'),
(425804, 'spell_monk_invigorating_mists_heal');

-- 116680: ProcFlags/Chance from the DB2 (ProcTypeMask 87056, ProcChance 100); SpellPhaseMask 4 = finish; AttributesMask 0x10 = PROC_ATTR_USE_STACKS_FOR_CHARGES.
-- 115869: SpellPhaseMask 1 = cast, once per cast.
DELETE FROM `spell_proc` WHERE `SpellId` IN (116680, 115869);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`,
    `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(116680, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 0, 16, 0, 0, 0, 0, 0),
(115869, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0);
