-- bot_boss_event_cast rows of Nek'zali the Soulcoiler and The Twin Fangs (raid finder wing 3316). The script casts
-- through its own Cast() helper, which the generator (tools/boss-event-compiler) does not read, so these rows are
-- written here. A cast row is the spell the event's case casts; a row of target kind 'other' is the follow-up hit that
-- event leads to (the timeline predicts nothing from it: BossCastTarget answers no target), read by the cooldown lane's
-- sequence plan as the event's raid damage and its learned weight. A 'victim' cast with no hit row is a tank hit the
-- external lane answers ahead.
DELETE FROM `bot_boss_event_cast` WHERE `script_name` IN ('boss_nekzali_the_soulcoiler', 'boss_twin_fangs');
INSERT INTO `bot_boss_event_cast` (`script_name`,`event_id`,`spell_id`,`site`,`target_kind`,`source`) VALUES
-- EVENT_IGNITION_PRECAST: Soulcoil Ignition's 3 s precast
('boss_nekzali_the_soulcoiler',1,1293664,0,'self','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:1355'),
-- EVENT_IGNITION: Soulcoil Ignition, five Soulcoil Rites over its 4 s
('boss_nekzali_the_soulcoiler',2,1285681,0,'self','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:1361'),
('boss_nekzali_the_soulcoiler',2,1288772,1,'other','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:896'),
-- EVENT_INVOKE: the 5 s cast, a Soulcoil Rite when it completes
('boss_nekzali_the_soulcoiler',10,1299673,0,'victim','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:1478'),
('boss_nekzali_the_soulcoiler',10,1288772,1,'other','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:896'),
-- Vexhul EVENT_CAUSTIC_DELUGE: 1 s cast at the tank, 5 s of ticks on it
('boss_twin_fangs',2,1289192,0,'victim','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:3215'),
-- Vexhul EVENT_VENOMOUS_EMERGENCE: the 3 s cast, then Venomous Emergence and an Eternal Venom stack on every player
('boss_twin_fangs',3,1291404,0,'self','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:3218'),
('boss_twin_fangs',3,1308122,1,'other','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:3227'),
('boss_twin_fangs',3,1290480,2,'other','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:3228'),
-- Vexhul EVENT_STIR_THE_DEPTHS: 6 s aura, raid damage (1292806) every 2 s
('boss_twin_fangs',5,1290956,0,'self','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:3241'),
('boss_twin_fangs',5,1292806,1,'other','src/server/scripts/QuelThalas/TheVenomousAbyss/boss_the_venomous_abyss.cpp:3241');
