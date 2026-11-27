-- Item 1188: Mistweaver Monk talents a Mistweaver learns at levels 33-69 from its Zygor build (src/server/scripts/Spells/spell_monk.cpp).
-- Invoke Chi-Ji 325197: the cast applies 343818 to the monk; 343818's proc (Blackout Kick, Rising Sun Kick, Spinning Crane Kick) casts
--   3 Gust of Mists 343819 over the 2 nearest allies at 50%. Celestial Harmony 343655: Chi Cocoons 406139 on 5 allies (24% of the monk's
--   maximum health) and 4 Teachings of the Monastery 202090 stacks on invoke.
-- Lifecycles 197915 (Vivify / Enveloping Mist / Rising Sun Kick; 197915 / 197916 / 197919 never proc: their DB2 ProcCharges 1 let the first
--   helpful spell or melee ability consume the passive and the buffs), Rapid Diffusion 388847 (Rising Sun Kick / Enveloping Mist), Pool of Mists
--   173841 (Renewing Mist / Rising Sun Kick charge recovery), Mistline 1280297 (119611), Mist Caller 1266811 (Vivify, Sheilun's Gift), Morning Breeze
--   1277302 (Thunder Focus Tea cast, Rising Sun Kick 185099 damage), Secret Infusion 388491 and Emperor's Elixir 1268807 (Thunder Focus
--   Tea's consumer; Jadefire Stomp 1248812 / 1248815), Yu'lon's Grace 414131, Dance of Chi-Ji 438439 (101546 / 107270), Dome of Mist
--   202577 (124682 dispel).
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_monk_invoke_chi_ji', 'spell_monk_invoke_chi_ji_gusts', 'spell_monk_invoke_chi_ji_gust_heal',
    'spell_monk_chi_cocoon', 'spell_monk_lifecycles', 'spell_monk_lifecycles_charges', 'spell_monk_rapid_diffusion', 'spell_monk_pool_of_mists', 'spell_monk_mistline', 'spell_monk_mist_caller',
    'spell_monk_morning_breeze_reset', 'spell_monk_morning_breeze_damage', 'spell_monk_secret_infusion', 'spell_monk_emperors_elixir',
    'spell_monk_jadefire_stomp_release', 'spell_monk_jadefire_stomp_damage', 'spell_monk_yulons_grace', 'spell_monk_dance_of_chi_ji_channel',
    'spell_monk_dance_of_chi_ji_damage', 'spell_monk_dome_of_mist');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(325197, 'spell_monk_invoke_chi_ji'),
(343818, 'spell_monk_invoke_chi_ji_gusts'),
(343819, 'spell_monk_invoke_chi_ji_gust_heal'),
(406139, 'spell_monk_chi_cocoon'),
(116670, 'spell_monk_lifecycles'),
(124682, 'spell_monk_lifecycles'),
(107428, 'spell_monk_lifecycles'),
(197915, 'spell_monk_lifecycles_charges'),
(197916, 'spell_monk_lifecycles_charges'),
(197919, 'spell_monk_lifecycles_charges'),
(107428, 'spell_monk_rapid_diffusion'),
(124682, 'spell_monk_rapid_diffusion'),
(115151, 'spell_monk_pool_of_mists'),
(107428, 'spell_monk_pool_of_mists'),
(119611, 'spell_monk_mistline'),
(116670, 'spell_monk_mist_caller'),
(399491, 'spell_monk_mist_caller'),
(116680, 'spell_monk_morning_breeze_reset'),
(185099, 'spell_monk_morning_breeze_damage'),
(116680, 'spell_monk_secret_infusion'),
(116680, 'spell_monk_emperors_elixir'),
(1248812, 'spell_monk_jadefire_stomp_release'),
(1248815, 'spell_monk_jadefire_stomp_damage'),
(414131, 'spell_monk_yulons_grace'),
(101546, 'spell_monk_dance_of_chi_ji_channel'),
(107270, 'spell_monk_dance_of_chi_ji_damage'),
(124682, 'spell_monk_dome_of_mist');

-- 343818: ProcFlags 0 = the DB2 ProcTypeMask (0x10010); family 53 word 0 0x110 = Blackout Kick 0x10 + Spinning Crane Kick 107270 0x100,
--   word 1 0x80 = Rising Sun Kick 185099; SpellTypeMask 1 damage, SpellPhaseMask 2 hit, AttributesMask 2 = PROC_ATTR_TRIGGERED_CAN_PROC
--   (185099 and 107270 are triggered); the script procs once per kick.
-- 388023 Ancient Teachings: word 0 also 0x4000 = Jadefire Stomp 1248815 (Emperor's Elixir, healed at 20%).
DELETE FROM `spell_proc` WHERE `SpellId` IN (343818, 388023);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`,
    `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(343818, 0, 53, 0x110, 0x80, 0, 0, 0, 0, 1, 2, 0, 2, 0, 0, 0, 0, 0),
(388023, 0, 53, 0x4410, 0x81, 0, 0, 0, 0, 1, 2, 0, 2, 0, 0, 0, 0, 0);
