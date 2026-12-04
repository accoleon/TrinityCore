-- Training Wings 70061: the Ruby Whelplings 193979 in the training grounds (Waking Shores) are chosen by a click.
-- The click casts Summon Ruby Whelp 382680 on the clicker: its effects credit 193979 ("Ruby Whelpling chosen",
-- objective 429779) and 193978, and its linked-summon aura triggers 382681, which summons the whelp 186771.
-- The click is offered while 70061 is in the log and incomplete, also after objective 429779 is credited: a rider who
-- lost the whelp (logout, death, leaving the seat, a server restart) clicks a whelpling again, as on retail, and the
-- re-cast kill credit on the full objective changes nothing.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 16777216 WHERE `entry` = 193979;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 193979;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(193979, 382680, 3, 0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` = 193979;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(18, 193979, 382680, 0, 0, 47, 0, 70061, 8, 0, 0, 0, 0, '', 'Ruby Whelpling spellclick: quest 70061 Training Wings incomplete');

-- Summon Ruby Whelp 382681 seats its caster in seat 0 of the whelp it summons (SummonProperties 6048: Control 4 vehicle;
-- the effect value is the seat number).
DELETE FROM `summon_properties_addon` WHERE `SummonPropertiesId` = 6048;
INSERT INTO `summon_properties_addon` (`SummonPropertiesId`, `EffectValueType`) VALUES
(6048, 3);

-- The Ruby Whelpling 186771 is the rider's vehicle: the rider flies it and its bar holds Burning Bark 382778, Speed of
-- Flight 383137 and Call of Life 383133 (in that order, as the retail vehicle bar shows them).
-- The VehicleId is chosen, not sourced: Vehicle.db2 row 7745 (a server-only value no public source lists). It is an
-- unused Dragonflight-era row with one seat (VehicleSeat 22791: CAN_CONTROL, HIDE_PASSENGER, DISABLE_GRAVITY,
-- CAN_ENTER_OR_EXIT, CAN_CAST - the rider steers, is hidden and gets the vehicle action bar with an exit button)
-- and free pitching (ALLOW_PITCHING, FULLSPEEDPITCHING, pitch -90..90 degrees) for a flying ride, with a close camera
-- (seat zoom 3-12) for a small creature; this matches the retail quest, where the player becomes the whelp and flies it
-- up the Ruby Lifeshrine's walls.
UPDATE `creature_template` SET `VehicleId` = 7745 WHERE `entry` = 186771;
-- The whelp flies (gravity off), so it is steered through the air up to the Weedlings and Pupstingers on the walls.
UPDATE `creature_template_difficulty` SET `StaticFlags1` = `StaticFlags1` | 0x20000000 WHERE `Entry` = 186771;

DELETE FROM `creature_template_spell` WHERE `CreatureID` = 186771;
INSERT INTO `creature_template_spell` (`CreatureID`, `Index`, `Spell`, `VerifiedBuild`) VALUES
(186771, 0, 382778, 0),
(186771, 1, 383137, 0),
(186771, 2, 383133, 0);

-- The Relentless Gust 194159 holds its wall platform (sessile: rooted, gravity off). A creature that chases its victim
-- on foot never reaches the flying whelp: its chase finds no path, the Gust is set cannot-reach, regenerates a third of
-- its health every 2 s and evades 5 s later, so the whelp's hits never wear it down. Rooted, its chase stands and it
-- stays in combat with the whelp.
UPDATE `creature_template_difficulty` SET `StaticFlags1` = `StaticFlags1` | 0x00000100 WHERE `Entry` = 194159;
