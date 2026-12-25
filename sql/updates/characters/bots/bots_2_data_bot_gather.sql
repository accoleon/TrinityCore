-- What the gather capacity lane starts from (BotGatherCapacity). The server writes what it learns as `source` = 'learned'.
-- bot_gather_incoming: the damage one living creature of the entry deals the tank and the other members a second at the key level,
-- after armor and before absorbs. other_scatter: how much it varies over what the healer's row gives (1: as any other).
-- other_spike: its largest hit on a member without healing. other_drop: how far one creature brings a member below the health it had,
-- healing counted (-1: not measured). spike_stack: the part of a drop each further creature adds. weight_s: the seconds behind the row.
-- bot_gather_tank and bot_gather_healer: what of it depends on who fights, by specialization. `measured` rows are pooled from recorded
-- gathers; `spells` rows are read from the class's abilities and are light, so the first fights move them. reach_slope: how the
-- tank's reach grows with the damage.

DELETE FROM `bot_gather_healer` WHERE `key_level`=24 AND `spec` IN (65, 264);
INSERT INTO `bot_gather_healer` (`spec`, `key_level`, `source`, `heal_health`, `others_reach`, `others_spread`, `weight_s`) VALUES
(65, 24, 'measured', 0.25, 0.65, 1.22, 3600),
(264, 24, 'measured', 0.27, 0.73, 0.99, 3600);

DELETE FROM `bot_gather_incoming` WHERE `key_level`=24 AND `source`='wcl:Rq8vjW6TXLaMwYPA#1' AND `entry` IN (241808, 241809, 241812, 241813, 241814, 241816, 241869, 241872, 241874, 241876, 241911, 244100, 244759, 244889, 245139, 245143, 245145, 245146, 245148, 245190, 245567, 245752, 245855, 246404, 248666, 250478, 272074);
INSERT INTO `bot_gather_incoming` (`entry`, `key_level`, `source`, `tank_dps`, `other_dps`, `other_scatter`, `other_spike`, `spike_from_s`, `spike_fights`, `spike_stack`, `other_drop`, `weight_s`) VALUES
(241808, 24, 'wcl:Rq8vjW6TXLaMwYPA#1', 122700, 0, 1, 0, 0, 10, 0.17, 210000, 60),
(241809, 24, 'wcl:Rq8vjW6TXLaMwYPA#1', 37504, 0, 1, 0, 0, 10, 0.17, 156000, 60),
(241812, 24, 'wcl:Rq8vjW6TXLaMwYPA#1', 311647, 310558, 1, 0, 0, 0, 0.17, -1, 60),
(241813, 24, 'wcl:Rq8vjW6TXLaMwYPA#1', 87965, 17949, 1, 418000, 0, 10, 0.17, 488000, 60),
(241814, 24, 'wcl:Rq8vjW6TXLaMwYPA#1', 49563, 0, 1, 313000, 0, 10, 0.17, 484000, 60),
(241816, 24, 'wcl:Rq8vjW6TXLaMwYPA#1', 78086, 55000, 1, 1071000, 0, 10, 0.17, 518000, 60),
(241869, 24, 'wcl:Rq8vjW6TXLaMwYPA#1', 199463, 74598, 1, 745000, 0, 10, 0.17, -1, 60),
(241872, 24, 'wcl:Rq8vjW6TXLaMwYPA#1', 95172, 0, 1, 0, 0, 10, 0.17, 0, 60),
(241874, 24, 'wcl:Rq8vjW6TXLaMwYPA#1', 72013, 1395, 1, 96000, 0, 10, 0.17, 217000, 60),
(241876, 24, 'wcl:Rq8vjW6TXLaMwYPA#1', 99283, 60603, 1, 635000, 0, 10, 0.17, 611000, 60),
(241911, 24, 'wcl:Rq8vjW6TXLaMwYPA#1', 100943, 154286, 1, 530000, 0, 10, 0.17, 480000, 60),
(244100, 24, 'wcl:Rq8vjW6TXLaMwYPA#1', 203537, 132512, 1, 0, 0, 0, 0.17, -1, 60),
(244759, 24, 'wcl:Rq8vjW6TXLaMwYPA#1', 6162, 7530, 1, 0, 0, 0, 0.17, -1, 60),
(244889, 24, 'wcl:Rq8vjW6TXLaMwYPA#1', 27954, 66142, 1, 0, 0, 0, 0.17, -1, 60),
(245139, 24, 'wcl:Rq8vjW6TXLaMwYPA#1', 28319, 0, 1, 242000, 0, 10, 0.17, -1, 60),
(245143, 24, 'wcl:Rq8vjW6TXLaMwYPA#1', 172222, 0, 1, 0, 0, 0, 0.17, -1, 60),
(245145, 24, 'wcl:Rq8vjW6TXLaMwYPA#1', 117140, 0, 1, 0, 0, 0, 0.17, -1, 60),
(245146, 24, 'wcl:Rq8vjW6TXLaMwYPA#1', 178794, 180103, 1, 1012000, 0, 10, 0.17, -1, 60),
(245148, 24, 'wcl:Rq8vjW6TXLaMwYPA#1', 74666, 0, 1, 0, 0, 0, 0.17, -1, 60),
(245190, 24, 'wcl:Rq8vjW6TXLaMwYPA#1', 92960, 0, 1, 0, 0, 0, 0.17, -1, 60),
(245567, 24, 'wcl:Rq8vjW6TXLaMwYPA#1', 0, 0, 1, 0, 0, 10, 0.17, 22000, 37),
(245752, 24, 'wcl:Rq8vjW6TXLaMwYPA#1', 78086, 55000, 1, 999000, 0, 10, 0.17, 518000, 60),
(245855, 24, 'wcl:Rq8vjW6TXLaMwYPA#1', 163490, 153689, 1, 1268000, 9.8, 10, 0.17, 924000, 60),
(246404, 24, 'wcl:Rq8vjW6TXLaMwYPA#1', 192633, 240211, 1, 0, 0, 0, 0.17, -1, 60),
(248666, 24, 'wcl:Rq8vjW6TXLaMwYPA#1', 15031, 73094, 1, 0, 0, 0, 0.17, -1, 60),
(250478, 24, 'wcl:Rq8vjW6TXLaMwYPA#1', 104463, 480000, 0.35, 808000, 0, 10, 0.17, 422000, 33),
(272074, 24, 'wcl:Rq8vjW6TXLaMwYPA#1', 151262, 494027, 1, 0, 0, 0, 0.17, -1, 26);

