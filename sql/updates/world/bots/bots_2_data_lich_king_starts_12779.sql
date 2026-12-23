-- An End To All Things... (12779) is started by The Lich King 29110 at Death's Breach (phases 175/176),
-- who ends 12778; the Acherus Lich King 25462 (phases 169/171) is invisible in the chapter III/IV phase 175.

DELETE FROM `creature_queststarter` WHERE `id`=29110 AND `quest`=12779;
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(29110, 12779);
