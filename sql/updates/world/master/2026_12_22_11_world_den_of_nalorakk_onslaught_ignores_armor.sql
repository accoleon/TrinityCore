-- Den of Nalorakk: Overwhelming Onslaught's hit 1297793 is physical and is not reduced by armor. In the stored Mythic+ kills the
-- share of the unmitigated hit that reaches a member behind the barrier, over the 0.2 the barrier leaves, is 0.81 on cloth (87
-- hits), 0.83 on mail (306), 0.77 on leather (385), 0.80 on plate (278) and 0.76 on the tanks (264).
DELETE FROM `spell_custom_attr` WHERE `entry`=1297793;
INSERT INTO `spell_custom_attr` (`entry`,`attributes`) VALUES
(1297793,0x00008000);
