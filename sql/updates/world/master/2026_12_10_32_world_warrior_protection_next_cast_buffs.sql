-- Protection warrior buffs that modify the next cast of one ability through a spell modifier (ADD_PCT_MODIFIER). A spell
-- modifier aura is not a proc aura, so the core generates no proc entry from its DB2 proc data and the buff is never
-- spent: it stays for its whole duration and modifies every cast of the ability in that time. Each row below spends it
-- on the cast it modified (PROC_ATTR_REQ_SPELLMOD, cast phase; ProcFlags, Chance and Charges 0 take the DB2 values).
--   5302    Revenge!: one charge (DB2), the next Revenge costs no Rage.
--   1234772 Best Served Cold: one charge (DB2), the next Thunder Clap deals more damage.
--   1278009 Phalanx: the next Shield Slam deals more damage; the DB2 has no charge count, so Charges 1.
DELETE FROM `spell_proc` WHERE `SpellId` IN (5302, 1234772, 1278009);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(5302, 0, 4, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x7, 0x1, 0x0, 0x8, 0x0, 0, 0, 0, 0),
(1234772, 0, 4, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x7, 0x1, 0x0, 0x8, 0x0, 0, 0, 0, 0),
(1278009, 0, 4, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x7, 0x1, 0x0, 0x8, 0x0, 0, 100, 0, 1);
