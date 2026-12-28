-- Player spell scripts bound where the client data now holds the effect they serve.
-- Tranquility 740, Revival 115310 and Luminous Barrier 271466 hold their target cap where the bonus outside a raid was.
-- Healing Tide Totem 108280 and Divine Hymn 64843 heal as much outside a raid as in one: of the three, only Rewind 363534 still names that bonus.
-- Crystalline Reflection 373457 and Inner Peace 197073 are no talents any more; Call of Ysera 373834 is a passive spell modifier. Chaotic
-- Energies 77220 has no absorb any more, its damage is in Unit::SpellDamagePctDone.
-- Vampiric Embrace heals any player in reach, the priest included; its heal took the priest out of its targets.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=15290 AND `SourceId`=0 AND `ElseGroup`=0 AND `ConditionTypeOrReference`=33 AND `ConditionTarget`=0 AND `ConditionValue1`=1 AND `ConditionValue2`=0 AND `ConditionValue3`=0 AND `ConditionStringValue1`='';

DELETE FROM `spell_script_names` WHERE `spell_id` IN (19236, 377129, 451299, 1311913);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((17, 'spell_pri_crystalline_reflection'), (26573, 'spell_pal_golden_path_target_selector'), (77220, 'spell_warl_chaotic_energies'), (64844, 'spell_gen_major_healing_cooldown_modifier'), (114942, 'spell_gen_major_healing_cooldown_modifier'), (115310, 'spell_gen_major_healing_cooldown_modifier'), (157982, 'spell_gen_major_healing_cooldown_modifier'), (157982, 'spell_gen_major_healing_cooldown_modifier_aura'), (271466, 'spell_gen_major_healing_cooldown_modifier_aura'), (363534, 'spell_evo_rewind'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(19236, 'spell_pri_desperate_prayer'),
(363534, 'spell_evo_rewind'),
(377129, 'spell_pal_golden_path_target_selector'),
(451299, 'spell_monk_mantra_of_tenacity_chi_cocoon'),
(1311913, 'spell_warl_shadowburn_aura');
