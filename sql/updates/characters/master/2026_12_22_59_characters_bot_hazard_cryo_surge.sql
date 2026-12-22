-- Den of Nalorakk, Glacial Revenant 241876: Cryo Surge 1239860 strikes every second with 1239871 round its bearer (4 yd,
-- spell_den_of_nalorakk_cryo_surge). The bearer takes it away from the other members.
DELETE FROM `bot_hazard_spell_area` WHERE `trigger_spell_id` = 1239860 AND `trigger_kind` = 'aura';
INSERT INTO `bot_hazard_spell_area` (`trigger_spell_id`,`trigger_kind`,`area_spell_id`,`gather_entry`,`area_yd`,`drop_edge`,`by_centre`,`comment`) VALUES
(1239860,'aura',1239871,0,4,0,0,'Den of Nalorakk, Glacial Revenant: Cryo Surge -> 1239871 round the bearer every second');
