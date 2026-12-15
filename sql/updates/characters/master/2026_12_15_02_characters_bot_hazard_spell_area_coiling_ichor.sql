-- The Twin Fangs, Ithraz: Coiling Ichor (1290814) is a 12 s aura whose areatrigger (42488, an 8 yd sphere attached to
-- the bearer) deals 1290878 every second to the players inside it, and leaves a Congealed Gore pool (1292505) where the
-- bearer stands when it expires. 1290878 is a single-target spell: the area's radius is the areatrigger's 8 yd. The
-- bearer takes it to the platform's edge, away from the raid.
DELETE FROM `bot_hazard_spell_area` WHERE `trigger_spell_id`=1290814;
INSERT INTO `bot_hazard_spell_area` (`trigger_spell_id`, `trigger_kind`, `area_spell_id`, `gather_entry`, `area_yd`, `comment`) VALUES
(1290814, 'aura', 1290878, 0, 8, 'The Venomous Abyss, Twin Fangs: Coiling Ichor -> 1290878 within 8 yd of the bearer for 12 s, a Congealed Gore pool at the bearer on expiry');
