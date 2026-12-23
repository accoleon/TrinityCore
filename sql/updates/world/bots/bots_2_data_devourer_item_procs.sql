-- Twisted Horror's Tendril and Jan'thrazet, the Soul Fang: the equip procs cast their buffs with the equip aura's scaled amounts

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1298085, 1310404);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1298085, 'spell_item_janthrazet_the_soul_fang'),
(1310404, 'spell_item_twisted_horrors_tendril');
