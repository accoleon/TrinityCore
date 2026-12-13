-- bot_boss_event_cast rows of Nek'zali the Soulcoiler and The Twin Fangs (raid finder wing 3316): the generated rows of
-- both scripts (2026_11_14_02) plus the follow-up hits their raid damage and tank hit events lead to. A row of target kind
-- 'other' at a later site than the event's cast row is that cast's follow-up hit (the timeline predicts nothing from an
-- 'other' row: BossCastTarget answers no target); the cooldown lane's sequence plan reads it as the event's damage and
-- its learned weight: a raid damage window, or a tank hit when the cast row is at the boss's victim. Caustic Deluge's
-- cast row is at the victim (Cast(SPELL_CAUSTIC_DELUGE, TankTarget())). REPLACE keeps the file idempotent.
REPLACE INTO `bot_boss_event_cast` (`script_name`,`event_id`,`spell_id`,`site`,`target_kind`,`source`) VALUES
('boss_nekzali_the_soulcoiler',1,1293664,0,'self','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:1355'),
('boss_nekzali_the_soulcoiler',2,1285681,0,'self','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:1361'),
('boss_nekzali_the_soulcoiler',2,1288772,1,'other','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:896'),
('boss_nekzali_the_soulcoiler',3,1287426,0,'self','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:1368'),
('boss_nekzali_the_soulcoiler',4,1292036,0,'self','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:1374'),
('boss_nekzali_the_soulcoiler',4,1292034,1,'other','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:5370'),
('boss_nekzali_the_soulcoiler',5,1295397,0,'self','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:1381'),
('boss_nekzali_the_soulcoiler',6,1290322,0,'aoe','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:1332'),
('boss_nekzali_the_soulcoiler',10,1288772,1,'other','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:896'),
('boss_nekzali_the_soulcoiler',10,1299673,0,'victim','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:1478'),
('boss_nekzali_the_soulcoiler',11,1287434,0,'other','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:1470'),
('boss_nekzali_the_soulcoiler',12,1289683,0,'self','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:1438'),
('boss_nekzali_the_soulcoiler',13,1284034,0,'self','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:912'),
('boss_nekzali_the_soulcoiler',14,1295397,0,'self','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:1402'),
('boss_twin_fangs',2,1289192,0,'victim','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:3215'),
('boss_twin_fangs',2,1289237,1,'other','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:5686'),
('boss_twin_fangs',3,1290480,2,'other','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:3228'),
('boss_twin_fangs',3,1291404,0,'self','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:3218'),
('boss_twin_fangs',3,1308122,1,'other','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:3227'),
('boss_twin_fangs',4,1290336,1,'other','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:3228'),
('boss_twin_fangs',4,1308122,0,'other','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:3227'),
('boss_twin_fangs',5,1290956,0,'self','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:3241'),
('boss_twin_fangs',5,1292806,1,'other','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:3241'),
('boss_twin_fangs',6,1295107,0,'victim','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:3250'),
('boss_twin_fangs',8,1288538,0,'other','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:3271'),
('boss_twin_fangs',9,1290809,0,'aoe','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:3274'),
('boss_twin_fangs',10,1290814,0,'other','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:3279'),
('boss_twin_fangs',11,1290516,0,'aoe','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:3282'),
('boss_twin_fangs',12,1290654,0,'aoe','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:3292'),
('boss_twin_fangs',13,1308556,0,'aoe','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:3308'),
('boss_twin_fangs',14,1294293,0,'other','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:3319'),
('boss_twin_fangs',14,1306872,1,'self','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:3326');
