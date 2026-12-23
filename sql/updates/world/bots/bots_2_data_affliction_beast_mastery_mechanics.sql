-- Affliction: Agony's Soul Shards 980, Corruption's Nightfall 146739, Haunt's Nightfall with Sataiel's Volition 48181,
-- Unstable Affliction's Succulent Soul 1259790, Soul Anathema on Demonic Soul 449801 and Wicked Reaping 449826,
-- Demoniac's Fervor on Demonic Soul 449801, Wicked Reaping from Drain Soul 198590 and Malefic Grasp 1261153 with Nightfall,
-- the Desperate Soul summon 254505. Beast Mastery: Bestial Wrath 19574 (the pet's strike and Bloodshed).
-- Nightfall 264571: its one charge drops when Shadow Bolt, Drain Soul or Malefic Grasp uses its modifiers, not on any cast.

UPDATE `creature_template` SET `faction`=35, `ScriptName`='npc_warl_desperate_soul' WHERE `entry`=254505;

DELETE FROM `spell_script_names` WHERE `spell_id` IN (449801, 449826, 1261153);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((980, 'spell_warl_agony_soul_shard'), (19574, 'spell_hun_bestial_wrath'), (48181, 'spell_warl_haunt_sataiels_volition'), (146739, 'spell_warl_corruption_nightfall'), (198590, 'spell_warl_wicked_reaping_channel'), (1259790, 'spell_warl_unstable_affliction_succulent_soul'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(980, 'spell_warl_agony_soul_shard'),
(19574, 'spell_hun_bestial_wrath'),
(48181, 'spell_warl_haunt_sataiels_volition'),
(146739, 'spell_warl_corruption_nightfall'),
(198590, 'spell_warl_wicked_reaping_channel'),
(449801, 'spell_warl_demoniacs_fervor'),
(449801, 'spell_warl_soul_anathema'),
(449826, 'spell_warl_soul_anathema'),
(1259790, 'spell_warl_unstable_affliction_succulent_soul'),
(1261153, 'spell_warl_wicked_reaping_channel');
