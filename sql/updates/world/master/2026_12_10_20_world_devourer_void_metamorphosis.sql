-- Devourer Void Metamorphosis: harvested souls build the form (1225789 to its max stacks, then 1213809), the form drains
-- Fury and ends at 0, Collapsing Star every 1221167 effect 0 souls in the form, Entropy, Void-Scarred Demonsurge
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_dh_consume_soul_devourer_harvest', 'spell_dh_void_metamorphosis',
    'spell_dh_void_metamorphosis_buff', 'spell_dh_void_metamorphosis_passive', 'spell_dh_entropy', 'spell_dh_collapsing_star',
    'spell_dh_collapsing_star_damage');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1223423, 'spell_dh_consume_soul_devourer_harvest'),
(1217605, 'spell_dh_void_metamorphosis'),
(1217607, 'spell_dh_void_metamorphosis_buff'),
(471306, 'spell_dh_void_metamorphosis_passive'),
(1261684, 'spell_dh_entropy'),
(1221150, 'spell_dh_collapsing_star'),
(1221162, 'spell_dh_collapsing_star_damage');
