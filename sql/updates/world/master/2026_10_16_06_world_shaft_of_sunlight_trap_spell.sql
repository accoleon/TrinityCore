-- Item 625: gameobject 207063 "Shaft of Sunlight" (type 6 trap) names trap spell 89572, which is
-- absent from 12.x DB2 (no SpellName/SpellMisc/SpellEffect row); every trigger logged
-- "CastSpell: unknown spell 89572 by caster GameObject-...-207063". A trap with spell 0 is skipped.
UPDATE `gameobject_template` SET `Data3`=0 WHERE `entry`=207063 AND `Data3`=89572;
