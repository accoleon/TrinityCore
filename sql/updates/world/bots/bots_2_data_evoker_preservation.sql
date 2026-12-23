-- Preservation Evoker spell scripts (src/server/scripts/Spells/spell_evoker.cpp).
-- Reversion 366155 and its Echo copy 367364: the absorb effect no longer removes the HoT on the first hit.
-- Dream Breath heal 355941: group targets only, injured first, rank-dependent up-front heal; its Echo copy 376788.
-- Echo 364343: Essence Burst's +35% to its copy percent; consumed by the next Living Flame / Verdant Embrace / Reversion / Dream Breath heal on the target.
-- Preservation Essence Burst 369297: Living Flame 20% / Reversion 15% grant 369299, whose one charge the cast it
-- discounts consumes (PROC_ATTR_REQ_SPELLMOD at the cast phase, as Devastation's 359618).

DELETE FROM `spell_script_names` WHERE `spell_id` IN (355941, 361195, 364343, 366155, 367364, 369299, 376788);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((361469, 'spell_evo_preservation_essence_burst_living_flame'), (361509, 'spell_evo_echo_consume'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(355941, 'spell_evo_dream_breath_heal'),
(355941, 'spell_evo_echo_consume'),
(361195, 'spell_evo_echo_consume'),
(361469, 'spell_evo_preservation_essence_burst_living_flame'),
(361509, 'spell_evo_echo_consume'),
(364343, 'spell_evo_echo'),
(366155, 'spell_evo_echo_consume'),
(366155, 'spell_evo_preservation_essence_burst_reversion'),
(366155, 'spell_evo_reversion'),
(367364, 'spell_evo_reversion'),
(369299, 'spell_evo_preservation_essence_burst_buff'),
(376788, 'spell_evo_dream_breath_echo');
