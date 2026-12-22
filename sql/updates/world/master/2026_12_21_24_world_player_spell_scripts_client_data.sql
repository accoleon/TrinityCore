-- Player spell scripts bound where the client data now holds the effect they serve.
DELETE FROM `spell_script_names` WHERE (`spell_id`=363534 AND `ScriptName`='spell_evo_rewind')
 OR (`spell_id`=19236 AND `ScriptName`='spell_pri_desperate_prayer')
 OR (`spell_id`=1311913 AND `ScriptName`='spell_warl_shadowburn_aura')
 OR (`spell_id`=451299 AND `ScriptName`='spell_monk_mantra_of_tenacity_chi_cocoon')
 OR (`spell_id` IN (26573, 377129) AND `ScriptName`='spell_pal_golden_path_target_selector');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(363534, 'spell_evo_rewind'),
(19236, 'spell_pri_desperate_prayer'),
(1311913, 'spell_warl_shadowburn_aura'),
(451299, 'spell_monk_mantra_of_tenacity_chi_cocoon'),
(377129, 'spell_pal_golden_path_target_selector');

-- Tranquility 740, Revival 115310 and Luminous Barrier 271466 hold their target cap where the bonus outside a raid was.
DELETE FROM `spell_script_names` WHERE `spell_id` IN (157982, 115310) AND `ScriptName`='spell_gen_major_healing_cooldown_modifier';
DELETE FROM `spell_script_names` WHERE `spell_id` IN (157982, 271466) AND `ScriptName`='spell_gen_major_healing_cooldown_modifier_aura';

-- Crystalline Reflection 373457 and Inner Peace 197073 are no talents any more; Call of Ysera 373834 is a passive spell modifier. Chaotic
-- Energies 77220 has no absorb any more, its damage is in Unit::SpellDamagePctDone.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_pri_crystalline_reflection', 'spell_dru_inner_peace', 'spell_evo_call_of_ysera', 'spell_warl_chaotic_energies');

-- Vampiric Embrace heals any player in reach, the priest included; its heal took the priest out of its targets.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=15290 AND `ConditionTypeOrReference`=33;
