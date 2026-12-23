-- 12.1 class set bonuses: Affliction (Unstable Empowerment from active Unstable Affliction stacks, Seed of Corruption's
-- Unstable Affliction), Beast Mastery (Barbed Shot's extra Stomp, Cobra Fang), Marksmanship (Explosive Shot bursts
-- shorten Aimed Shot and Rapid Fire), Survival (Boomstick extends Mongoose Fury), Balance (Starfall's instant strike,
-- Akil'zon's Clarity in Eclipse), Windwalker (Fists of Fury's opening strike, 1297033 stacks on Rising Sun Kick and
-- Spinning Crane Kick), Mistweaver (free Rising Sun Kick / Rushing Wind Kick), Vengeance (Soul Cleave extends Sigil of
-- Flame, Immolation Aura and Sigil of Spite against Sigil of Flame targets), Discipline (Penance shortens Mind Blast,
-- Mind Blast empowers Power Word: Shield), Outlaw (free maximum combo point Dispatch).
-- Outlaw 4-piece: Sinister Strike (SpellFamilyMask3 0x4) and Ambush (SpellFamilyMask0 0x200) hits at the effect's 20%.
-- 1301405: its one charge is spent by Dispatch (SpellFamilyMask3 0x10000).
-- 1307795: its one charge is spent by Power Word: Shield (SpellFamilyMask0 0x1).

DELETE FROM `spell_proc` WHERE `SpellId` IN (1296589, 1301405, 1307795);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask3`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `Chance`, `Charges`) VALUES
(1296589, 8, 512, 4, 16, 1, 2, 20, 0),
(1301405, 8, 0, 65536, 16, 1, 2, 100, 1),
(1307795, 6, 1, 0, 16384, 7, 2, 100, 1);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (201754, 1296589, 1296624, 1301768);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((8092, 'spell_pri_mind_blast_tier_set'), (27243, 'spell_warl_seed_of_corruption_tier_set'), (47540, 'spell_pri_penance_tier_set'), (48517, 'spell_dru_eclipse_tier_set'), (48518, 'spell_dru_eclipse_tier_set'), (101546, 'spell_monk_spinning_crane_kick_channel_tier_set'), (107270, 'spell_monk_spinning_crane_kick_tier_set'), (107428, 'spell_monk_mistweaver_tier_set_4pc'), (185099, 'spell_monk_rising_sun_kick_tier_set'), (191034, 'spell_dru_starfall_tier_set'), (193455, 'spell_hun_cobra_shot_tier_set'), (228477, 'spell_dh_soul_cleave_tier_set'), (258922, 'spell_dh_vengeance_tier_set_4pc'), (389860, 'spell_dh_vengeance_tier_set_4pc'), (467307, 'spell_monk_mistweaver_tier_set_4pc'), (1259790, 'spell_warl_unstable_affliction_tier_set'), (1261193, 'spell_hun_boomstick_tier_set'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(8092, 'spell_pri_mind_blast_tier_set'),
(27243, 'spell_warl_seed_of_corruption_tier_set'),
(47540, 'spell_pri_penance_tier_set'),
(48517, 'spell_dru_eclipse_tier_set'),
(48518, 'spell_dru_eclipse_tier_set'),
(101546, 'spell_monk_spinning_crane_kick_channel_tier_set'),
(107270, 'spell_monk_spinning_crane_kick_tier_set'),
(107428, 'spell_monk_mistweaver_tier_set_4pc'),
(185099, 'spell_monk_rising_sun_kick_tier_set'),
(191034, 'spell_dru_starfall_tier_set'),
(193455, 'spell_hun_cobra_shot_tier_set'),
(201754, 'spell_hun_stomp_tier_set'),
(228477, 'spell_dh_soul_cleave_tier_set'),
(258922, 'spell_dh_vengeance_tier_set_4pc'),
(389860, 'spell_dh_vengeance_tier_set_4pc'),
(467307, 'spell_monk_mistweaver_tier_set_4pc'),
(1259790, 'spell_warl_unstable_affliction_tier_set'),
(1261193, 'spell_hun_boomstick_tier_set'),
(1296589, 'spell_rog_outlaw_tier_set_4pc'),
(1296624, 'spell_monk_windwalker_tier_set_4pc'),
(1301768, 'spell_dru_akilzons_clarity');