-- other_dps of the creatures of the first two gathers of Den of Nalorakk, the median of seven logged +20 runs over their first 260 seconds:
-- what the members beside the tank take from one, absorbed included, over the seconds it lives. The other columns are the +24 rows' at the
-- level multiplier's ratio (1.1^-4).
DELETE FROM `bot_gather_incoming` WHERE `key_level`=20 AND `source`='wcl:+20' AND `entry` IN (241813, 241814, 241816, 245855);
INSERT INTO `bot_gather_incoming` (`entry`, `key_level`, `source`, `tank_dps`, `other_dps`, `other_scatter`, `other_spike`, `spike_from_s`, `spike_fights`, `spike_stack`, `other_drop`, `weight_s`) VALUES
(241813, 20, 'wcl:+20', 60081, 14996, 1, 285500, 0, 10, 0.17, 333311, 60),
(241816, 20, 'wcl:+20', 53334, 64593, 1, 731507, 0, 10, 0.17, 353801, 60),
(245855, 20, 'wcl:+20', 111666, 123589, 1, 866061, 9.8, 10, 0.17, 631104, 60),
(241814, 20, 'wcl:+20', 33852, 7732, 1, 213783, 0, 10, 0.17, 330579, 60);

DELETE FROM `bot_gather_tank` WHERE `key_level`=24 AND `spec` IN (66, 73, 104, 250, 268, 581);
INSERT INTO `bot_gather_tank` (`spec`, `key_level`, `source`, `raw_share`, `reach`, `heal_taken`, `heal_dealt`, `heal_health`, `spread`, `reach_slope`, `weight_s`) VALUES
(66, 24, 'measured', 0.45, 0.38, 0.11, 0.04, 0, 0.9, 0, 1200),
(73, 24, 'spells', 0.66, 0.33, 0, 0, 0, 0.9, 0, 60),
(104, 24, 'measured', 0.4, 0.16, 0.09, 0, 0.041, 1.35, 0, 2375),
(250, 24, 'measured', 0.55, 0.22, 0.28, 0.02, 0, 1.15, 3, 3600),
(268, 24, 'measured', 1.6, 0.33, 0.3, 0.041, 0, 0.58, 0, 3600),
(581, 24, 'spells', 0.66, 0.66, 0, 0, 0, 0.9, 0, 60);
