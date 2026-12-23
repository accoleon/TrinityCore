-- Penance and Dark Reprimand bolts: Holy Ray (372969) and Prompt Prognosis (1246799) by the bolt's place in the channel
-- Void Shield: Master the Darkness (1253827) reflects a share of the absorbed damage to the attacker (1253828)

DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((47666, 'spell_pri_penance_bolt_damage'), (47750, 'spell_pri_penance_bolt_healing'), (373130, 'spell_pri_dark_reprimand_bolt_damage'), (400187, 'spell_pri_dark_reprimand_bolt_healing'), (1253593, 'spell_pri_void_shield_reflect'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(47666, 'spell_pri_penance_bolt_damage'),
(47750, 'spell_pri_penance_bolt_healing'),
(373130, 'spell_pri_dark_reprimand_bolt_damage'),
(400187, 'spell_pri_dark_reprimand_bolt_healing'),
(1253593, 'spell_pri_void_shield_reflect');
