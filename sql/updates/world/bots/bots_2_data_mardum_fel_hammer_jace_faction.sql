-- Mardum, The Fel Hammer: Jace Darkweaver 97959 fights beside Kayn 97244, Allari 97962 and Kor'vas 98712 against
-- Brood Queen Tyranna 93802 once The Keystone (38728) is accepted from Cyana 97297. The template carried faction 954
-- (Tyranna's own demon faction 73, hostile to players), so npc_cyana_nightglaive_fel_hammer could not engage him with
-- her and the bots on the deck saw him as an enemy. He takes 2843, the faction of the other three Fel Hammer Illidari.

UPDATE `creature_template` SET `faction`=2843, `unit_flags`=0, `unit_flags2`=0 WHERE `entry`=97959;
