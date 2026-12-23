-- the Bel'ameth (Amirdrassil, map 2444) portal network. Every portal is a type-22 gameobject whose
-- click spell force-casts (Effect 140) a teleport spell; the hub -> world teleports (Effect 15, TARGET_DEST_DB)
-- have no spell_target_position row, the world -> Bel'ameth dummies (Effect 3) are handled by
-- spell_belameth_portal_network (zone_moonglade.cpp), which casts effect 0's teleport spell. The dummies get a
-- row at their effect 0 landing too: the travel compiler follows the force-cast to the first spell with a row.
-- Gameobject positions: Zygor LibRover data_transit.lua 609-629 converted with uimap_world; z = vmap ground
-- (.bots position probe at the x,y). Landings: z = vmap ground + 0.2.
-- above 99307640 (highest guid in the 99307xxx block), 3 guids
-- Bel'ameth landing
-- hub -> world (Orientation = DB2 EffectPosFacing)
-- Stormwind mage tower portal room (the landing of 121857, 123071, 332487, 370477)
-- Mount Hyjal (vmap 1567.01)
-- Darkshore (vmap 0.74)
-- dummy: effect 0 landing
-- Val'sharah (vmap 140.48)
-- Feralas (vmap 9.79)
-- world -> Bel'ameth (eff0 / eff1 facing 1.032711 / 1.111251)
-- Darkshore
-- Val'sharah
-- Feralas

DELETE FROM `gameobject` WHERE `guid` IN (99307650, 99307651, 99307652);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99307650, 420914, 1, 7416.44, -454.81, 0.4, 1, 120, 255, 1),
(99307651, 420920, 1220, 2325.59, 6583.79, 147.3, 1, 120, 255, 1),
(99307652, 420983, 1, -4346.96, 2320.42, 10.6, 1, 120, 255, 1);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (433020, 444644, 444655, 444658, 444663);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(433020, 'spell_belameth_portal_network'),
(444644, 'spell_belameth_portal_network'),
(444655, 'spell_belameth_portal_network'),
(444658, 'spell_belameth_portal_network'),
(444663, 'spell_belameth_portal_network');

DELETE FROM `spell_target_position` WHERE `ID` IN (433012, 433017, 433020, 433021, 433022, 433024, 433037, 433055, 433171, 433174, 433910, 444643, 444644, 444654, 444655, 444656, 444658, 444662, 444663);
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`) VALUES
(433012, 0, 0, 0, -9041, 917.7, 66.7, 5.338089),
(433017, 0, 0, 1, 5534.17, -3624.85, 1567.2, 5.39045),
(433020, 0, 0, 1, 7413.85, -449.64, 0.9, 3.389604),
(433021, 0, 0, 1, 7413.85, -449.64, 0.9, 3.389604),
(433022, 0, 0, 1, 7413.85, -449.64, 0.9, 3.122569),
(433024, 0, 0, 1220, 2284.82, 6584.34, 140.7, 1.417731),
(433037, 0, 0, 2444, -1940.67, 6875.31, 183.2, 1.111251),
(433055, 0, 0, 2444, -1940.67, 6875.31, 183.2, 1.111251),
(433171, 0, 0, 1, -4300.16, 2304.44, 10, 4.673294),
(433174, 0, 0, 2444, -1940.67, 6875.31, 183.2, 1.111251),
(433910, 0, 0, 2444, -1940.67, 6875.31, 183.2, 1.111251),
(444643, 0, 0, 2444, -1940.67, 6875.31, 183.2, 1.032711),
(444644, 0, 0, 2444, -1940.67, 6875.31, 183.2, 1.032711),
(444654, 0, 0, 2444, -1940.67, 6875.31, 183.2, 1.032711),
(444655, 0, 0, 2444, -1940.67, 6875.31, 183.2, 1.032711),
(444656, 0, 0, 2444, -1940.67, 6875.31, 183.2, 1.032711),
(444658, 0, 0, 2444, -1940.67, 6875.31, 183.2, 1.032711),
(444662, 0, 0, 2444, -1940.67, 6875.31, 183.2, 1.032711),
(444663, 0, 0, 2444, -1940.67, 6875.31, 183.2, 1.032711);
