-- Den of Nalorakk: Avatar of Determination 241869 casts Pulverize 1240280 for 4 s; it hits every enemy within 12 yd of the
-- Avatar and stuns them for 4 s. The bots see the area as a ground hazard while the cast is in progress and walk out of it.
DELETE FROM `bot_hazard_spell_area` WHERE `trigger_spell_id`=1240280;
INSERT INTO `bot_hazard_spell_area` (`trigger_spell_id`, `trigger_kind`, `area_spell_id`, `gather_entry`, `comment`) VALUES
(1240280, 'cast', 1240280, 0, 'Den of Nalorakk, Avatar of Determination: Pulverize, 12 yd around the Avatar on completion');
