-- Mistweaver Monk spell scripts (src/server/scripts/Spells/spell_monk.cpp).
-- Renewing Mist 115151 applies the heal-over-time 119611; 119611 moves to an injured group member when a tick heals past maximum health.
-- Enveloping Mist 124682 / 274062: the 60-yd area heal (EFFECT_2) heals nobody; the Thunder Focus Tea cast heals its target through 274062.
-- Thunder Focus Tea 116680: consumed by the first Enveloping Mist, Renewing Mist or Rising Sun Kick (the stack is the charge,
-- finish phase), Rising Sun Kick's cooldown -9 s.
-- Mana Tea 115869: one 115867 stack per 10% of base mana spent (cast phase, mana-costing casts); the 115294 channel consumes one per tick.
-- Invigorating Mists 274586: Vivify 116670 casts 425804 on the group members carrying the caster's 119611.
-- 116680: ProcFlags/Chance from the DB2 (ProcTypeMask 87056, ProcChance 100); SpellPhaseMask 4 = finish; AttributesMask 0x10 = PROC_ATTR_USE_STACKS_FOR_CHARGES.
-- 115869: SpellPhaseMask 1 = cast, once per cast.
-- Mistweaver Monk passives a Mistweaver has by level 31 (src/server/scripts/Spells/spell_monk.cpp).
-- Mastery: Gust of Mists 117907: the monk's Renewing Mist 115151 / Enveloping Mist 124682 cast heals its target with 191894, whose
-- healing is the healing power times the mastery coefficient (117907 EFFECT_2).
-- Teachings of the Monastery 116645: Tiger Palm 100780 adds a 202090 stack; Blackout Kick 100784 consumes them into 228649 strikes;
-- every Blackout Kick impact rolls 12% to reset Rising Sun Kick 107428.
-- Ancient Teachings 388023: Tiger Palm, Blackout Kick, Rising Sun Kick 185099, Crackling Jade Lightning 117952 damage heals up to 5 injured
-- group members through 388024 for 25% of it, split evenly.
-- Crane Style 446260: Rising Sun Kick 107428 casts 191894 on 2 allies (injured first); Blackout Kick / Spinning Crane Kick 107270 on 1 by its
-- procs-per-minute (SpellProcsPerMinute 404).
-- Way of the Crane 388779: Tiger Palm strikes twice; Blackout Kick's extra targets take 20%; Spinning Crane Kick heals 1 injured ally through
-- 389325 for 280% of its damage.
-- Healing Elixir 122280, Chi Warding 1277444, Silent Sanctuary 1266719: the self heals 428439 / 1277446 / 1266720.
-- Crashing Momentum 450335: 450334 only after Roll 109132 / Chi Torpedo 115008.
-- Save Them All 389579: the script failed Validate at every boot (the spell now works through aura 354); its binding goes.
-- Calming Coalescence 388218: Life Cocoon's script reads it; the spell_proc row (nothing to trigger) goes.
-- ProcFlags 0 = the DB2 ProcTypeMask; Chance 0 = the DB2 ProcChance (Crane Style: its procs-per-minute 404).
-- SpellTypeMask 1 = damage; SpellPhaseMask 2 = hit; AttributesMask 2 = PROC_ATTR_TRIGGERED_CAN_PROC (228649, 185099, 107270 and the second
-- Tiger Palm are triggered casts).
-- 116645 family 53 word 0 0x410 = Tiger Palm 0x400 + Blackout Kick 0x10 (100784, 228649).
-- 388023 family 53 word 0 0x410 as above; word 1 0x81 = Rising Sun Kick 0x80 (185099) + Crackling Jade Lightning 0x1 (117952).
-- 446260 family 53 word 0 0x110 = Blackout Kick 0x10 + Spinning Crane Kick 0x100 (107270).
-- 117907 no family mask: the script passes only 115151 / 124682 (124682's word 1 bit 0x10000 is shared by 62 monk heals).
-- 122280 / 1277444: damage taken only (their DB2 masks also take helpful spells and periodic heals).
-- Mistweaver Monk talents a Mistweaver learns at levels 33-69 from its Zygor build (src/server/scripts/Spells/spell_monk.cpp).
-- Invoke Chi-Ji 325197: the cast applies 343818 to the monk; 343818's proc (Blackout Kick, Rising Sun Kick, Spinning Crane Kick) casts
-- 3 Gust of Mists 343819 over the 2 nearest allies at 50%. Celestial Harmony 343655: Chi Cocoons 406139 on 5 allies (24% of the monk's
-- maximum health) and 4 Teachings of the Monastery 202090 stacks on invoke.
-- Lifecycles 197915 (Vivify / Enveloping Mist / Rising Sun Kick; 197915 / 197916 / 197919 never proc: their DB2 ProcCharges 1 let the first
-- helpful spell or melee ability consume the passive and the buffs), Rapid Diffusion 388847 (Rising Sun Kick / Enveloping Mist), Pool of Mists
-- 173841 (Renewing Mist / Rising Sun Kick charge recovery), Mistline 1280297 (119611), Mist Caller 1266811 (Vivify, Sheilun's Gift), Morning Breeze
-- 1277302 (Thunder Focus Tea cast, Rising Sun Kick 185099 damage), Secret Infusion 388491 and Emperor's Elixir 1268807 (Thunder Focus
-- Tea's consumer; Jadefire Stomp 1248812 / 1248815), Yu'lon's Grace 414131, Dance of Chi-Ji 438439 (101546 / 107270), Dome of Mist
-- 202577 (124682 dispel).
-- 343818: ProcFlags 0 = the DB2 ProcTypeMask (0x10010); family 53 word 0 0x110 = Blackout Kick 0x10 + Spinning Crane Kick 107270 0x100,
-- word 1 0x80 = Rising Sun Kick 185099; SpellTypeMask 1 damage, SpellPhaseMask 2 hit, AttributesMask 2 = PROC_ATTR_TRIGGERED_CAN_PROC
-- (185099 and 107270 are triggered); the script procs once per kick.
-- 388023 Ancient Teachings: word 0 also 0x4000 = Jadefire Stomp 1248815 (Emperor's Elixir, healed at 20%).
-- Mistweaver Monk talents a Mistweaver learns at levels 71-90 from its Zygor build (src/server/scripts/Spells/spell_monk.cpp):
-- the Conduit of the Celestials hero tree and Spiritfont.
-- Celestial Conduit 443028 (1 s tick: heal 443039 on up to 5 injured allies within 20 yd, damage 443038; Path of the Falling Star 1273154;
-- Jade Sanctuary 443059 linger 448508; Unity Within 443589 override 443592 -> 443591, auto-cast at the channel's end), Heart of the Jade
-- Serpent 443294 / Yu'lon's Avatar 1262667 (443421; Flowing Wisdom 1262672 haste), Courage of the White Tiger 443087 / 460127 (Xuen's claw
-- 457917 + an ally heal; 460127 on Invoke Yu'lon 322118 / Invoke Chi-Ji 325197), Strength of the Black Ox 443112 (consumed only by
-- Enveloping Mist; 443113 absorbs; Stampede of the Ancients 1262756), Inner Compass 443571, Chi-Ji's Swiftness 443569, Xuen's Guidance
-- 442687 (in spell_monk_teachings_of_the_monastery), Spiritfont 1260511 / 1260680 (1260565, Soothing Mist 1260617, Chi Cocoon 1260681),
-- and a log-only script on Rising Sun Kick 185099 for Yu'lon's Knowledge 443625 / Spiritfont 1260677.
-- Spiritfont 1260680 (proc trigger 1260565, DB2 ProcTypeMask2 0x4 = any successful cast): only Thunder Focus Tea 116680 (class mask
-- word 0 0x80000000, word 1 0x200000) activates it, at the cast phase.
-- Strength of the Black Ox 443112 (an add-percent-modifier aura, which gets no proc entry from its DB2 ProcTypeMask 0x4010 alone): its one
-- charge goes to the Enveloping Mist 124682 cast (class mask word 2 0x8000) that used its cast-time modifier.

DELETE FROM `spell_proc` WHERE `SpellId` IN (115869, 116680);
INSERT INTO `spell_proc` (`SpellId`, `SpellPhaseMask`, `AttributesMask`) VALUES
(115869, 1, 0),
(116680, 4, 16);
DELETE FROM `spell_proc` WHERE `SpellId` IN (116645, 117907, 122280, 388218, 446260, 1277444);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellTypeMask`, `SpellPhaseMask`, `AttributesMask`) VALUES
(116645, 53, 1040, 1, 2, 2),
(117907, 0, 0, 0, 2, 0),
(122280, 0, 0, 1, 0, 0),
(446260, 53, 272, 1, 2, 2),
(1277444, 0, 0, 1, 0, 0);
DELETE FROM `spell_proc` WHERE `SpellId` IN (343818, 388023);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellTypeMask`, `SpellPhaseMask`, `AttributesMask`) VALUES
(343818, 53, 272, 128, 1, 2, 2),
(388023, 53, 17424, 129, 1, 2, 2);
DELETE FROM `spell_proc` WHERE `SpellId` IN (443112, 1260680);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `AttributesMask`, `Charges`) VALUES
(443112, 53, 0, 0, 32768, 16384, 0, 7, 1, 8, 1),
(1260680, 53, 2147483648, 2097152, 0, 0, 4, 7, 1, 0, 0);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (115294, 115869, 274062, 425804);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((115151, 'spell_monk_renewing_mist'), (116670, 'spell_monk_invigorating_mists'), (116680, 'spell_monk_thunder_focus_tea'), (119611, 'spell_monk_renewing_mist_hot'), (124682, 'spell_monk_enveloping_mist'), (124682, 'spell_monk_enveloping_mist_area'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(115151, 'spell_monk_renewing_mist'),
(115294, 'spell_monk_mana_tea_channel'),
(115869, 'spell_monk_mana_tea_passive'),
(116670, 'spell_monk_invigorating_mists'),
(116680, 'spell_monk_thunder_focus_tea'),
(119611, 'spell_monk_renewing_mist_hot'),
(124682, 'spell_monk_enveloping_mist'),
(124682, 'spell_monk_enveloping_mist_area'),
(274062, 'spell_monk_enveloping_mist_area'),
(425804, 'spell_monk_invigorating_mists_heal');
DELETE FROM `spell_script_names` WHERE `spell_id` IN (116645, 117907, 122280, 228649, 388023, 388024, 389325, 446260, 450335, 1266719, 1277444);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((100780, 'spell_monk_way_of_the_crane_tiger_palm'), (100784, 'spell_monk_way_of_the_crane_blackout_kick'), (107270, 'spell_monk_way_of_the_crane_spinning_crane_kick'), (107428, 'spell_monk_crane_style_rising_sun_kick'), (389579, 'spell_monk_save_them_all'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(100780, 'spell_monk_way_of_the_crane_tiger_palm'),
(100784, 'spell_monk_way_of_the_crane_blackout_kick'),
(107270, 'spell_monk_way_of_the_crane_spinning_crane_kick'),
(107428, 'spell_monk_crane_style_rising_sun_kick'),
(116645, 'spell_monk_teachings_of_the_monastery'),
(117907, 'spell_monk_mastery_gust_of_mists'),
(122280, 'spell_monk_healing_elixir'),
(228649, 'spell_monk_way_of_the_crane_blackout_kick'),
(388023, 'spell_monk_ancient_teachings'),
(388024, 'spell_monk_damage_share_heal'),
(389325, 'spell_monk_damage_share_heal'),
(446260, 'spell_monk_crane_style'),
(450335, 'spell_monk_crashing_momentum'),
(1266719, 'spell_monk_silent_sanctuary'),
(1277444, 'spell_monk_chi_warding');
DELETE FROM `spell_script_names` WHERE `spell_id` IN (197915, 197916, 197919, 343818, 343819, 406139, 414131, 1248812, 1248815);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((101546, 'spell_monk_dance_of_chi_ji_channel'), (107270, 'spell_monk_dance_of_chi_ji_damage'), (107428, 'spell_monk_lifecycles'), (107428, 'spell_monk_pool_of_mists'), (107428, 'spell_monk_rapid_diffusion'), (115151, 'spell_monk_pool_of_mists'), (116670, 'spell_monk_lifecycles'), (116670, 'spell_monk_mist_caller'), (116680, 'spell_monk_emperors_elixir'), (116680, 'spell_monk_morning_breeze_reset'), (116680, 'spell_monk_secret_infusion'), (119611, 'spell_monk_mistline'), (124682, 'spell_monk_dome_of_mist'), (124682, 'spell_monk_lifecycles'), (124682, 'spell_monk_rapid_diffusion'), (185099, 'spell_monk_morning_breeze_damage'), (325197, 'spell_monk_invoke_chi_ji'), (399491, 'spell_monk_mist_caller'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(101546, 'spell_monk_dance_of_chi_ji_channel'),
(107270, 'spell_monk_dance_of_chi_ji_damage'),
(107428, 'spell_monk_lifecycles'),
(107428, 'spell_monk_pool_of_mists'),
(107428, 'spell_monk_rapid_diffusion'),
(115151, 'spell_monk_pool_of_mists'),
(116670, 'spell_monk_lifecycles'),
(116670, 'spell_monk_mist_caller'),
(116680, 'spell_monk_emperors_elixir'),
(116680, 'spell_monk_morning_breeze_reset'),
(116680, 'spell_monk_secret_infusion'),
(119611, 'spell_monk_mistline'),
(124682, 'spell_monk_dome_of_mist'),
(124682, 'spell_monk_lifecycles'),
(124682, 'spell_monk_rapid_diffusion'),
(185099, 'spell_monk_morning_breeze_damage'),
(197915, 'spell_monk_lifecycles_charges'),
(197916, 'spell_monk_lifecycles_charges'),
(197919, 'spell_monk_lifecycles_charges'),
(325197, 'spell_monk_invoke_chi_ji'),
(343818, 'spell_monk_invoke_chi_ji_gusts'),
(343819, 'spell_monk_invoke_chi_ji_gust_heal'),
(399491, 'spell_monk_mist_caller'),
(406139, 'spell_monk_chi_cocoon'),
(414131, 'spell_monk_yulons_grace'),
(1248812, 'spell_monk_jadefire_stomp_release'),
(1248815, 'spell_monk_jadefire_stomp_damage');
DELETE FROM `spell_script_names` WHERE `spell_id` IN (443028, 443038, 443039, 443087, 443112, 443113, 443294, 443421, 443571, 443591, 457917, 460127, 1260511, 1260565, 1260617, 1260680, 1262667);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((185099, 'spell_monk_rising_sun_kick_modifiers'), (322118, 'spell_monk_courage_of_the_white_tiger_invoke'), (325197, 'spell_monk_courage_of_the_white_tiger_invoke'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(185099, 'spell_monk_rising_sun_kick_modifiers'),
(322118, 'spell_monk_courage_of_the_white_tiger_invoke'),
(325197, 'spell_monk_courage_of_the_white_tiger_invoke'),
(443028, 'spell_monk_celestial_conduit'),
(443038, 'spell_monk_celestial_conduit_tick'),
(443039, 'spell_monk_celestial_conduit_tick'),
(443087, 'spell_monk_courage_of_the_white_tiger'),
(443112, 'spell_monk_strength_of_the_black_ox'),
(443113, 'spell_monk_strength_of_the_black_ox_absorb'),
(443294, 'spell_monk_heart_of_the_jade_serpent'),
(443421, 'spell_monk_heart_of_the_jade_serpent_buff'),
(443571, 'spell_monk_inner_compass'),
(443591, 'spell_monk_unity_within'),
(457917, 'spell_monk_courage_of_the_white_tiger_claw'),
(460127, 'spell_monk_courage_of_the_white_tiger'),
(1260511, 'spell_monk_spiritfont_proc'),
(1260565, 'spell_monk_spiritfont_buff'),
(1260617, 'spell_monk_spiritfont_soothing_mist'),
(1260680, 'spell_monk_spiritfont_proc'),
(1262667, 'spell_monk_heart_of_the_jade_serpent');
