-- Fire Mage: the Hot Streak! marker (Pyroclasm, Fired Up and Spellfire Sphere rolls, the empowered cast) on the Flamestrike
-- 1254851 the Fire spec knows; From the Ashes 342344 (direct damage spells shorten the Fire Blast recharge); Glorious
-- Incandescence 451073 waits for Fire Blast; Pyrocosm's Fireball Meteorite chance; Burn It All on the Fire damage spells;
-- Scald 450746 as its DB2 description (Fireball and Scorch below effect 2 percent health) in place of the Heat Shimmer form.
DELETE FROM `spell_script_names` WHERE `spell_id` = 1254851 AND `ScriptName` = 'spell_mage_hot_streak_ignite_marker';
DELETE FROM `spell_script_names` WHERE `spell_id` = 342344 AND `ScriptName` = 'spell_mage_from_the_ashes';
DELETE FROM `spell_script_names` WHERE `spell_id` = 451073 AND `ScriptName` = 'spell_mage_glorious_incandescence_fire';
DELETE FROM `spell_script_names` WHERE `spell_id` = 133 AND `ScriptName` = 'spell_mage_fireball_pyrocosm';
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_mage_burn_it_all';
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_mage_scald', 'spell_mage_scald_execute');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1254851, 'spell_mage_hot_streak_ignite_marker'),
(342344, 'spell_mage_from_the_ashes'),
(451073, 'spell_mage_glorious_incandescence_fire'),
(133, 'spell_mage_fireball_pyrocosm'),
(133, 'spell_mage_burn_it_all'),
(108853, 'spell_mage_burn_it_all'),
(11366, 'spell_mage_burn_it_all'),
(2120, 'spell_mage_burn_it_all'),
(1254851, 'spell_mage_burn_it_all'),
(2948, 'spell_mage_burn_it_all'),
(449569, 'spell_mage_burn_it_all'),
(133, 'spell_mage_scald_execute'),
(2948, 'spell_mage_scald_execute');
