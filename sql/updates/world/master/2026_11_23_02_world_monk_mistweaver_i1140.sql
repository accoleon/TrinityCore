-- Item 1140: Mistweaver Monk passives a Mistweaver has by level 31 (src/server/scripts/Spells/spell_monk.cpp).
-- Mastery: Gust of Mists 117907: the monk's Renewing Mist 115151 / Enveloping Mist 124682 cast heals its target with 191894, whose
--   healing is the healing power times the mastery coefficient (117907 EFFECT_2).
-- Teachings of the Monastery 116645: Tiger Palm 100780 adds a 202090 stack; Blackout Kick 100784 consumes them into 228649 strikes;
--   every Blackout Kick impact rolls 12% to reset Rising Sun Kick 107428.
-- Ancient Teachings 388023: Tiger Palm, Blackout Kick, Rising Sun Kick 185099, Crackling Jade Lightning 117952 damage heals up to 5 injured
--   group members through 388024 for 25% of it, split evenly.
-- Crane Style 446260: Rising Sun Kick 107428 casts 191894 on 2 allies (injured first); Blackout Kick / Spinning Crane Kick 107270 on 1 by its
--   procs-per-minute (SpellProcsPerMinute 404).
-- Way of the Crane 388779: Tiger Palm strikes twice; Blackout Kick's extra targets take 20%; Spinning Crane Kick heals 1 injured ally through
--   389325 for 280% of its damage.
-- Healing Elixir 122280, Chi Warding 1277444, Silent Sanctuary 1266719: the self heals 428439 / 1277446 / 1266720.
-- Crashing Momentum 450335: 450334 only after Roll 109132 / Chi Torpedo 115008.
-- Save Them All 389579: the script failed Validate at every boot (the spell now works through aura 354); its binding goes.
-- Calming Coalescence 388218: Life Cocoon's script reads it; the spell_proc row (nothing to trigger) goes.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_monk_mastery_gust_of_mists', 'spell_monk_gust_of_mists_heal', 'spell_monk_teachings_of_the_monastery',
    'spell_monk_ancient_teachings', 'spell_monk_damage_share_heal', 'spell_monk_crane_style', 'spell_monk_crane_style_rising_sun_kick',
    'spell_monk_way_of_the_crane_tiger_palm', 'spell_monk_way_of_the_crane_blackout_kick', 'spell_monk_way_of_the_crane_spinning_crane_kick',
    'spell_monk_healing_elixir', 'spell_monk_chi_warding', 'spell_monk_silent_sanctuary', 'spell_monk_crashing_momentum', 'spell_monk_save_them_all');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(117907, 'spell_monk_mastery_gust_of_mists'),
(191894, 'spell_monk_gust_of_mists_heal'),
(116645, 'spell_monk_teachings_of_the_monastery'),
(388023, 'spell_monk_ancient_teachings'),
(388024, 'spell_monk_damage_share_heal'),
(389325, 'spell_monk_damage_share_heal'),
(446260, 'spell_monk_crane_style'),
(107428, 'spell_monk_crane_style_rising_sun_kick'),
(100780, 'spell_monk_way_of_the_crane_tiger_palm'),
(100784, 'spell_monk_way_of_the_crane_blackout_kick'),
(228649, 'spell_monk_way_of_the_crane_blackout_kick'),
(107270, 'spell_monk_way_of_the_crane_spinning_crane_kick'),
(122280, 'spell_monk_healing_elixir'),
(1277444, 'spell_monk_chi_warding'),
(1266719, 'spell_monk_silent_sanctuary'),
(450335, 'spell_monk_crashing_momentum');

-- ProcFlags 0 = the DB2 ProcTypeMask; Chance 0 = the DB2 ProcChance (Crane Style: its procs-per-minute 404).
-- SpellTypeMask 1 = damage; SpellPhaseMask 2 = hit; AttributesMask 2 = PROC_ATTR_TRIGGERED_CAN_PROC (228649, 185099, 107270 and the second
-- Tiger Palm are triggered casts).
-- 116645 family 53 word 0 0x410 = Tiger Palm 0x400 + Blackout Kick 0x10 (100784, 228649).
-- 388023 family 53 word 0 0x410 as above; word 1 0x81 = Rising Sun Kick 0x80 (185099) + Crackling Jade Lightning 0x1 (117952).
-- 446260 family 53 word 0 0x110 = Blackout Kick 0x10 + Spinning Crane Kick 0x100 (107270).
-- 117907 no family mask: the script passes only 115151 / 124682 (124682's word 1 bit 0x10000 is shared by 62 monk heals).
-- 122280 / 1277444: damage taken only (their DB2 masks also take helpful spells and periodic heals).
DELETE FROM `spell_proc` WHERE `SpellId` IN (117907, 116645, 388023, 446260, 122280, 1277444, 388218);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`,
    `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(117907, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0),
(116645, 0, 53, 0x410, 0, 0, 0, 0, 0, 1, 2, 0, 2, 0, 0, 0, 0, 0),
(388023, 0, 53, 0x410, 0x81, 0, 0, 0, 0, 1, 2, 0, 2, 0, 0, 0, 0, 0),
(446260, 0, 53, 0x110, 0, 0, 0, 0, 0, 1, 2, 0, 2, 0, 0, 0, 0, 0),
(122280, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0),
(1277444, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0);
