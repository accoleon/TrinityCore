-- The MOTHERLODE!! (map 1594) instance/boss script registration +
-- telegraph areatriggers + encounter world states.
-- Verbatim from third-party-cores/stefalwow @ 33d5265bc037
-- sql/custom/world/World/Zandalar/TheMotherlode/TheMotherlode_Main.sql.
-- The MOTHERLODE!! - Database Setup (Map 1594)
-- Registers the native instance script, binds the four boss
-- creature entries to their BossAI scripts and installs the
-- custom telegraph areatriggers used by the encounter scripts.
-- Boss/add spawns are expected to come from the world database
-- (TDB). Required creature_template entries:
-- Bosses: 129214, 129227, 129231, 129232
-- Adds: 129246 (Footbomb), 140636 (Coin Pile),
-- 129802 (Earthrager), 141303 (B.O.O.M.B.A.),
-- 131247 (Skyscorcher)
-- Verify with: SELECT entry, guid FROM creature WHERE map = 1594;
-- If any creature row carries its own ScriptName it overrides the
-- template value - clear stale per-spawn bindings if present.
-- instance_template: Register Map 1594 with our InstanceScript
-- creature_template: Boss script bindings
-- World States
-- areatrigger_template + areatrigger_create_properties:
-- circular warning decals (4y radius, SpellForVisuals-driven) used by the
-- MOTHERLODE telegraphs. Create-properties ids 91400201-91400211, IsCustom = 1.
-- Coin Impact (Pummeler) -- 16261 for Mithic
-- Footbomb Blast (Pummeler)
-- Shocking Claw (Pummeler)
-- Tectonic Smash (Azerokk)
-- Catalyst Fire (Rixxa)
-- Propellant Jet (Rixxa)
-- Missile Blast (Razdunk)
-- Big Red Rocket (Razdunk)
-- Drill Smash (Razdunk)
-- (91400204,1,91400204,1,0,0,0,0,0,-1,0,0,268078,0,1.0,0,0,4.0,4.0,0.0,0.0,0.0,0.0,0.0,0.0,'',0),
-- (91400207,1,91400207,1,0,0,0,0,0,-1,0,0,263521,0,1.0,0,0,4.0,4.0,0.0,0.0,0.0,0.0,0.0,0.0,'',0),

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (1409, 5500, 12208, 12307, 12803, 14739, 15055, 15262, 15623);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `SpellForVisuals`, `Speed`, `SpeedIsTime`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `VerifiedBuild`) VALUES
(1409, 0, 16446, 0, 268078, 8000, 1, 0, 1, 1, 69814),
(5500, 0, 10202, 0, 263521, 2000, 6, 0, 1, 1, 69814),
(12208, 1, 12208, 1, 259787, 1, 0, 4, 4, 0, 0),
(12307, 1, 12307, 1, 260669, 1, 0, 4, 4, 0, 0),
(12803, 1, 12803, 1, 264456, 1, 0, 4, 4, 0, 0),
(14739, 1, 14739, 1, 277289, 1, 0, 4, 4, 0, 0),
(15055, 1, 15055, 1, 282463, 1, 0, 4, 4, 0, 0),
(15262, 1, 15262, 1, 284285, 1, 0, 4, 4, 0, 0),
(15623, 1, 15623, 1, 287073, 1, 0, 4, 4, 0, 0);

DELETE FROM `areatrigger_template` WHERE `Id` IN (10202, 12208, 12803, 14739, 15055, 15262, 15623, 16446);
DELETE FROM `areatrigger_template` WHERE `Id`=12307 AND `IsCustom`=1;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `VerifiedBuild`) VALUES
(10202, 0, 69814),
(12208, 1, 0),
(12307, 1, 0),
(12803, 1, 0),
(14739, 1, 0),
(15055, 1, 0),
(15262, 1, 0),
(15623, 1, 0),
(16446, 0, 69814);

UPDATE `creature_template` SET `unit_flags`=64, `unit_flags2`=0, `ScriptName`='boss_coin_operated_crowd_pummeler' WHERE `entry`=129214;
UPDATE `creature_template` SET `ScriptName`='boss_azerokk' WHERE `entry`=129227;
UPDATE `creature_template` SET `ScriptName`='boss_rixxa_fluxflame' WHERE `entry`=129231;
UPDATE `creature_template` SET `ScriptName`='boss_mogul_razdunk' WHERE `entry`=129232;

DELETE FROM `instance_template` WHERE `map`=1594;
INSERT INTO `instance_template` (`map`, `parent`, `script`) VALUES
(1594, 0, 'custom_instance_the_motherlode');
