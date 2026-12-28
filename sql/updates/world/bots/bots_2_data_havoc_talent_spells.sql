-- Havoc Demon Hunter: First Blood, Essence Break, Eye Beam, Throw Glaive and Aldrachi Reaver spell scripts.
-- Art of the Glaive, Warblade's Hunger and Incorruptible Spirit proc from Consume Soul (class mask 0x100000); every listed talent procs from the
-- triggered spells that carry its damage or heal (AttributesMask 0x2). Shattered Destiny counts the Fury of a cast once, not once
-- for each enemy the cast hits (SpellPhaseMask 1).

DELETE FROM `spell_proc` WHERE `SpellId` IN (388108, 388116, 442290, 442502, 442736, 442806);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `AttributesMask`) VALUES
(388108, 0, 0, 0, 0, 1, 2, 2),
(388116, 0, 0, 0, 0, 7, 1, 0),
(442290, 0, 107, 1048576, 17408, 7, 2, 2),
(442502, 0, 107, 1048576, 0, 7, 0, 2),
(442736, 0, 107, 1048576, 17408, 2, 2, 2),
(442806, 1, 0, 0, 0, 1, 2, 2);
UPDATE `spell_proc` SET `ProcFlags`=69904, `AttributesMask`=2 WHERE `SpellId`=388106;

DELETE FROM `spell_script_names` WHERE `spell_id` IN (162794, 198030, 199547, 201427, 201428, 222031, 227518, 255260, 320338, 337819, 370965, 388106, 388108, 391374, 391378, 393035, 393054, 393055, 442290, 442294, 442736, 442806, 444979, 1245759, 1266619, 1287949);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((192611, 'spell_dh_chaotic_disposition'), (195072, 'spell_dh_fel_rush'), (179057, 'spell_dh_focused_ire'), (1234195, 'spell_dh_focused_ire'), (188499, 'spell_dh_havoc_blade_dance'), (198793, 'spell_dh_exergy'), (198793, 'spell_dh_initiative_vengeful_retreat'), (199552, 'spell_dh_havoc_strike'), (200685, 'spell_dh_havoc_strike'), (210152, 'spell_dh_havoc_blade_dance'), (210153, 'spell_dh_havoc_strike'), (210155, 'spell_dh_havoc_strike'), (232893, 'spell_dh_warblades_hunger_felblade'), (258860, 'spell_dh_chaotic_disposition'), (258860, 'spell_dh_cycle_of_hatred'), (258920, 'spell_dh_immolation_aura_initial'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(162794, 'spell_dh_havoc_chaos_strike'),
(179057, 'spell_dh_focused_ire'),
(188499, 'spell_dh_havoc_blade_dance'),
(192611, 'spell_dh_chaotic_disposition'),
(195072, 'spell_dh_fel_rush'),
(198030, 'spell_dh_chaotic_disposition'),
(198030, 'spell_dh_eye_beam_final_breath'),
(198793, 'spell_dh_exergy'),
(198793, 'spell_dh_initiative_vengeful_retreat'),
(199547, 'spell_dh_chaotic_disposition'),
(199547, 'spell_dh_havoc_strike'),
(199552, 'spell_dh_havoc_strike'),
(200685, 'spell_dh_havoc_strike'),
(201427, 'spell_dh_havoc_chaos_strike'),
(201428, 'spell_dh_chaotic_disposition'),
(201428, 'spell_dh_havoc_strike'),
(210152, 'spell_dh_havoc_blade_dance'),
(210153, 'spell_dh_havoc_strike'),
(210155, 'spell_dh_havoc_strike'),
(222031, 'spell_dh_chaotic_disposition'),
(222031, 'spell_dh_havoc_strike'),
(227518, 'spell_dh_chaotic_disposition'),
(227518, 'spell_dh_havoc_strike'),
(232893, 'spell_dh_warblades_hunger_felblade'),
(255260, 'spell_dh_chaos_brand'),
(258860, 'spell_dh_chaotic_disposition'),
(258860, 'spell_dh_cycle_of_hatred'),
(258920, 'spell_dh_immolation_aura_initial'),
(320338, 'spell_dh_essence_break_debuff'),
(337819, 'spell_dh_havoc_throw_glaive'),
(370965, 'spell_dh_exergy'),
(370965, 'spell_dh_havoc_the_hunt'),
(388106, 'spell_dh_soulscar'),
(388108, 'spell_dh_initiative'),
(391374, 'spell_dh_chaotic_disposition'),
(391374, 'spell_dh_havoc_strike'),
(391378, 'spell_dh_chaotic_disposition'),
(391378, 'spell_dh_havoc_strike'),
(393035, 'spell_dh_havoc_throw_glaive'),
(393054, 'spell_dh_chaotic_disposition'),
(393054, 'spell_dh_havoc_strike'),
(393055, 'spell_dh_chaotic_disposition'),
(393055, 'spell_dh_havoc_strike'),
(442290, 'spell_dh_art_of_the_glaive'),
(442294, 'spell_dh_reavers_glaive'),
(442736, 'spell_dh_incorruptible_spirit'),
(442806, 'spell_dh_wounded_quarry'),
(444979, 'spell_dh_preemptive_strike'),
(1234195, 'spell_dh_focused_ire'),
(1245759, 'spell_dh_chaotic_disposition'),
(1266619, 'spell_dh_first_in_last_out_shield'),
(1287949, 'spell_dh_chaotic_disposition'),
(1287949, 'spell_dh_eye_beam_final_breath');

-- Metamorphosis 191427 and 191428 land with 200166, which strikes and stuns the enemies within 8 yd; both name row 9 for their leap.
UPDATE `jump_charge_params` SET `triggerSpellId`=200166 WHERE `id`=9;
