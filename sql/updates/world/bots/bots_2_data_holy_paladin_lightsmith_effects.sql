-- Holy Paladin (Lightsmith and class talents) that had no script.
-- Afterimage and Masterwork on the cast, the two Judgment talents on a critical strike (hit mask 2), Lesser Weapon on the wielder's hits, Divine
-- Inspiration 0.55 times a minute (SimulationCraft; not in the client data).

DELETE FROM `spell_proc` WHERE `SpellId` IN (385414, 414193, 432502, 432964, 433718, 1239091, 1241358, 1271383, 1271436);
INSERT INTO `spell_proc` (`SpellId`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `ProcsPerMinute`, `Chance`, `Cooldown`) VALUES
(385414, 87312, 0, 7, 1, 1027, 4, 0, 100, 0),
(414193, 0, 0, 1, 2, 0, 0, 0, 100, 0),
(432502, 0, 0, 3, 2, 0, 0, 0, 100, 0),
(432964, 2446612, 0, 3, 2, 0, 0, 0.55, 0, 1000),
(433718, 0, 0, 1, 2, 2, 0, 0, 100, 0),
(1239091, 2446608, 0, 3, 2, 0, 0, 0, 100, 750),
(1241358, 0, 0, 1, 2, 2, 0, 0, 100, 0),
(1271383, 2446352, 4, 0, 1, 0, 0, 0, 100, 750),
(1271436, 2446352, 4, 0, 1, 0, 0, 0, 100, 750);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1044, 385414, 414193, 432496, 432502, 432616, 432964, 433718, 433722, 441590, 447246, 447250, 447258, 1239002, 1239091, 1241358, 1241866, 1241945, 1271383, 1271436, 1277651);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((31884, 'spell_pal_holy_avenging_wrath'), (53563, 'spell_pal_holy_beacon_talents'), (85222, 'spell_pal_holy_power_heals'), (85673, 'spell_pal_holy_power_heals'), (415091, 'spell_pal_forges_reckoning'), (432459, 'spell_pal_masterwork'), (432472, 'spell_pal_masterwork'), (1241413, 'spell_pal_vengeful_wrath'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1044, 'spell_pal_unbound_freedom'),
(31884, 'spell_pal_holy_avenging_wrath'),
(53563, 'spell_pal_holy_beacon_talents'),
(85222, 'spell_pal_holy_power_heals'),
(85673, 'spell_pal_holy_power_heals'),
(385414, 'spell_pal_afterimage'),
(414193, 'spell_pal_awakening_ready'),
(415091, 'spell_pal_forges_reckoning'),
(432459, 'spell_pal_masterwork'),
(432472, 'spell_pal_masterwork'),
(432496, 'spell_pal_armament_buff'),
(432496, 'spell_pal_holy_bulwark_absorb'),
(432502, 'spell_pal_armament_buff'),
(432502, 'spell_pal_sacred_weapon'),
(432616, 'spell_pal_sacred_weapon_strike'),
(432964, 'spell_pal_divine_inspiration'),
(433718, 'spell_pal_judgment_crit_talents'),
(433722, 'spell_pal_hammer_and_anvil_heal'),
(441590, 'spell_pal_sacred_weapon_strike'),
(447246, 'spell_pal_forge_echo'),
(447250, 'spell_pal_forge_echo'),
(447258, 'spell_pal_forge_echo'),
(1239002, 'spell_pal_lesser_armament'),
(1239091, 'spell_pal_lesser_armament'),
(1239091, 'spell_pal_lesser_weapon'),
(1241358, 'spell_pal_judgment_crit_talents'),
(1241413, 'spell_pal_vengeful_wrath'),
(1241866, 'spell_pal_glistening_radiance_absorb'),
(1241945, 'spell_pal_blessing_of_dusk'),
(1271383, 'spell_pal_masterwork_ready'),
(1271436, 'spell_pal_masterwork_ready'),
(1277651, 'spell_pal_rising_sunlight');
