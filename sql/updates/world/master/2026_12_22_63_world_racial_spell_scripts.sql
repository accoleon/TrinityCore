-- Shadowmeld ends enemy casts at and channels on its user; Touch of Elune gives Haste at night and critical strike by day; a Rake from
-- stealth raises its bleed for the full duration; Gift of the Naaru of the Rogue and the Warlock heals as the other classes' does.
DELETE FROM `spell_script_names` WHERE (`spell_id`=58984 AND `ScriptName`='spell_gen_shadowmeld') OR (`spell_id`=154748 AND `ScriptName`='spell_gen_touch_of_elune')
 OR (`spell_id`=155722 AND `ScriptName`='spell_dru_rake_bleed') OR (`spell_id` IN (370626,416250) AND `ScriptName`='spell_gen_gift_of_naaru');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(58984,'spell_gen_shadowmeld'),
(154748,'spell_gen_touch_of_elune'),
(155722,'spell_dru_rake_bleed'),
(370626,'spell_gen_gift_of_naaru'),
(416250,'spell_gen_gift_of_naaru');
