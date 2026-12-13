-- Enhancement Feral Spirit 469314: Sundering summons Fire Feral Spirits (Molten Weapon 224125), Doom Winds Nature
-- Feral Spirits (Crackling Surge 224127). Procs on a successful cast (the client data's ProcFlags2); the script picks
-- the two spells.
-- Storm Unleashed 1262830 (the next Crash Lightning ignores its cooldown): a successful Crash Lightning cast (mask2
-- 0x200000; its triggered discharge and electrocute share the bit but do not proc) drops one stack.
-- Ride the Lightning 289874 (no proc data in the client): Stormstrike (mask1 0x10), Lava Lash (mask2 0x4) and Windstrike
-- (mask3 0x10000) hits, the proc flags of Crash Lightning's weapon enhancement 1252415.
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((469314, 'spell_sha_feral_spirit_elemental'), (289874, 'spell_sha_ride_the_lightning'), (211094, 'spell_sha_ride_the_lightning_chain'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(469314, 'spell_sha_feral_spirit_elemental'),
(289874, 'spell_sha_ride_the_lightning'),
(211094, 'spell_sha_ride_the_lightning_chain');

DELETE FROM `spell_proc` WHERE `SpellId` IN (469314, 1262830, 289874);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(469314, 0, 0, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x0, 0x4, 0x0, 0x1, 0x0, 0x0, 0x0, 0, 100, 0, 0),
(1262830, 0, 11, 0x00000000, 0x00000000, 0x00200000, 0x00000000, 0x0, 0x4, 0x0, 0x1, 0x0, 0x10, 0x0, 0, 100, 0, 0),
(289874, 0, 11, 0x00000000, 0x00000010, 0x00000004, 0x00010000, 0x11010, 0x0, 0x7, 0x2, 0x0, 0x0, 0x0, 0, 100, 0, 0);
