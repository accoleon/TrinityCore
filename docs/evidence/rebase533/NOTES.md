# Item 533 phase 1: bots rebased onto upstream 34fd0ebd83 ("Core: Update to 12.1.5", build 70391)

Result: `git rev-list --count 34fd0ebd83..HEAD` = 705 (old base a24210deb848, bots tip 00c70c5163c4), `merge-base --is-ancestor` = 0.
`git diff 34fd0ebd83 HEAD --stat` = `20957 files changed, 120880 insertions(+), 24008796 deletions(-)`, identical to
`git diff a24210deb848 00c70c5163c4 --stat` (net framework diff unchanged). No commit skipped or emptied.

## Conflicts
None. All 705 commits applied cleanly (git rebase, no stops), including the 14 files both sides edit: HotfixDatabase.cpp, DB2LoadInfo.h,
DB2Structure.h, DBCEnums.h, Item.cpp, UpdateFields.cpp/.h, Player.cpp, Unit.cpp, MiscPackets.cpp/.h, Opcodes.cpp, SpellAuraEffects.cpp, SpellEffects.cpp.

## Hazards reviewed
- Opcodes.h: upstream renumbered ~600 values; the framework never edited Opcodes.h (only Opcodes.cpp DEFINE_HANDLER lines), so no hard-coded value
  conflicts. Compiles, so every opcode the handlers reference still exists in 12.1.5. Whether the framework's *packet layouts/handlers* for
  renumbered opcodes are still valid on the wire is a phase-2 (client) question.
- DB2: upstream 12.1.5 changed layouts of PlayerDataElementAccount/Character (+Unknown1215), SpellItemEnchantment (widened to int32, field order changed,
  +ItemSquishEraID), SpellProcsPerMinuteMod (+PlayerConditionID), SpellVisualMissile (+4 density fields), and DB2Metadata.h layout hashes. The
  framework's DB2 additions (Archaeology, DriveCapability(+Tier), PerksProgram/ClubFinder, SocialClub etc.) are separate new stores that upstream did not
  touch in the files' hunks, so they merged textually. Their layout hashes/field order for 70391 are UNVERIFIED until the re-extracted data/ and
  hotfix tables load in phase 2 (watch for "layout hash"/"Unknown column" on boot).
- DBCEnums.h: framework's `CURRENCY_TRADERS_TENDER = 2032` is in a different hunk than upstream's enum change (79 TieredEntrance, 80 RewardsShop).
- SQL: upstream 2026_10_14_00_auth.sql / _hotfixes.sql are newer than every fork id in auth/hotfixes (newest fork auth 2026_10_13_01, hotfixes 2026_10_11_01).
  Fork characters has 2026_10_14_04 (characters stream, not in upstream's). Upstream's hotfixes change may alter tables the fork's hotfix
  migrations created; applied in order by the updater in phase 2.

## Build
`./dev-loop.sh --stack rebase533 --force --build-only`: build 94s, rc 0, zero compile errors, no fixups needed.
`wow-sql-migration check --tree ... --stack rebase533` (DB container started briefly, worldserver never booted): verdict ok
(world pending=82, auth 1, hotfixes 4 - the db-template is older than the tree; the boot applies them).

## State
The slice stack was created with `new --no-wait` (worldserver started once against old data, then `down`); no boot since. Held + down.
