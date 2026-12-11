-- Fury of Elune 202770: its areatrigger 6887 damages the enemies around the spell's target every half second (211545).
UPDATE `areatrigger_create_properties` SET `ScriptName` = 'at_dru_fury_of_elune' WHERE `Id` = 6887 AND `IsCustom` = 0;
