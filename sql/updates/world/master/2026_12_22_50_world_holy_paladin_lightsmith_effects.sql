-- Holy Paladin (Lightsmith and class talents) that had no script.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_pal_holy_bulwark_absorb','spell_pal_sacred_weapon','spell_pal_afterimage','spell_pal_armament_buff','spell_pal_awakening_ready','spell_pal_blessing_of_dusk','spell_pal_divine_inspiration','spell_pal_forge_echo','spell_pal_forges_reckoning','spell_pal_glistening_radiance_absorb','spell_pal_hammer_and_anvil_heal','spell_pal_holy_avenging_wrath','spell_pal_holy_beacon_talents','spell_pal_holy_power_heals','spell_pal_judgment_crit_talents','spell_pal_lesser_armament','spell_pal_lesser_weapon','spell_pal_masterwork','spell_pal_masterwork_ready','spell_pal_sacred_weapon_strike','spell_pal_rising_sunlight','spell_pal_unbound_freedom','spell_pal_vengeful_wrath');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(31884,'spell_pal_holy_avenging_wrath'),
(415091,'spell_pal_forges_reckoning'),
(447258,'spell_pal_forge_echo'),
(447246,'spell_pal_forge_echo'),
(447250,'spell_pal_forge_echo'),
(85673,'spell_pal_holy_power_heals'),
(85222,'spell_pal_holy_power_heals'),
(385414,'spell_pal_afterimage'),
(433718,'spell_pal_judgment_crit_talents'),
(1241358,'spell_pal_judgment_crit_talents'),
(433722,'spell_pal_hammer_and_anvil_heal'),
(432496,'spell_pal_armament_buff'),
(432502,'spell_pal_armament_buff'),
(432496,'spell_pal_holy_bulwark_absorb'),
(432502,'spell_pal_sacred_weapon'),
(432459,'spell_pal_masterwork'),
(432472,'spell_pal_masterwork'),
(1271383,'spell_pal_masterwork_ready'),
(1271436,'spell_pal_masterwork_ready'),
(1239002,'spell_pal_lesser_armament'),
(1239091,'spell_pal_lesser_armament'),
(1239091,'spell_pal_lesser_weapon'),
(432616,'spell_pal_sacred_weapon_strike'),
(441590,'spell_pal_sacred_weapon_strike'),
(414193,'spell_pal_awakening_ready'),
(432964,'spell_pal_divine_inspiration'),
(53563,'spell_pal_holy_beacon_talents'),
(1241866,'spell_pal_glistening_radiance_absorb'),
(1277651,'spell_pal_rising_sunlight'),
(1241945,'spell_pal_blessing_of_dusk'),
(1241413,'spell_pal_vengeful_wrath'),
(1044,'spell_pal_unbound_freedom');
-- Afterimage and Masterwork on the cast, the two Judgment talents on a critical strike (hit mask 2), Lesser Weapon on the wielder's hits, Divine
-- Inspiration 0.55 times a minute (SimulationCraft; not in the client data).
DELETE FROM `spell_proc` WHERE `SpellId` IN (432502,385414,433718,1241358,1271383,1271436,1239091,414193,432964);
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(432502,0,0,0,0,0,0,0,0,3,2,0,0,0,0,100,0,0),
(385414,0,0,0,0,0,0,87312,0,7,1,1027,4,0,0,100,0,0),
(433718,0,0,0,0,0,0,0,0,1,2,2,0,0,0,100,0,0),
(1241358,0,0,0,0,0,0,0,0,1,2,2,0,0,0,100,0,0),
(1271383,0,0,0,0,0,0,2446352,4,0,1,0,0,0,0,100,750,0),
(1271436,0,0,0,0,0,0,2446352,4,0,1,0,0,0,0,100,750,0),
(1239091,0,0,0,0,0,0,2446608,0,3,2,0,0,0,0,100,750,0),
(414193,0,0,0,0,0,0,0,0,1,2,0,0,0,0,100,0,0),
(432964,0,0,0,0,0,0,2446612,0,3,2,0,0,0,0.55,0,1000,0);
