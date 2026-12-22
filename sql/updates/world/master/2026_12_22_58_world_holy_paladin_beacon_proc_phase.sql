-- Beacons' damage taken procs carry no spell phase: the client data's flags are hits already.
UPDATE `spell_proc` SET `SpellPhaseMask`=0 WHERE `SpellId` IN (53563,156910,1244893);
