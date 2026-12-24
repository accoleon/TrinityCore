-- Arms: Overwhelming Blades 444772 (Bladestorm strikes and Reap the Storm apply Overwhelmed 445836), Master of Warfare 1269307
-- (Heroic Strike grants Heroic Might 1292058). Retribution, Herald of the Sun: Endless Gleam 1263787 (Divine Storm and the
-- Verdicts extend Dawnlight), Walk Into Light 1263782 (Hammer of Wrath during the wings casts Blade of Justice; the wings grant
-- Holy Power and Blessing of An'she), Blessing of An'she 445200 (periodic proc of 445206).
-- Executioner's Precision 386634: Execute 163201 (SpellClassMask word 2 0x4000) as well as Massacre's Execute 281000 (0x40000).
-- Blessing of An'she 445200: its client data procs on dealt periodic damage and healing at 2 procs per minute; the aura has no
-- proc-capable effect, so the row makes it proc.

-- Dawnlight 431380's dealt ticks radiate (431399) through the hidden aura 431581, linked to the talent 431377; they link the paladin (Sun's
-- Avatar 431911); Sun Sear 431413 and Second Sunrise 431474 ride
-- Divine Storm and Hammer of Wrath. Burn to Ash 446663 has no proc data: it procs on dealt critical periodic damage.

DELETE FROM `spell_proc` WHERE `SpellId` IN (431581, 445200, 446663);
INSERT INTO `spell_proc` (`SpellId`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `Chance`) VALUES
(431581, 262144, 1, 2, 0, 0),
(445200, 2359296, 3, 2, 0, 0),
(446663, 262144, 1, 2, 2, 100);
UPDATE `spell_proc` SET `SpellFamilyMask2`=278528 WHERE `SpellId`=386634;

DELETE FROM `spell_script_names` WHERE `spell_id` IN (431380, 431399, 431581, 431911, 445200, 446005, 446663);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((24275, 'spell_pal_herald_strikes'), (53385, 'spell_pal_herald_strikes'), (24275, 'spell_pal_walk_into_light_hammer'), (31884, 'spell_pal_walk_into_light_wings'), (50622, 'spell_warr_overwhelming_blades'), (53385, 'spell_pal_endless_gleam'), (85256, 'spell_pal_endless_gleam'), (231895, 'spell_pal_walk_into_light_wings'), (383328, 'spell_pal_endless_gleam'), (1269383, 'spell_warr_heroic_might'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(24275, 'spell_pal_herald_strikes'),
(24275, 'spell_pal_walk_into_light_hammer'),
(31884, 'spell_pal_walk_into_light_wings'),
(50622, 'spell_warr_overwhelming_blades'),
(53385, 'spell_pal_endless_gleam'),
(53385, 'spell_pal_herald_strikes'),
(85256, 'spell_pal_endless_gleam'),
(231895, 'spell_pal_walk_into_light_wings'),
(383328, 'spell_pal_endless_gleam'),
(431380, 'spell_pal_dawnlight_damage'),
(431399, 'spell_pal_dawnlight_area'),
(431581, 'spell_pal_dawnlight_radiance'),
(431911, 'spell_pal_suns_avatar_damage'),
(445200, 'spell_pal_blessing_of_anshe'),
(446005, 'spell_warr_overwhelming_blades'),
(446663, 'spell_pal_burn_to_ash'),
(1269383, 'spell_warr_heroic_might');

-- type 2: the aura comes and goes with the talent's
DELETE FROM `spell_linked_spell` WHERE `spell_trigger`=431377 AND `spell_effect`=431581;
INSERT INTO `spell_linked_spell` (`spell_trigger`, `spell_effect`, `type`, `comment`) VALUES
(431377, 431581, 2, 'Dawnlight: the ticks'' damage radiates to nearby enemies');
