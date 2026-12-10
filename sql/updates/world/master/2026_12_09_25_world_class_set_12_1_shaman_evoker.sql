-- Shaman and Evoker 12.1 class set bonuses, Ascendance (Elemental), Master of the Elements, and the spell modifier charges
-- the set bonuses and Ancestral Swiftness spend.
-- A spell modifier aura (ADD_PCT_MODIFIER) is not a proc aura, so the core generates no proc entry from its DB2 proc
-- data and its charge or stack never drops; each row below spends it on the cast it modified (PROC_ATTR_REQ_SPELLMOD,
-- cast phase; ProcFlags, Chance and Charges 0 take the DB2 values).
--   443454  Ancestral Swiftness: one charge, the next spell it makes instant.
--   1300219 Flowing Elements (Elemental 4pc): one stack per Lightning Bolt, Chain Lightning or Lava Burst
--           (PROC_ATTR_USE_STACKS_FOR_CHARGES); its effect 1 triggers 1300222 on that proc.
--   1300222 Flowing Elements (cost): one charge, the next Earthquake, Earth Shock or Elemental Blast.
--   260734  Master of the Elements (buff): one charge (Charges 1; the buff has no DB2 proc data), spent by the Nature or
--           Frost spell its script's modifier raised.
--   16166   Master of the Elements (talent): Lava Burst casts only (SpellFamilyMask1 0x1000, the bit no other Elemental
--           spell carries); the DB2 proc data triggers the buff on every harmful spell.
--   1296629 Restoration 2pc: Healing Wave (SpellFamilyMask2 0x10000) and Chain Heal (SpellFamilyMask0 0x100) heals
--           only, at the DB2 procs per minute.
DELETE FROM `spell_proc` WHERE `SpellId` IN (443454, 1300219, 1300222, 260734, 16166, 1296629);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(443454, 0, 11, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x7, 0x1, 0x0, 0x8, 0x0, 0, 0, 0, 0),
(1300219, 0, 11, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x7, 0x1, 0x0, 0x18, 0x0, 0, 0, 0, 0),
(1300222, 0, 11, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x7, 0x1, 0x0, 0x8, 0x0, 0, 0, 0, 0),
(260734, 0, 11, 0x0, 0x0, 0x0, 0x0, 0x14000, 0x0, 0x7, 0x1, 0x0, 0x8, 0x0, 0, 100, 0, 1),
(16166, 0, 11, 0x0, 0x1000, 0x0, 0x0, 0x10000, 0x0, 0x7, 0x1, 0x0, 0x0, 0x0, 0, 100, 0, 0),
(1296629, 0, 11, 0x100, 0x0, 0x10000, 0x0, 0x4000, 0x0, 0x2, 0x2, 0x0, 0x0, 0x0, 0, 0, 0, 0);

-- 114050 Ascendance (Elemental) carries only dummy effects: its script applies the Flame Ascendant aura 1219480 and
-- releases the instant Flame Shock and reduced Lava Burst (285452).
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_sha_elemental_set_4pc_flowing_elements', 'spell_sha_restoration_set_2pc',
    'spell_sha_ascendance_elemental', 'spell_sha_ascendance_lava_burst_damage', 'spell_sha_master_of_the_elements_buff');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(260734, 'spell_sha_master_of_the_elements_buff'),
(114050, 'spell_sha_ascendance_elemental'),
(285452, 'spell_sha_ascendance_lava_burst_damage'),
(191634, 'spell_sha_elemental_set_4pc_flowing_elements'),
(1219480, 'spell_sha_elemental_set_4pc_flowing_elements'),
(1296629, 'spell_sha_restoration_set_2pc');
