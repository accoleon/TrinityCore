-- Roadmap item 317: record the in-memory mask the core already applies to creature flags.
-- ObjectMgr::CheckCreatureTemplate (ObjectMgr.cpp:1119-1141) does
--   unit_flags &= UNIT_FLAG_ALLOWED; unit_flags2 &= UNIT_FLAG2_ALLOWED; unit_flags3 &= UNIT_FLAG3_ALLOWED;
--   flags_extra &= CREATURE_FLAG_EXTRA_DB_ALLOWED;
-- and the creature spawn load (ObjectMgr.cpp:2334-2360) does the same for `creature`. No runtime effect.
-- Masks: UNIT_FLAG_ALLOWED=0x02002340, UNIT_FLAG2_ALLOWED=0x04034823, UNIT_FLAG3_ALLOWED=0x014DE0B6,
--        CREATURE_FLAG_EXTRA_DB_ALLOWED=0x603FFFFF (UnitDefines.h / CreatureData.h).
UPDATE `creature_template` SET `unit_flags`  = `unit_flags`  & 0x02002340 WHERE (`unit_flags`  & 0x02002340) <> `unit_flags`;
UPDATE `creature_template` SET `unit_flags2` = `unit_flags2` & 0x04034823 WHERE (`unit_flags2` & 0x04034823) <> `unit_flags2`;
UPDATE `creature_template` SET `unit_flags3` = `unit_flags3` & 0x014DE0B6 WHERE (`unit_flags3` & 0x014DE0B6) <> `unit_flags3`;
UPDATE `creature_template` SET `flags_extra` = `flags_extra` & 0x603FFFFF WHERE (`flags_extra` & 0x603FFFFF) <> `flags_extra`;
UPDATE `creature` SET `unit_flags`  = `unit_flags`  & 0x02002340 WHERE `unit_flags`  IS NOT NULL AND (`unit_flags`  & 0x02002340) <> `unit_flags`;
UPDATE `creature` SET `unit_flags2` = `unit_flags2` & 0x04034823 WHERE `unit_flags2` IS NOT NULL AND (`unit_flags2` & 0x04034823) <> `unit_flags2`;
UPDATE `creature` SET `unit_flags3` = `unit_flags3` & 0x014DE0B6 WHERE `unit_flags3` IS NOT NULL AND (`unit_flags3` & 0x014DE0B6) <> `unit_flags3`;
