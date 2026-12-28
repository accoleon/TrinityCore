-- Assassination Rogue: the combo points, poisons and bleeds of its talents, Deathmark, Kingsbane and the Deathstalker talents.

-- The weapon poisons of a class take each other's place by script: Dragon-Tempered Blades lets the weapons carry one more of each class.
DELETE FROM `spell_group` WHERE `id` IN (1500, 1501);
DELETE FROM `spell_group_stack_rules` WHERE `group_id` IN (1500, 1501);

-- Seal Fate: direct critical strikes. Momentum of Despair: critical strikes of Fan of Knives.
-- Caustic Spatter: any rogue ability; its script asks for Nature damage. Without a row the class mask of the spells it strengthens (EFFECT_2)
-- limits what it splashes, which leaves out Hunt Them Down, Deathstalker's Mark and Implacable Strikes.
DELETE FROM `spell_proc` WHERE `SpellId` IN (14190, 421976, 457067);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask1`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `Chance`) VALUES
(14190, 0, 0, 1, 2, 2, 100),
(421976, 8, 0, 1, 2, 0, 100),
(457067, 8, 0x40000, 1, 2, 2, 100);
UPDATE `spell_proc` SET `DisableEffectsMask` = 0x1E WHERE `SpellId` = 421976;

DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((408, 'spell_rog_deathstalker_finisher'), (703, 'spell_rog_assassination_target_periodic_damage'), (703, 'spell_rog_garrote'), (1329, 'spell_rog_unshakeable_drive'), (1943, 'spell_rog_assassination_target_periodic_damage'), (1943, 'spell_rog_deathstalker_finisher'), (1943, 'spell_rog_rupture_duration'), (2818, 'spell_rog_assassination_target_periodic_damage'), (2818, 'spell_rog_lethal_poison_application'), (2823, 'spell_rog_weapon_poison'), (3408, 'spell_rog_weapon_poison'), (5761, 'spell_rog_weapon_poison'), (8679, 'spell_rog_weapon_poison'), (8680, 'spell_rog_assassination_target_damage'), (8680, 'spell_rog_lethal_poison_application'), (11327, 'spell_rog_improved_garrote'), (14190, 'spell_rog_seal_fate'), (32645, 'spell_rog_assassination_target_damage'), (32645, 'spell_rog_deathstalker_finisher'), (51723, 'spell_rog_fan_of_knives'), (113780, 'spell_rog_assassination_target_damage'), (255546, 'spell_rog_assassination_target_damage'), (315584, 'spell_rog_weapon_poison'), (315585, 'spell_rog_assassination_target_damage'), (315585, 'spell_rog_lethal_poison_application'), (360194, 'spell_rog_assassination_target_periodic_damage'), (360194, 'spell_rog_deathmark'), (381637, 'spell_rog_weapon_poison'), (381664, 'spell_rog_weapon_poison'), (381801, 'spell_rog_dragon_tempered_blades'), (383414, 'spell_rog_assassination_target_damage'), (383414, 'spell_rog_lethal_poison_application'), (385627, 'spell_rog_assassination_target_damage'), (385627, 'spell_rog_assassination_target_periodic_damage'), (385627, 'spell_rog_kingsbane_strike'), (385627, 'spell_rog_kingsbane_aura'), (421976, 'spell_rog_caustic_spatter'), (421979, 'spell_rog_caustic_spatter_damage'), (457054, 'spell_rog_hunt_them_down'), (457055, 'spell_rog_singular_focus'), (457129, 'spell_rog_deathstalkers_mark'), (457157, 'spell_rog_assassination_target_damage'), (457193, 'spell_rog_assassination_target_damage'), (1247227, 'spell_rog_crimson_tempest'), (1265794, 'spell_rog_assassination_target_damage'), (1273061, 'spell_rog_assassination_target_damage'), (1273061, 'spell_rog_mass_casualty'), (1293340, 'spell_rog_mark_for_death'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(408, 'spell_rog_deathstalker_finisher'),
(703, 'spell_rog_assassination_target_periodic_damage'),
(703, 'spell_rog_garrote'),
(1329, 'spell_rog_unshakeable_drive'),
(1943, 'spell_rog_assassination_target_periodic_damage'),
(1943, 'spell_rog_deathstalker_finisher'),
(1943, 'spell_rog_rupture_duration'),
(2818, 'spell_rog_assassination_target_periodic_damage'),
(2818, 'spell_rog_lethal_poison_application'),
(2823, 'spell_rog_weapon_poison'),
(3408, 'spell_rog_weapon_poison'),
(5761, 'spell_rog_weapon_poison'),
(8679, 'spell_rog_weapon_poison'),
(8680, 'spell_rog_assassination_target_damage'),
(8680, 'spell_rog_lethal_poison_application'),
(11327, 'spell_rog_improved_garrote'),
(14190, 'spell_rog_seal_fate'),
(32645, 'spell_rog_assassination_target_damage'),
(32645, 'spell_rog_deathstalker_finisher'),
(51723, 'spell_rog_fan_of_knives'),
(113780, 'spell_rog_assassination_target_damage'),
(255546, 'spell_rog_assassination_target_damage'),
(315584, 'spell_rog_weapon_poison'),
(315585, 'spell_rog_assassination_target_damage'),
(315585, 'spell_rog_lethal_poison_application'),
(360194, 'spell_rog_assassination_target_periodic_damage'),
(360194, 'spell_rog_deathmark'),
(381637, 'spell_rog_weapon_poison'),
(381664, 'spell_rog_weapon_poison'),
(381801, 'spell_rog_dragon_tempered_blades'),
(383414, 'spell_rog_assassination_target_damage'),
(383414, 'spell_rog_lethal_poison_application'),
(385627, 'spell_rog_assassination_target_damage'),
(385627, 'spell_rog_assassination_target_periodic_damage'),
(385627, 'spell_rog_kingsbane_strike'),
(385627, 'spell_rog_kingsbane_aura'),
(421976, 'spell_rog_caustic_spatter'),
(421979, 'spell_rog_caustic_spatter_damage'),
(457054, 'spell_rog_hunt_them_down'),
(457055, 'spell_rog_singular_focus'),
(457129, 'spell_rog_deathstalkers_mark'),
(457157, 'spell_rog_assassination_target_damage'),
(457193, 'spell_rog_assassination_target_damage'),
(1247227, 'spell_rog_crimson_tempest'),
(1265794, 'spell_rog_assassination_target_damage'),
(1273061, 'spell_rog_assassination_target_damage'),
(1273061, 'spell_rog_mass_casualty'),
(1293340, 'spell_rog_mark_for_death');
