# Item 346 · slice 1 — character-selection extras (mail · gold · professions)

Slice `slice346-charsel`, branch `slice/slice346-charsel`, single realm, no SQL, no config key.
Port of `third-party-cores/stefalwow/` @ `336ec79122`.

## What was changed (all in this worktree)

* `Server/Packets/CharacterPackets.{h,cpp}` — added `GetRegionwideCharacterRestrictionAndMailData`
  (client), `RegionwideCharacterRestrictionsData`, `RegionwideCharacterMailData` with the fork's exact
  wire order; the existing `EnumCharactersResult::Write` already emitted `Realmless` / `RegionwideCharacters`.
* `database/Database/Implementation/CharacterDatabase.{h,cpp}` — added `CHAR_SEL_ENUM_PROFESSIONS`
  and `CHAR_SEL_ACCOUNT_UNREAD_MAIL` (fork text), and appended `, c.money` as the **last** column of
  `CHAR_SEL_ENUM` and `CHAR_SEL_ENUM_DECLINED_NAME` only (the undelete statements are untouched).
* `Handlers/CharacterHandler.cpp` — `EnumCharactersQueryHolder` gained `PROFESSIONS`;
  `HandleCharEnum` sets `charEnum.Realmless = !IsDeletedCharacters`, fills `RegionwideCharacters`
  (money from the last field, `RealmInfoFound = true`, `ListPosition = 0`) for a non-deleted enum and
  leaves `Characters` empty; `ProfessionIds[0..1]` from the professions query filtered by
  `sSkillLineStore.LookupEntry(skill)->CategoryID == 11`, ascending skill id; added
  `GetRegionwideMailSenderName`, `SendRegionwideCharacterRestrictionsData`,
  `SendRegionwideCharacterMailData` (single realm, async `CHAR_SEL_ACCOUNT_UNREAD_MAIL`, `Type = 1`
  only when senders exist) and `HandleGetRegionwideCharacterRestrictionAndMailData` (filters by
  `_legitCharacters`); restrictions sent after a realmless enum and after a successful
  `HandleCharDeleteOpcode` (which now also erases `_legitCharacters`); `SendWarbandSceneCollectionData()`
  kept.
* `Handlers/AuthHandler.cpp` — `features.CharacterSelectListModeRealmless = true;`.
* `Server/Protocol/Opcodes.cpp` — CMSG… → `STATUS_AUTHED, PROCESS_THREADUNSAFE,
  &WorldSession::HandleGetRegionwideCharacterRestrictionAndMailData`; both SMSG… → `STATUS_NEVER`.
* `Server/WorldSession.h` — forward decl + the three method decls.

Build: `wow_stack op=build slice=slice346-charsel` → 4 s incremental, deployed+restarted, no errors.
No `Missing name` lines in the worldserver log (there is no config key in this port): count = 0.

## DB fixture (slice's own characters DB — nothing shared)

```
mysql> SHOW CREATE TABLE character_skills;   -- guid,skill,value,max,professionSlot (PK guid,skill)
mysql> SHOW CREATE TABLE mail;               -- id,messageType,...,checked

INSERT INTO character_skills (guid,skill,value,max,professionSlot)
  VALUES (1,164,300,300,0),(1,171,300,300,1),(2,171,300,300,0);
UPDATE characters SET money = 1234567890 WHERE guid = 3;      -- Kath, was 0
INSERT INTO mail (id,messageType,stationery,sender,receiver,subject,body,has_items,expire_time,deliver_time,money,cod,checked)
  VALUES (999999999,0,41,2,1,'Welcome back','Test mail',0,1795000000,1790000000,0,0,0);
```

Client account is the slice's `test@test` (game account id 1); its five characters and money after the fixture:

```
guid  name     account  money
1     Chana    1        2000
2     Amelia   1        111118549
3     Kath     1        1234567890
4     Andra    1        56280
8     Rayna    1        0
```

Client DB2 confirms the profession filter: `SkillLine` 164 Blacksmithing and 171 Alchemy both have
`CategoryID = 11` (`wow_db2 get SkillLine --id 171/164`).

## Commands

```
./stack.sh new slice346-charsel --bots 1 --with-client --launch      (standup trims: --no-wait + --launch)
wow_stack op=build slice=slice346-charsel
wow_stack op=db  slice=slice346-charsel query="…"                    (fixture above; characters DB)
wow_client op=launch slice=slice346-charsel --no-harness
wow_client op=shot   slice=slice346-charsel --name <name>
```

## Verbatim server log (worldserver Server.log, `Logger.network` raised to 3 for the capture)

