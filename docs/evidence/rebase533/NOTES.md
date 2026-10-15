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

## Phase 2 boot attempt (BLOCKED on data/)
`./stack.sh up rebase533` + `./dev-loop.sh --stack rebase533 --force`: build 2s (cached), deployed, worldserver crash-loops at "Initialize data stores...":
```
Incorrect layout hash in /trinity/data/dbc/enUS/PlayerDataElementAccount.db2, expected 0xC513161B, got 0xAEC1DEF3
Incorrect layout hash in /trinity/data/dbc/enUS/PlayerDataElementCharacter.db2, expected 0xC513161B, got 0xAEC1DEF3
Incorrect layout hash in /trinity/data/dbc/enUS/SpellItemEnchantment.db2, expected 0x952B72B2, got 0xD5D2C264
Incorrect layout hash in /trinity/data/dbc/enUS/SpellProcsPerMinuteMod.db2, expected 0xA89F22A1, got 0x4F1DC447
Incorrect layout hash in /trinity/data/dbc/enUS/SpellVisualMissile.db2, expected 0xEC765EB2, got 0xAE389078
Unable to load db2 files for enUS locale specified in DBC.Locale config!
```
"expected" = upstream 34fd0ebd83's DB2Metadata.h (new 12.1.5 hashes; not a framework file). "got" = exactly the OLD 12.1.0 hashes that upstream replaced
in that same commit, so those 5 .db2 files in data/dbc/enUS are still the pre-70391 content (mtime 2026-09-26). The other stores upstream re-hashed
(e.g. CreatureImmunities) are not reported. No framework store reported a hash error (the load stops before the rest may be checked).
Not a rebase defect; data/dbc needs re-extraction of those files (or data/dbc is from a client that is not 70391).

## Phase 2 retry (data/dbc re-extracted for 70391): PASS
Boot: `./stack.sh release/up rebase533` + `./dev-loop.sh --stack rebase533 --force` -> `wow-rebase533-worldserver ready again after 12s`.
- `./stack.sh rev rebase533`: `rev ok: rebase533 runs 96bc93e13431 (its tree HEAD)`.
- Log counts (whole Server.log): layout 0, Incorrect 0, Unknown column 0, Missing name 0, segfault/SIGSEGV/Assertion 0. All DB2 stores loaded (no hash error);
  framework stores' loaders ran: "Loaded 453 archaeology research sites", "Loaded 8 perks vendor items", etc.
- 313 `ERROR` lines are all spell-script Validate() vs DB2 content (e.g. "SpellScriptBase::ValidateSpellInfo: Spell N does not exist",
  spell_gen_trigger_exclude_caster_aura_spell, spell_evo_blessing_of_the_bronze, spell_gen_clone): upstream scripts vs TDB 26091 content, not a rebase defect.
- wow-sql-migration check: world 212/212, characters 73/73, auth 25/25, hotfixes 7/7, pending 0, `verdict: ok`.
  updates rows: auth `2026_10_14_00_auth.sql`, hotfixes `2026_10_14_00_hotfixes.sql`. realmlist: `1 Trinity 70391`.
- Bots: `./stack.sh bots` Furybot online=1, Trailbot online=1; after 3 min worldserver `Up 3 minutes`, no restart; bots progressing guides.
- Guide import: not re-run - `stack.sh new`'s import reads the LIVE DB; the characters guide tables now exist (bot_guide_step 171364 rows) and the log shows
  "Bot guide chain loaded ... 600 step(s)". Orchestrator can run it if it wants live-current guides.
- Client login: skipped (not run); opcode renumbering is therefore verified only by compile + clean server boot.
