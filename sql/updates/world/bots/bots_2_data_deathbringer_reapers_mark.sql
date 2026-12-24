-- 434765 Reaper's Mark: the marking death knight's Shadow and Frost hits stack it, it explodes (436304) per stack
-- Exterminate: Reaper's Mark explosion (441378) and the class set (1265855) grant 441416; each Obliterate and Frostscythe spends a stack on the two scythes
-- Exterminate scythes: one damage effect per spec (effect 0 Blood, effect 1 the others)
-- Wave of Souls (439851): Reaper's Mark sends 435802 out and back; Soul Rupture (437161): the explosion strikes the others with 439594

DELETE FROM `spell_script_names` WHERE `spell_id` IN (434765, 435802, 436304, 439594, 441416, 441426);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((49020, 'spell_dk_obliterate_exterminate'), (439843, 'spell_dk_reapers_mark_wave_of_souls'), (439843, 'spell_dk_reapers_mark_exterminate'), (441424, 'spell_dk_deathbringer_spec_damage'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(49020, 'spell_dk_obliterate_exterminate'),
(434765, 'spell_dk_reapers_mark_aura'),
(435802, 'spell_dk_deathbringer_spec_damage'),
(435802, 'spell_dk_wave_of_souls_damage'),
(436304, 'spell_dk_reapers_mark_explosion'),
(439594, 'spell_dk_soul_rupture'),
(439843, 'spell_dk_reapers_mark_exterminate'),
(439843, 'spell_dk_reapers_mark_wave_of_souls'),
(441416, 'spell_dk_exterminate_buff'),
(441424, 'spell_dk_deathbringer_spec_damage'),
(441426, 'spell_dk_deathbringer_spec_damage');