```
Loading char guid Player-1-00000001 from account 1.
Loading char guid Player-1-00000002 from account 1.
Loading char guid Player-1-00000003 from account 1.
Loading char guid Player-1-00000004 from account 1.
Loading char guid Player-1-00000008 from account 1.
Loading char guid Player-1-00000001 from account 1.
Loading char guid Player-1-00000002 from account 1.
Loading char guid Player-1-00000003 from account 1.
Loading char guid Player-1-00000004 from account 1.
Loading char guid Player-1-00000008 from account 1.
```

A temporary in-loop probe (since removed) proved the values actually placed into each
`RegionwideCharacterListEntry` that is serialized:

```
346-debug: guid Player-1-00000001 money 2000 prof0 164 prof1 171.
346-debug: guid Player-1-00000002 money 111118549 prof0 171 prof1 0.
346-debug: guid Player-1-00000003 money 1234567890 prof0 0 prof1 0.
346-debug: guid Player-1-00000004 money 56280 prof0 0 prof1 0.
346-debug: guid Player-1-00000008 money 0 prof0 0 prof1 0.
```

`Missing name` in Server.log: **0**.

## Verbatim client observations (PNGs in this directory)

* `charsel-list-mail.png` / `charsel-list-4rows.png` — the realmless/warband list renders with title
  **"WARBAND CHARACTER LIST"**, group **"Favorites"**. Four rows are drawn: **Amelia** (Level 17
  Paladin, The Stockade), **Rayna** (Level 10 Warrior, Stormwind City), **Andra** (Level 90 Paladin,
  Stormwind City), **Chana** (Level 9 Death Knight, Plaguelands; highlighted/selected). Chana's row
  carries a **mail envelope icon** at its left (`chana-row-mail-zoom.png` is the 2.5× zoom of exactly
  that). This is `SMSG_REGIONWIDE_CHARACTER_MAIL_DATA` in response to the client's
  `CMSG_GET_REGIONWIDE_CHARACTER_RESTRICTION_AND_MAIL_DATA`, i.e. the realmless path is live.
* The list panel has its **own scrollbar** (thumb at the top, down-arrow at the bottom), so the 5th
  entry (Kath) is reachable below the fold; the server sends all five and the client reorders them
  itself (displayed order 2,8,4,1 — not the sent order).
* **No gold is drawn anywhere**: the rows show name / "Level X Class" / location / a class-crest icon
  on the right, and the bottom bar shows only "Back", the selected name ("Chana") and "Enter World".
  No coin icon or amount appears for Chana (2000c), Amelia (111118549c), Andra (56280c) or Kath.
* **No profession icons are drawn**: Chana has 164+171 and Amelia has 171 on the wire, but the only
  right-hand icon per row is the class crest; no Blacksmithing/Alchemy icon appears, and no hover
  tooltip (the sprite that follows the cursor is the Wine/WoW pointer, not a tooltip).
* `charsel-list-single-kath.png` — after a single click on a row the client re-rendered the list with
  only **Kath** visible (then the other four reappear on a later shot). The server sent all five both
  times (see the two groups of five `Loading char guid` lines above): this is the fork's own
  *"known issue - sometimes new characters do not showing in the char list"* showing up as a
  client-side list that intermittently renders a subset / scrolls unexpectedly.

## Environment note (needed to reproduce the client at all)

The slice's reflinked Wine prefix reports Windows build **22000**, which `Burralis Game Launcher.exe`
1.6.1 rejects (*"Unsupported (End of Service) Windows version: Microsoft Windows 11, 22000"*). Raising
`CurrentBuild`/`CurrentBuildNumber` to `26100` in the prefix's
`HKLM\Software\Microsoft\Windows NT\CurrentVersion` and `…\Wow6432Node\…` (host file
`stacks/active/slice346-charsel/client-prefix/pfx/system.reg`) lets the launcher and client start. This
is per-slice runtime state, not a source change; the launcher otherwise exits after 10 s.

## Findings / blockers

1. **Mail indicator — observed.** The envelope icon is drawn on Chana (the only character with an
   unread mail row), so the mail half of the port works end to end.
2. **Gold — not observed.** The server places the correct money into every
   `RegionwideCharacterListEntry` (probe above) and the serialization is byte-identical to the fork's,
   but this client never draws a per-character gold amount on the warband character list or its bottom
   bar.
3. **Professions — not observed.** Same: correct `ProfessionIds` on the wire, no profession icons
   rendered (only the class crest).
4. **List flakiness — observed.** The client intermittently draws a subset of the regionwide entries
   the server sent (4 of 5, and once 1 of 5) despite all five being sent twice; this matches the fork's
   documented known issue.

The port itself is faithful (wire layout, statements, handler wiring all match the fork); 2 and 3 are
client-rendering observations, reported rather than papered over.
