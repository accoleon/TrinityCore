-- The area strike a spell's script casts round the caster, or a worn proc round the target, which no effect of the spell names. The
-- bots keep such a spell off a creature under the party's crowd control and off creatures nobody has pulled
-- (BotDungeonMgr::EnemyAreaRadius, ProcOpenAllowed). A row with needs_aura counts while the caster has that aura.

DELETE FROM `bot_spell_strike_area` WHERE (`spell_id`, `needs_aura`) IN ((7384, 262150), (13877, 0), (26573, 0), (13877, 381878), (22568, 1263657), (163201, 444769), (281000, 444769), (441591, 1263657), (1291718, 1291718), (1310082, 1310082), (1310208, 1310208));
INSERT INTO `bot_spell_strike_area` (`spell_id`, `strike_spell_id`, `needs_aura`, `comment`) VALUES
(7384, 315961, 262150, 'Overpower with Dreadnaught: the wave through the target (spell_warr_dreadnaught)'),
(13877, 331850, 0, 'Blade Flurry (spell_rog_blade_flurry_cast)'),
(13877, 429951, 381878, 'Blade Flurry with Deft Maneuvers (spell_rog_blade_flurry_cast)'),
(22568, 1263908, 1263657, 'Ferocious Bite with Unseen Predator: Unseen Swipe (spell_dru_ferocious_bite_talents)'),
(26573, 81297, 0, 'Consecration (areatrigger_pal_consecration)'),
(163201, 446005, 444769, 'Execute with Imminent Demise: Reap the Storm (spell_warr_sudden_death_spent)'),
(281000, 446005, 444769, 'Execute with Imminent Demise: Reap the Storm (spell_warr_sudden_death_spent)'),
(441591, 1263908, 1263657, 'Ravage with Unseen Predator: Unseen Swipe (spell_dru_ferocious_bite_talents)'),
(1291718, 1306639, 1291718, 'Venomfang: Venomfang Burst (spell_item_venomfang_debuff)'),
(1310082, 1310088, 1310082, 'Call the Swarm: Acidbrood Scourge (spell_item_midnight_aoe_damage_proc)'),
(1310208, 1310209, 1310208, 'Void Eruption (spell_item_midnight_aoe_damage_proc)');
