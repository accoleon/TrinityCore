-- Item 1136: Preservation Evoker spell scripts (src/server/scripts/Spells/spell_evoker.cpp).
-- Reversion 366155 and its Echo copy 367364: the absorb effect no longer removes the HoT on the first hit.
-- Dream Breath heal 355941: group targets only, injured first, rank-dependent up-front heal; its Echo copy 376788.
-- Echo 364343: Essence Burst's +35% to its copy percent; consumed by the next Living Flame / Verdant Embrace / Reversion / Dream Breath heal on the target.
-- Preservation Essence Burst 369297: Living Flame 20% / Reversion 15% grant 369299, whose one charge the cast it
-- discounts consumes (PROC_ATTR_REQ_SPELLMOD at the cast phase, as Devastation's 359618).
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_evo_reversion', 'spell_evo_dream_breath_heal', 'spell_evo_dream_breath_echo',
    'spell_evo_echo_consume', 'spell_evo_preservation_essence_burst_living_flame', 'spell_evo_preservation_essence_burst_reversion',
    'spell_evo_echo', 'spell_evo_preservation_essence_burst_buff');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(366155, 'spell_evo_reversion'),
(367364, 'spell_evo_reversion'),
(355941, 'spell_evo_dream_breath_heal'),
(376788, 'spell_evo_dream_breath_echo'),
(361509, 'spell_evo_echo_consume'),
(361195, 'spell_evo_echo_consume'),
(366155, 'spell_evo_echo_consume'),
(355941, 'spell_evo_echo_consume'),
(361469, 'spell_evo_preservation_essence_burst_living_flame'),
(366155, 'spell_evo_preservation_essence_burst_reversion'),
(364343, 'spell_evo_echo'),
(369299, 'spell_evo_preservation_essence_burst_buff');

DELETE FROM `spell_proc` WHERE `SpellId` = 369299;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`,
    `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(369299, 0, 224, 0, 0, 0, 0, 0, 0, 7, 1, 0, 8, 0, 0, 0, 0, 0);
