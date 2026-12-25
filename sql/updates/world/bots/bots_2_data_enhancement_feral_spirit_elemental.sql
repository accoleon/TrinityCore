-- Enhancement Feral Spirit 469314: Sundering summons Fire Feral Spirits (Molten Weapon 224125), Doom Winds Nature
-- Feral Spirits (Crackling Surge 224127). Procs on a successful cast (the client data's ProcFlags2); the script picks
-- the two spells.
-- Storm Unleashed 1262830 (the next Crash Lightning ignores its cooldown): a successful Crash Lightning cast (mask2
-- 0x200000; its triggered discharge and electrocute share the bit but do not proc) drops one stack.
-- Ride the Lightning 289874 (no proc data in the client): Stormstrike (mask1 0x10), Lava Lash (mask2 0x4) and Windstrike
-- (mask3 0x10000) hits, the proc flags of Crash Lightning's weapon enhancement 1252415.

DELETE FROM `spell_proc` WHERE `SpellId` IN (289874, 469314, 1262830);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `AttributesMask`, `Chance`) VALUES
(289874, 11, 16, 4, 65536, 69648, 0, 7, 2, 0, 100),
(469314, 0, 0, 0, 0, 0, 4, 0, 1, 0, 100),
(1262830, 11, 0, 2097152, 0, 0, 4, 0, 1, 16, 100);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (289874, 469314) OR (`spell_id` = 211094 AND `ScriptName` = 'spell_sha_ride_the_lightning_chain');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(211094, 'spell_sha_ride_the_lightning_chain'),
(289874, 'spell_sha_ride_the_lightning'),
(469314, 'spell_sha_feral_spirit_elemental');
